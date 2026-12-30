package main

import (
	"bytes"
	"crypto/rand"
	"encoding/hex"
	"encoding/xml"
	"errors"
	"fmt"
	"io"
	"regexp"
	"strings"
	"time"
)

// Earlier Windows installers did not write release metadata. These SHA-256
// values are for the plugin library in each tagged installer/payload directory.
// A match labels the preview only. Never use a release label to select a path.
var pluginVersions = map[string]string{
	"85277accb69dd53ed31ad94e09f5488699bec0e2d2cf7a791881747a0fbc5939": "v0.1.0-beta.1",
	"1a67d5eb8c3a9a6f5f4682a93a5bffc3a3f19d89b91c49bd4a1f194b5e2b7065": "v0.1.0-beta.2",
	"d6b9f37c1e475ec2952592d7c3cd2b33b6547e1d35ac11f5f5ecfa4c136acd2f": "v0.1.0-beta.3 or beta.4",
	"25264d2ee29207d95761cbf2049b4fd391cdf91795d6bcd24ef725a82ba0efc2": "v0.1.0-beta.5",
	"3851401db9e41848db9d5c30e0bc6bf46c805ee4934e0d0f4a33ced28ecbbd18": "v0.1.0-beta.6",
	"cccc84501faa4be481be2eed4a8d98e996e72fe08bee8e608fe4fef7d53a8f19": "v0.1.0-beta.7",
	"c15128724ebbbb71cf62fe2f3486f98d1147c08870ee319302d8a9c700a16b1e": "v0.1.0-beta.8",
	"7b9d1eeeb7bb33ae7b1bd25fde0d8c38fc29c747e203d6185bda62cb3ee782a0": "v0.1.0-beta.9",
}

var releaseName = regexp.MustCompile(`^v?[0-9]+\.[0-9]+\.[0-9]+[a-zA-Z0-9.+_-]{0,80}$`)

type removalTarget struct{ slot, version, id string }

func removalHost(r remoteRunner) error {
	info, err := r.run("uname -a", nil, 1024)
	if err != nil || !isNBTPlatform(info) || strings.Fields(string(info))[1] != "hu-omap" {
		return errors.New("Could not verify the QNX 6.5 ARM HMI node.")
	}
	if _, err := r.run("test -d "+root+" && test ! -L "+root+" && test -w "+root+" && test ! -L "+root+"/Plugins && { test ! -e "+root+"/Plugins || test -d "+root+"/Plugins; }", nil, 128); err != nil {
		return errors.New("The writable ID5 plugin directory is unavailable.")
	}
	return nil
}

func pluginLabel(layout []byte) (string, error) {
	if _, err := localXML(layout, "pluginApps"); err != nil {
		return "", err
	}
	var description struct {
		XMLName xml.Name `xml:"pluginApps"`
		Apps    []struct {
			Text string `xml:"text,attr"`
		} `xml:"pluginApp"`
	}
	if xml.Unmarshal(layout, &description) != nil || len(description.Apps) != 1 {
		return "", errors.New("expected a single plugin menu")
	}
	return description.Apps[0].Text, nil
}

// The legacy slot's manifest and connector are shared with genuine BoostDeck.
// All six tagged legacy SupraLink libraries export this C++ vtable.
func legacyLibrary(lib []byte) bool {
	return bytes.Contains(lib, []byte("_ZTV9SupraLink\x00"))
}

func readPluginFile(r remoteRunner, dir, name string, limit int) ([]byte, error) {
	p := dir + "/" + name
	return r.run("test -f "+p+" && test ! -L "+p+" && cat "+p, nil, limit)
}

// Scalar XML fields silently keep the last value when a tag is repeated.
// Require a single identity before moving either plugin directory.
func verifyPluginManifest(raw []byte, app plugin) (string, error) {
	var identity struct {
		Names      []string `xml:"name"`
		Connectors []string `xml:"config>dependencies>pluginAppConnector>id"`
	}
	pair, err := localXML(raw, "plugin")
	if err != nil {
		return "", fmt.Errorf("%s.manifest is not valid XML: %w", app.name, err)
	}
	if xml.Unmarshal(raw, &identity) != nil ||
		len(identity.Names) != 1 || strings.TrimSpace(identity.Names[0]) != app.name ||
		len(identity.Connectors) != 1 || strings.TrimSpace(identity.Connectors[0]) != app.connector {
		return "", fmt.Errorf("%s.manifest must name %s with connector %s.", app.name, app.name, app.connector)
	}
	return pair, nil
}

