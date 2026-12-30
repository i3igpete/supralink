package main

import (
	"errors"
	"fmt"
	"io/fs"
	"net/netip"
	"strings"
)

type request struct {
	transaction                         func(string) error
	CheckedGateway                      string
	DefaultConfirmed                    bool
	Adapter, Detected                   string
	progress                            func(int, string)
	DownloadID                          string
	RemovalID                           string
	KeepSettings                        bool
	Apps                                []string
	Head, Gateway, Local, Fingerprint   string
	ServicePassword                     string
	EntryPassword                       string
	Fullscreen, EntryNav                bool
	Version, DisplayResolution          string
	WiFi, CheckOnly, Uninstall, CarPlay bool
}

type outcome struct {
	RemovalID                                         string `json:",omitempty"`
	CheckedGateway                                    string
	Detected                                          string
	GatewayWarning                                    string `json:",omitempty"`
	State, Message, Head, Gateway, Local, Fingerprint string
	BackupPath                                        string `json:",omitempty"`
	Firmware                                          string `json:",omitempty"`
	Display                                           string `json:",omitempty"`
	AppHash, CoreHash                                 string
	ReferenceMatches                                  []string
	ReferenceConflict                                 bool
	CompatibilityReport                               string `json:",omitempty"`
	ReportURL                                         string `json:",omitempty"`
	RelatedReportsURL                                 string `json:",omitempty"`
}

func choose(names []string) ([]plugin, error) {
	return selectMenus(names, false)
}

func selectMenus(names []string, removal bool) ([]plugin, error) {
	available := apps
	if removal {
		available = append(append([]plugin(nil), apps...),
			plugin{name: "ExhaustFlap", connector: "120"})
	}
	var selected []plugin
	seen := map[string]bool{}
	for _, name := range names {
		if seen[name] {
			return nil, errors.New("One menu was selected twice.")
		}
		seen[name] = true
		for _, app := range available {
			if app.name == name {
				selected = append(selected, app)
				break
			}
		}
	}
	if len(selected) == 0 || len(selected) != len(names) {
		return nil, errors.New("Choose at least one available menu.")
	}
	if !removal && ((seen["MhdMaps"] && seen["Bootmod3Suite"]) ||
		(seen["MgFlasher"] && (seen["MhdMaps"] || seen["Bootmod3Suite"]))) {
		return nil, errors.New("Choose the tuning suite that matches your car: MHD+, Bootmod3, or MG Flasher.")
	}
	return selected, nil
}

type dashboardBuild struct {
	release  string
	source   fs.FS
	registry firmwareRegistry
}

func bundledBuild() dashboardBuild {
	return dashboardBuild{dashboardRelease, bundled, compatibilityRegistry}
}

// Revalidate the selected interface on every trust and install round trip.
func resolveEndpoint(in request) (endpoint, netip.Prefix, error) {
	var prefix netip.Prefix
	target := endpoint{Head: in.Head, Gateway: in.Detected, Local: in.Local}
	if in.Head == "" || in.Adapter != "" || in.Local != "" {
		list, e := vehicleAdapters()
		if e != nil {
			return endpoint{}, prefix, e
		}
		adapter, e := chooseAdapter(list, in.Adapter)
		if e != nil {
			return endpoint{}, prefix, e
		}
		if in.Local != "" && in.Local != adapter.Prefix.Addr().String() {
			return endpoint{}, prefix, errors.New("Vehicle connection changed. Check compatibility again.")
		}
		prefix = adapter.Prefix
		target.Local = prefix.Addr().String()
		if in.Head == "" {
			target, e = findHead(adapter, in.Gateway)
			if e != nil {
				return endpoint{}, prefix, e
			}
		}
		for _, address := range []string{target.Head, target.Gateway} {
			if address == "" {
				continue
			}
			if ip, e := usableIP(address); e != nil || !peerOn(adapter.Prefix, ip) {
				return endpoint{}, prefix, errors.New("The address is outside the selected vehicle subnet.")
			}
		}
	} else if in.Detected != "" {
		return endpoint{}, prefix, errors.New("Select a vehicle adapter before discovery.")
	}

	return target, prefix, nil
}