func inspectRemoval(r remoteRunner) (removalTarget, error) {
	var target removalTarget
	if _, err := r.run("test ! -e "+nbtappsPackage+" && test ! -L "+nbtappsPackage, nil, 128); err != nil {
		return target, errors.New("Cannot rule out an NBTApps installation. Remove managed copies in NBTApps.")
	}
	for _, app := range apps {
		slot := app.name
		if slot != "SupraLink" && slot != legacySlot {
			continue
		}
		dir := root + "/Plugins/" + slot
		present, err := r.run("test ! -L "+dir+" && { if test -e "+dir+"; then test -d "+dir+" && echo present; fi; }", nil, 64)
		if err != nil {
			return target, fmt.Errorf("Cannot verify the %s directory.", slot)
		}
		if len(present) == 0 {
			continue
		}
		if strings.TrimSpace(string(present)) != "present" {
			return target, errors.New("Unexpected plugin directory response.")
		}
		layout, err := readPluginFile(r, dir, slot+".xml", 4<<20)
		label, parseErr := pluginLabel(layout)
		if err != nil || parseErr != nil {
			return target, fmt.Errorf("Cannot verify the %s menu layout.", slot)
		}
		if slot == legacySlot && label == "BoostDeck" {
			continue
		}
		raw, err := readPluginFile(r, dir, slot+".manifest", 65536)
		pair, parseErr := verifyPluginManifest(raw, app)
		if err != nil || parseErr != nil {
			return target, fmt.Errorf("The %s menu does not match a SupraLink installation.", slot)
		}
		if target.slot != "" {
			return target, errors.New("Both standalone and legacy SupraLink are present. Inspect both folders before removing either.")
		}
		lib, err := readPluginFile(r, dir, "lib"+slot+".so", 32<<20)
		if err != nil || len(lib) == 0 || (slot == legacySlot && !legacyLibrary(lib)) {
			return target, fmt.Errorf("Cannot verify the %s plugin library.", slot)
		}
		if label != "SupraLink" {
			// A local build may customize the menu label. Require the same
			// native identity as import and never relax the shared slot check.
			if slot != "SupraLink" {
				return target, errors.New("Cannot identify the BoostDeck menu.")
			}
			worker, err := readPluginFile(r, dir, "supralink-collector-qnx", 32<<20)
			if err != nil || checkNativePair(worker, lib, pair) != nil {
				return target, errors.New("Cannot verify the local SupraLink build.")
			}
		}
		hash := digest(lib)
		version := pluginVersions[hash]
		// Two releases can share a library. Prefer the installed release tag
		// when its digest still matches, falling back to the historical map.
		if slot == "SupraLink" {
			marker := dir + "/supralink-release.txt"
			data, err := r.run("test ! -L "+marker+" && { test ! -e "+marker+" || { test -f "+marker+" && cat "+marker+"; }; }", nil, 256)
			if err != nil {
				return target, errors.New("Cannot read the SupraLink release file.")
			}
			if parts := strings.Fields(string(data)); len(parts) == 2 && releaseName.MatchString(parts[0]) && parts[1] == hash {
				version = parts[0]
			}
		}
		if version == "" {
			version = "unknown version"
		}
		target = removalTarget{slot, version, digest([]byte(slot + digest(raw) + digest(layout) + hash + version))}
	}
	if target.slot != "" {
		if _, err := r.run("test ! -e "+root+"/SupraLink-settings && test ! -L "+root+"/SupraLink-settings", nil, 128); err != nil {
			return target, errors.New("Saved settings already exist. Check for a previous uninstall before proceeding.")
		}
	}
	return target, nil
}

// The HMI owns the lock from mkdir through cleanup. Its shell reads only
// the preamble until the exact preview has been checked under that lock.
// EOF, HUP or a rejected preview runs cleanup without moving the plugin.
type lockedRunner interface {
	remoteRunner
	runLocked(prefix []byte, approve func() ([]byte, error)) ([]byte, error)
}

const readyLine = "locked\n"

func (r remote) runLocked(prefix []byte, approve func() ([]byte, error)) ([]byte, error) {
	_ = r.socket.SetDeadline(time.Now().Add(8 * time.Second))
	session, err := r.client.NewSession()
	if err != nil {
		return nil, err
	}
	defer session.Close()
	input, err := session.StdinPipe()
	if err != nil {
		return nil, err
	}
	output, err := session.StdoutPipe()
	if err != nil {
		return nil, err
	}
	stderr := bounded{limit: 2048}
	session.Stderr = &stderr
	cmd := "/bin/sh -s"
	if r.split {
		cmd = "on -f hu-omap /bin/sh -s"
	}
	if err = session.Start(cmd); err != nil {
		return nil, err
	}
	reply, sendErr := exchangeRemoval(input, output, prefix, approve)
	waitErr := session.Wait()
	if waitErr != nil {
		if detail := strings.TrimSpace(stderr.data.String()); detail != "" {
			waitErr = fmt.Errorf("%w: %s", waitErr, detail)
		}
		return nil, errors.Join(sendErr, waitErr)
	}
	return reply, sendErr
}

func exchangeRemoval(input io.WriteCloser, output io.Reader, prefix []byte, approve func() ([]byte, error)) ([]byte, error) {
	closed := false
	defer func() {
		if !closed {
			_ = input.Close()
		}
	}()
	if _, err := input.Write(prefix); err != nil {
		return nil, err
	}
	var ready [len(readyLine)]byte
	if _, err := io.ReadFull(output, ready[:]); err != nil || string(ready[:]) != readyLine {
		return nil, errors.New("The HMI did not confirm the installer lock")
	}
	body, err := approve()
	if err != nil {
		return nil, err
	}
	if _, err = input.Write(body); err != nil {
		return nil, err
	}
	closed = true
	if err = input.Close(); err != nil {
		return nil, err
	}
	return io.ReadAll(io.LimitReader(output, 2048))
}

func removeSupraLink(r lockedRunner, in request) (out outcome) {
	progress := in.progress
	if progress == nil {
		progress = func(int, string) {}
	}
	progress(10, "Checking the installed dashboard")
	if err := removalHost(r); err != nil {
		return outcome{Message: err.Error()}
	}
	if in.CheckOnly {
		// The write path calls inspectRemoval while it owns this lock.
		if _, err := r.run("test ! -e "+installLock+" && test ! -L "+installLock, nil, 128); err != nil {
			return outcome{Message: "Cannot rule out an active or interrupted installation. Check " + installLock + " before retrying."}
		}
		target, err := inspectRemoval(r)
		if err != nil {
			return outcome{Message: err.Error()}
		}
		if target.slot == "" {
			return outcome{State: "absent", Message: "SupraLink is not installed. Nothing was changed."}
		}
		location := "standalone folder"
		if target.slot == legacySlot {
			location = "legacy BoostDeck folder. Removing it will not restore BoostDeck"
		}
		return outcome{State: "removable", RemovalID: target.id, Message: fmt.Sprintf("SupraLink (%s) in the %s.", target.version, location)}
	}
	if in.RemovalID == "" {
		return outcome{Message: "Check SupraLink before removing it."}
	}
	var nonce [8]byte
	if _, err := rand.Read(nonce[:]); err != nil {
		return outcome{Message: err.Error()}
	}
	tx := root + "/GaugeDeck-" + hex.EncodeToString(nonce[:])
	fail := func(err error) outcome {
		return outcome{Message: err.Error() + ". Transaction folder: " + tx, BackupPath: tx}
	}
	progress(25, "Preparing the backup folder")
	if _, err := r.run("umask 077; mkdir "+tx, nil, 512); err != nil {
		return outcome{Message: "Could not prepare the backup folder. " + err.Error()}
	}
	if err := stageFileOps(r, tx); err != nil {
		return fail(err)
	}

	if in.transaction != nil {
		if err := in.transaction(tx); err != nil {
			return fail(err)
		}
	}
	progress(40, "Rechecking the confirmed installation")
	prefix, body := transactionParts(tx, nil, true, in.KeepSettings, nil)
	var target removalTarget
	approved := false
	moved, err := r.runLocked(append(prefix, lockReady...), func() ([]byte, error) {
		checked, err := inspectRemoval(r)
		if err != nil {
			return nil, err
		}
		if checked.id != in.RemovalID || checked.slot == "" {
			return nil, errors.New("The installation changed. Check SupraLink again")
		}
		target = checked
		progress(65, "Backing up SupraLink and verifying removal")
		approved = true
		return approvedTransaction([]string{target.slot + ":"}, body), nil
	})
	if err != nil {
		result := fail(err)
		if approved && transactionUnconfirmed(err) {
			result.State = "unconfirmed"
		}
		result.Message += " If the installer remains locked, inspect " + installLock + " before retrying."
		return result
	}
	progress(90, "Checking the backup and active menu folder")
	live := root + "/Plugins/" + target.slot
	old := tx + "/old-" + target.slot
	verify := "test ! -e " + live + " && test ! -L " + live + " && test -d " + old + " && test -f " + old + "/" + target.slot + ".manifest"
	if _, err = r.run(verify, nil, 256); err != nil || strings.TrimSpace(string(moved)) != target.slot {
		result := fail(errors.New("Could not confirm removal. Inspect the head unit before retrying"))
		result.State = "unconfirmed"
		return result
	}
	message := "SupraLink removed. A Windows reinstall will use default settings."
	if in.KeepSettings {
		message = "SupraLink removed. The next Windows install will restore saved settings."
	}
	return outcome{State: "uninstalled", Message: message, BackupPath: tx}
}