func perform(in request, build dashboardBuild) (response outcome) {
	fail := func(err error) outcome { return outcome{Message: err.Error()} }
	if in.EntryNav || in.Fullscreen || in.CarPlay || in.WiFi || len(in.Apps) != 1 || in.Apps[0] != apps[0].name {
		return fail(errors.New("This installer supports only the SupraLink dashboard."))
	}
	if in.Uninstall {
		if in.DownloadID != "" || (!in.CheckOnly && (in.RemovalID == "" || in.Head == "" || in.Fingerprint == "")) {
			return fail(errors.New("Check the installed SupraLink version and confirm removal first."))
		}
		// Removal needs a trusted HMI, independent of any dashboard download or diagnostic gateway.
		in.Gateway = ""
	} else if in.RemovalID != "" || in.KeepSettings {
		return fail(errors.New("Choose one installer operation."))
	}
	selection, err := choose(in.Apps)
	if err != nil {
		return fail(err)
	}
	in.Head = strings.TrimSpace(in.Head)
	in.Gateway = strings.TrimSpace(in.Gateway)
	if _, err := usableIP(in.Gateway); in.Gateway != "" && err != nil {
		return fail(err)
	}
	target, prefix, err := resolveEndpoint(in)
	if err != nil {
		return fail(err)
	}
	head, err := usableIP(target.Head)
	if err != nil {
		return fail(err)
	}
	settings := vehicleInput{registry: &build.registry, Head: target.Head, Local: target.Local, AdapterPrefix: prefix,
		Fingerprint: in.Fingerprint, PrivateAdapter: head.IsPrivate(), Version: strings.TrimSpace(in.Version),
		DisplayResolution: in.DisplayResolution, ServicePassword: in.ServicePassword}
	client, socket, observed, err := sshConnect(settings)
	if err != nil {
		if observed != "" && observed != in.Fingerprint {
			return outcome{State: "trust", Head: target.Head, Gateway: in.Gateway, Detected: target.Gateway, Local: target.Local, Fingerprint: observed}
		}
		if in.ServicePassword == "" && observed != "" && observed == in.Fingerprint &&
			strings.Contains(err.Error(), "ssh: unable to authenticate") {
			return outcome{State: "password", Message: "The head unit did not accept an SSH key from this PC."}
		}
		return fail(fmt.Errorf("SSH could not connect to %s. Check that temporary SSH access is enabled. %w", target.Head, err))
	}
	defer client.Close()
	runner := remote{client: client, socket: socket}
	kernel, err := runner.run("uname -a", nil, 1024)
	if err != nil {
		return fail(err)
	}
	runner.split = strings.Contains(strings.ToLower(string(kernel)), "hu-jacinto")
	settings.Split = runner.split
	if in.Uninstall {
		result := removeSupraLink(runner, in)
		result.Head, result.Local, result.Fingerprint = target.Head, target.Local, observed
		return result
	}
	if in.progress != nil {
		in.progress(10, "Checking firmware and display")
	}
	settings.Gateway, settings.AdapterGateway = in.Gateway, target.Gateway
	if !in.CheckOnly {
		settings.confirmGateway = in.gatewayConfirmed
	}
	result := inspect(runner, settings, checkGateway, selection...)
	defer func() { response.attachReport(result, build) }()
	if !result.Ready {
		return fail(errors.New(result.Result))
	}
	ip, warning, checkIP := result.gateway, result.gatewayWarning, result.pcGateway
	if err := checkAppLayouts(result.screen, selection); err != nil {
		return fail(err)
	}
	if in.CheckOnly {
		if err := checkConnectors(runner, selection...); err != nil {
			return fail(err)
		}
		message := fmt.Sprintf("Compatibility check passed. Gateway %s is reachable from this PC.", checkIP)
		if checkIP == "" {
			message = "Compatibility check passed for the head unit. Gateway connectivity is unverified."
		}
		if head.IsPrivate() || ip != checkIP {
			message += " Dashboard gateway: " + ip + ". Reachability from iDrive is unverified."
		}
		if warning != "" {
			message += " " + warning
		}
		if result.Version != testedFirmware {
			message += " SupraLink is tested on " + testedFirmware + " only."
		}
		return outcome{State: "checked", Message: message, GatewayWarning: warning, CheckedGateway: ip,
			Head: target.Head, Local: target.Local, Gateway: in.Gateway, Detected: target.Gateway, Fingerprint: observed}
	}
	backup, err := installRelease(runner, build.release, build.source, ip, result.screen, false, in.progress, result.savedGateway, selection...)
	response = installationOutcome(backup, err)
	if err == nil && warning != "" {
		response.Message += " Wrote the default gateway " + ip + "."
	}
	return response
}

func installationOutcome(backup string, err error) outcome {
	if err != nil {
		var state string
		if errors.Is(err, errInstallUnconfirmed) {
			state = "unconfirmed"
		}
		if backup != "" {
			err = fmt.Errorf("%w. Head-unit transaction folder %s", err, backup)
		}
		return outcome{State: state, Message: err.Error()}
	}
	return outcome{State: "installed", BackupPath: backup, Message: fmt.Sprintf(
		"SupraLink installed. Save your backup path: %s", backup)}
}

func removeShiftDeck(runner remoteRunner, selection []plugin) outcome {
	backup, count, err := uninstall(runner, selection)
	if err != nil {
		message := err.Error()
		if backup != "" {
			message += " Transaction folder: " + backup
		}
		return outcome{Message: message}
	}
	if count == 0 {
		return outcome{State: "uninstalled", Message: "ShiftDeck is already absent."}
	}
	return outcome{State: "uninstalled", Message: "ShiftDeck removed. Restart iDrive while parked. Backup: " + backup}
}

func pcGateway(prefix netip.Prefix, dashboard, detected string) string {
	if detected != "" {
		ip, err := usableIP(detected)
		if err != nil || !prefix.IsValid() || !peerOn(prefix, ip) {
			return ""
		}
		return detected
	}
	ip, err := usableIP(dashboard)
	if err != nil || !ip.IsLinkLocalUnicast() || (prefix.IsValid() && !peerOn(prefix, ip)) {
		return ""
	}
	return dashboard
}

func (in request) gatewayConfirmed(ip, warning string) bool {
	return ip != "" && in.CheckedGateway == ip && in.DefaultConfirmed == (warning != "")
}

func installGateway(entered, discovered string) (string, string) {
	if entered != "" {
		return entered, ""
	}
	if ip, err := usableIP(discovered); err == nil && ip.IsLinkLocalUnicast() {
		return discovered, ""
	}
	return "169.254.21.3", "The installer will write the default gateway 169.254.21.3. If ENET readings are unavailable, try Auto."
}
