package main

import (
	"bytes"
	"context"
	"errors"
	"fmt"
	"os"
	"os/exec"
	"path/filepath"
	"strings"
	"testing"
	"time"

	"golang.org/x/crypto/ssh"
)

// Run the decision and confirmation paths on Windows too. Real shell tests
// below exercise the file operations, lock and rollback on POSIX hosts.
type removalFixture struct {
	slot, label, fault string
	writes, scripts    int
	helper             []byte
	released           bool
}

func (f *removalFixture) run(cmd string, input []byte, limit int) ([]byte, error) {
	switch {
	case cmd == "uname -a":
		if f.fault == "platform" {
			return []byte("Linux laptop"), nil
		}
		return []byte("QNX hu-omap 6.5.0 test armle"), nil
	case strings.HasPrefix(cmd, "test -d "+root+" "):
		return nil, nil
	case strings.HasPrefix(cmd, "test ! -e "+nbtappsPackage):
		if f.fault == "managed" {
			return nil, errors.New("managed")
		}
		return nil, nil
	case strings.HasPrefix(cmd, "test ! -e "+installLock), strings.HasPrefix(cmd, "test ! -e "+root+"/SupraLink-settings"):
		return nil, nil
	case strings.Contains(cmd, "echo present"):
		if f.fault == "link" {
			return nil, errors.New("unsafe")
		}
		if f.slot != "" && strings.Contains(cmd, "/Plugins/"+f.slot+" ") {
			return []byte("present\n"), nil
		}
		return nil, nil
	case strings.HasSuffix(cmd, ".xml"):
		return []byte(`<pluginApps><pluginApp text="` + f.label + `"/></pluginApps>`), nil
	case strings.HasSuffix(cmd, ".manifest") && strings.HasPrefix(cmd, "test -f "):
		id := "130"
		if f.slot == legacySlot {
			id = "100"
		}
		if f.fault == "wrong connector" {
			id = "111"
		}
		return []byte(fmt.Sprintf("<plugin><name>%s</name><config><dependencies><pluginAppConnector><id>%s</id></pluginAppConnector></dependencies></config></plugin>", f.slot, id)), nil
	case strings.HasSuffix(cmd, ".so"):
		if f.fault == "changed" {
			return []byte("replacement"), nil
		}
		if f.slot == legacySlot && f.fault != "stock binary" {
			return []byte("_ZTV9SupraLink\x00"), nil
		}
		return []byte("untagged plugin"), nil
	case strings.Contains(cmd, "supralink-release.txt"):
		if f.fault == "version" || f.fault == "stale version" {
			lib := []byte("untagged plugin")
			if f.fault == "stale version" {
				lib = []byte("stale")
			}
			return []byte("v1.2.3\n" + digest(lib)), nil
		}
		return nil, nil
	case strings.HasPrefix(cmd, "umask 077; mkdir "):
		f.writes++
		return nil, nil
	case strings.HasPrefix(cmd, "umask 077; set -C; cat > "):
		f.helper = input
		return nil, nil
	case strings.HasPrefix(cmd, "cat ") && strings.HasSuffix(cmd, fileOpsName):
		return f.helper, nil
	case strings.HasPrefix(cmd, "chmod 700 "):
		return nil, nil
	case cmd == "/bin/sh -s":
		f.scripts++
		if !bytes.Contains(input, []byte("apps='"+f.slot+":'")) {
			return nil, errors.New("wrong slot")
		}
		if f.fault == "disconnect" {
			return nil, errors.New("lost connection")
		}
		if f.fault == "rollback" {
			return nil, fmt.Errorf("%w: Rollback needs inspection. The install lock and backups were kept.", &ssh.ExitError{})
		}
		if f.fault == "missing receipt" {
			return nil, nil
		}
		return []byte(f.slot + "\n"), nil
	case strings.HasPrefix(cmd, "test ! -e "+root+"/Plugins/"):
		if f.fault == "readback" {
			return nil, errors.New("lost connection")
		}
		return nil, nil
	}
	return nil, fmt.Errorf("unexpected command %q", cmd)
}

func (f *removalFixture) runLocked(prefix []byte, approve func() ([]byte, error)) ([]byte, error) {
	if f.fault == "locked" || f.fault == "start" {
		return nil, errors.New("cannot start")
	}
	defer func() { f.released = true }()
	body, err := approve()
	if err != nil {
		return nil, err
	}
	return f.run("/bin/sh -s", append(prefix, body...), 2048)
}

func (f shellFixture) runLocked(prefix []byte, approve func() ([]byte, error)) ([]byte, error) {
	return f.exchange(prefix, approve, "")
}

// Run the shipping two-write protocol with a real sh and a host fileops helper.
// Never give the shell the second half until it has acknowledged the lock.
func (f shellFixture) exchange(prefix []byte, approve func() ([]byte, error), fault string) ([]byte, error) {
	ctx, cancel := context.WithTimeout(context.Background(), 10*time.Second)
	defer cancel()
	cmd := exec.CommandContext(ctx, "/bin/sh", "-s")
	in, err := cmd.StdinPipe()
	if err != nil {
		return nil, err
	}
	out, err := cmd.StdoutPipe()
	if err != nil {
		return nil, err
	}
	var stderr bytes.Buffer
	cmd.Stderr = &stderr
	if err := cmd.Start(); err != nil {
		return nil, err
	}
	local := func(data []byte) []byte {
		data = bytes.ReplaceAll(data, []byte(root), []byte(f.dir))
		return bytes.ReplaceAll(data, []byte(`"$ops"`), []byte(hostFileOps))
	}
	setup := missingUtilities
	if fault == "lost stdout" {
		_ = out.Close()
	}
	if fault == "HUP during mkdir" {
		setup += "mkdir() { command mkdir \"$@\" && kill -HUP $$; }\n"
	}
	reply, sendErr := exchangeRemoval(in, out, append([]byte(setup), local(prefix)...), func() ([]byte, error) {
		if _, err := os.Stat(filepath.Join(f.dir, filepath.Base(installLock))); err != nil {
			return nil, fmt.Errorf("approval without lock: %w", err)
		}
		body, err := approve()
		if err != nil {
			return nil, err
		}
		body = local(body)
		switch fault {
		case "disconnect":
			_ = in.Close()
		case "truncated":
			body = bytes.TrimSuffix(body, []byte("}\n"))
		}
		return body, nil
	})
	waitErr := cmd.Wait()
	if ctx.Err() != nil {
		return nil, ctx.Err()
	}
	if waitErr != nil {
		waitErr = fmt.Errorf("%w: %s", waitErr, stderr.String())
	}
	return reply, errors.Join(sendErr, waitErr)
}

func TestRemovalInteractiveInterruptions(t *testing.T) {
	for _, fault := range []string{"HUP during mkdir", "lost stdout", "rejected", "disconnect", "truncated", "busy"} {
		t.Run(fault, func(t *testing.T) {
			dir := shellFixtureDir(t)
			tx := "GaugeDeck-1111111111111111"
			if err := os.Mkdir(filepath.Join(dir, tx), 0700); err != nil {
				t.Fatal(err)
			}
			live := writePlugin(t, dir, "SupraLink", "130", map[string][]byte{
				"SupraLink.xml": []byte("layout"), "libSupraLink.so": []byte("plugin"),
			})
			lock := filepath.Join(dir, filepath.Base(installLock))
			if fault == "busy" {
				if err := os.Mkdir(lock, 0700); err != nil {
					t.Fatal(err)
				}
			}
			prefix, body := transactionParts(root+"/"+tx, nil, true, false, nil)
			asked := false
			result, err := (shellFixture{dir: dir}).exchange(append(prefix, lockReady...), func() ([]byte, error) {
				asked = true
				if fault == "rejected" {
					return nil, errors.New("preview changed")
				}
				return approvedTransaction([]string{"SupraLink:"}, body), nil
			}, fault)
			wantApproval := fault == "rejected" || fault == "disconnect" || fault == "truncated"
			if err == nil || errors.Is(err, context.DeadlineExceeded) || len(result) != 0 || asked != wantApproval {
				t.Errorf("approved=%v reply=%q err=%v", asked, result, err)
			}
			if _, err := os.Stat(lock); (fault == "busy" && err != nil) || (fault != "busy" && !os.IsNotExist(err)) {
				t.Errorf("wrong lock state: %v", err)
			}
			if _, err := os.Stat(filepath.Join(live, "SupraLink.manifest")); err != nil {
				t.Fatal(err)
			}
		})
	}
}

func TestRemovalPrefersMatchingReleaseMarker(t *testing.T) {
	hash := digest([]byte("untagged plugin"))
	pluginVersions[hash] = "v1.2.2"
	defer delete(pluginVersions, hash)
	for fault, want := range map[string]string{"version": "v1.2.3", "stale version": "v1.2.2"} {
		target, err := inspectRemoval(&removalFixture{slot: "SupraLink", label: "SupraLink", fault: fault})
		if err != nil || target.version != want {
			t.Errorf("%s: got %q, want %q, err=%v", fault, target.version, want, err)
		}
	}
}

func TestReinstallRechecksOwnershipAfterStaging(t *testing.T) {
	for _, fault := range []string{"managed", "replacement", "manifest", "gateway"} {
		t.Run(fault, func(t *testing.T) {
			dir := shellFixtureDir(t)
			saved := nbtappsPackage
			nbtappsPackage = filepath.Join(dir, "managed")
			defer func() { nbtappsPackage = saved }()
			live := writePlugin(t, dir, "BoostDeck", "100", map[string][]byte{
				"BoostDeck.xml":   []byte(`<pluginApps><pluginApp text="SupraLink"/></pluginApps>`),
				"libBoostDeck.so": []byte("_ZTV9SupraLink\x00"),
			})
			changed := false
			progress := func(percent int, _ string) {
				if percent != 75 {
					return
				}
				changed = true
				var err error
				switch fault {
				case "managed":
					err = os.Mkdir(nbtappsPackage, 0700)
				case "manifest":
					err = os.WriteFile(filepath.Join(live, "BoostDeck.manifest"), []byte("<plugin><name>Other</name></plugin>"), 0600)
				case "gateway":
					err = os.WriteFile(filepath.Join(live, "gateway-ip.txt"), []byte("10.30.17.9\n"), 0600)
				default:
					err = os.WriteFile(filepath.Join(live, "libBoostDeck.so"), []byte("stock"), 0600)
				}
				if err != nil {
					t.Fatal(err)
				}
			}
			noGateway := ""
			_, err := installWithProgress(shellFixture{dir: dir}, bundled, "169.254.21.3", panel{1280, 480}, false, progress, &noGateway, apps[0])
			if !changed || err == nil {
				t.Fatalf("changed=%v err=%v", changed, err)
			}
			if _, err := os.Stat(filepath.Join(live, "libBoostDeck.so")); err != nil {
				t.Fatal(err)
			}
			for _, path := range []string{"Plugins/SupraLink", "GaugeDeck-install-lock"} {
				if _, err := os.Stat(filepath.Join(dir, path)); !os.IsNotExist(err) {
					t.Fatalf("%s: %v", path, err)
				}
			}
		})
	}
}

type removalInput struct {
	bytes.Buffer
	closes int
}

func (w *removalInput) Close() error { w.closes++; return nil }

func TestRemovalHandshake(t *testing.T) {
	for _, tc := range []struct {
		reply       string
		approve, ok bool
	}{
		{"", true, false}, {"lock", true, false}, {"denied\n", true, false}, {readyLine, false, false}, {readyLine + "SupraLink\n", true, true},
	} {
		input := new(removalInput)
		output, err := exchangeRemoval(input, strings.NewReader(tc.reply), []byte("prefix"), func() ([]byte, error) {
			if !strings.HasPrefix(tc.reply, readyLine) {
				t.Fatal("rechecked before lock")
			}
			if !tc.approve {
				return nil, errors.New("changed")
			}
			return []byte("body"), nil
		})
		want := "prefix"
		if tc.ok {
			want += "body"
		}
		if (err == nil) != tc.ok || input.closes != 1 || input.String() != want || tc.ok && string(output) != "SupraLink\n" {
			t.Fatalf("%+v: %q %q %v", tc, input.String(), output, err)
		}
	}
}

func TestRemovalEOFReleasesLock(t *testing.T) {
	dir := shellFixtureDir(t)
	tx := root + "/GaugeDeck-1111111111111111"
	prefix, body := transactionParts(tx, nil, true, true, nil)
	for _, partial := range []string{"", "{\napps='SupraLink:'\n" + string(body)} {
		script := append(bytes.Clone(prefix), "echo locked\n"+partial...)
		out, err := (shellFixture{dir: dir}).run("/bin/sh -s", script, 2048)
		if string(out) != readyLine || (partial == "" && err != nil) {
			t.Fatalf("%q %v", out, err)
		}
		if _, err := os.Stat(filepath.Join(dir, "GaugeDeck-install-lock")); !os.IsNotExist(err) {
			t.Fatalf("left lock on EOF: %v", err)
		}
	}
}

func TestRemovalPreview(t *testing.T) {
	for _, tc := range []struct{ slot, label, fault, state string }{
		{"SupraLink", "SupraLink", "", "removable"},
		{legacySlot, "SupraLink", "", "removable"},
		{legacySlot, "BoostDeck", "", "absent"},
		{"", "", "", "absent"},
		{"SupraLink", "Other", "", ""},
		{"SupraLink", "SupraLink", "managed", ""},
		{"SupraLink", "SupraLink", "platform", ""},
		{"SupraLink", "SupraLink", "link", ""},
		{legacySlot, "SupraLink", "wrong connector", ""},
		{legacySlot, "SupraLink", "stock binary", ""},
	} {
		f := &removalFixture{slot: tc.slot, label: tc.label, fault: tc.fault}
		got := removeSupraLink(f, request{CheckOnly: true})
		if got.State != tc.state || (got.RemovalID != "") != (tc.state == "removable") || f.writes != 0 || f.scripts != 0 {
			t.Errorf("preview %+v: %+v", tc, got)
		}
	}
	in := request{Apps: []string{"SupraLink"}, Uninstall: true}
	if !strings.Contains(perform(in, bundledBuild()).Message, "confirm removal") {
		t.Fatal("unconfirmed removal accepted")
	}
}

func TestRemovalRejectsAmbiguousXML(t *testing.T) {
	for _, file := range []string{"SupraLink.xml", "SupraLink.manifest"} {
		dir := shellFixtureDir(t)
		files := localFixture(t, "SupraLink")
		files[file] = append(files[file], "<other/>"...)
		writePlugin(t, dir, "SupraLink", "130", files)
		got := removeSupraLink(shellFixture{dir: dir}, request{CheckOnly: true})
		if got.State != "" || got.RemovalID != "" {
			t.Errorf("accepted a second root in %s: %+v", file, got)
		}
	}
	dir := shellFixtureDir(t)
	files := localFixture(t, "SupraLink")
	files["SupraLink.manifest"] = bytes.Replace(files["SupraLink.manifest"], []byte("<plugin>"), []byte("<plugin><name>Other</name>"), 1)
	if err := checkLocalPayload(files); err == nil {
		t.Error("import accepted conflicting manifest names")
	}
	writePlugin(t, dir, "SupraLink", "130", files)
	if got := removeSupraLink(shellFixture{dir: dir}, request{CheckOnly: true}); got.State != "" {
		t.Fatal("accepted conflicting manifest names", got)
	}
}

func TestRemovalRecognizesVerifiedLocalBuild(t *testing.T) {
	dir := shellFixtureDir(t)
	files := localFixture(t, "Custom dashboard")
	files["SupraLink.manifest"] = bytes.Replace(files["SupraLink.manifest"], []byte("<name>SupraLink</name>"), []byte("<name> SupraLink </name>"), 1)
	if err := checkLocalPayload(files); err != nil {
		t.Fatal(err)
	}
	runner := shellFixture{dir: dir}
	live := writePlugin(t, dir, "SupraLink", "130", files)
	preview := removeSupraLink(runner, request{CheckOnly: true})
	if preview.State != "removable" {
		t.Fatal(preview)
	}
	if err := os.WriteFile(filepath.Join(live, "libSupraLink.so"), []byte("other"), 0600); err != nil {
		t.Fatal(err)
	}
	if got := removeSupraLink(runner, request{CheckOnly: true}); got.State != "" {
		t.Fatal("accepted a custom label with a mismatched library", got)
	}
}

func TestRemovalReleaseMarker(t *testing.T) {
	// Use an untagged plugin even when packaging a previously released dashboard.
	for _, fault := range []string{"version", "stale version"} {
		f := &removalFixture{slot: "SupraLink", label: "SupraLink", fault: fault}
		target, err := inspectRemoval(f)
		if err != nil || (target.version == "v1.2.3") != (fault == "version") {
			t.Fatalf("%s: %+v %v", fault, target, err)
		}
	}
}

func TestRemovalRecheckAndVerification(t *testing.T) {
	for _, fault := range []string{"", "changed", "managed", "locked", "start", "disconnect", "readback", "missing receipt", "rollback"} {
		t.Run(fault, func(t *testing.T) {
			f := &removalFixture{slot: "SupraLink", label: "SupraLink"}
			preview := removeSupraLink(f, request{CheckOnly: true})
			f.fault = fault
			got := removeSupraLink(f, request{RemovalID: preview.RemovalID, KeepSettings: true})
			if got.BackupPath == "" {
				t.Fatal(got)
			}
			switch fault {
			case "changed", "managed", "locked", "start":
				if f.scripts != 0 || got.State != "" || f.released != (fault != "locked" && fault != "start") {
					t.Fatalf("invalid lock or removal: %+v", got)
				}
			case "":
				if got.State != "uninstalled" || f.scripts != 1 {
					t.Fatal(got)
				}
			default:
				if got.State != "unconfirmed" || !strings.Contains(got.Message, got.BackupPath) {
					t.Fatal(got)
				}
			}
		})
	}
}

func TestRemovalAndReinstall(t *testing.T) {
	for _, slot := range []string{"SupraLink", legacySlot} {
		for _, keep := range []bool{false, true} {
			t.Run(fmt.Sprintf("%s/keep=%v", slot, keep), func(t *testing.T) {
				dir := shellFixtureDir(t)
				runner := shellFixture{dir: dir}
				files := supraLinkSettingsFixture([]byte("road"))
				files["gateway-ip.txt"] = []byte("10.30.17.8\n")
				if err := os.WriteFile(filepath.Join(dir, "gateway-ip.txt"), []byte("169.254.21.3\n"), 0600); err != nil {
					t.Fatal(err)
				}
				files[slot+".xml"] = []byte(`<pluginApps><pluginApp text="SupraLink"/></pluginApps>`)
				files["lib"+slot+".so"] = []byte("_ZTV9SupraLink\x00")
				id := "100"
				if slot == "SupraLink" {
					id = "130"
					writePlugin(t, dir, legacySlot, "100", map[string][]byte{"BoostDeck.xml": []byte(`<pluginApps><pluginApp text="BoostDeck"/></pluginApps>`)})
				}
				live := writePlugin(t, dir, slot, id, files)
				preview := removeSupraLink(runner, request{CheckOnly: true})
				if preview.State != "removable" {
					t.Fatal(preview)
				}
				result := removeSupraLink(runner, request{RemovalID: preview.RemovalID, KeepSettings: keep})
				if result.State != "uninstalled" {
					t.Fatal(result)
				}
				if _, err := os.Stat(live); !os.IsNotExist(err) {
					t.Fatal("still installed", err)
				}
				for name, want := range files {
					got, err := os.ReadFile(filepath.Join(dir, filepath.Base(result.BackupPath), "old-"+slot, name))
					if err != nil || !bytes.Equal(got, want) {
						t.Fatalf("backup %s: %v", name, err)
					}
				}
				if again := removeSupraLink(runner, request{CheckOnly: true}); again.State != "absent" {
					t.Fatal("unexpected second preview", again)
				}
				wantGateway := "169.254.21.3"
				if keep {
					wantGateway = "10.30.17.8"
				}
				gateway, err := savedGateway(runner)
				if err != nil || gateway != wantGateway {
					t.Fatalf("reinstall gateway %q, want %q: %v", gateway, wantGateway, err)
				}
				if _, err := installRelease(runner, "v1.2.3", bundled, gateway, panel{1280, 480}, false, nil, &gateway, apps[0]); err != nil {
					t.Fatal(err)
				}
				checkFiles(t, filepath.Join(dir, "Plugins", "SupraLink"), map[string][]byte{"gateway-ip.txt": []byte(wantGateway + "\n")})
				for _, name := range supraLinkSettings {
					got, err := os.ReadFile(filepath.Join(dir, "Plugins", "SupraLink", name))
					if keep && (err != nil || !bytes.Equal(got, files[name])) || !keep && !os.IsNotExist(err) {
						t.Fatalf("restore %s: %v", name, err)
					}
				}
				if _, err := os.Stat(filepath.Join(dir, "SupraLink-settings")); !os.IsNotExist(err) {
					t.Fatal("stale settings", err)
				}
				if slot == "SupraLink" {
					if _, err := os.Stat(filepath.Join(dir, "Plugins", legacySlot, "BoostDeck.xml")); err != nil {
						t.Fatal(err)
					}
				}
			})
		}
	}
}

func TestKeptGatewayRecheckedBeforeReinstall(t *testing.T) {
	dir := shellFixtureDir(t)
	runner := shellFixture{dir: dir}
	saved := filepath.Join(dir, "SupraLink-settings")
	if err := os.Mkdir(saved, 0700); err != nil {
		t.Fatal(err)
	}
	path := filepath.Join(saved, "gateway-ip.txt")
	write := func(address string) {
		t.Helper()
		if err := os.WriteFile(path, []byte(address+"\n"), 0600); err != nil {
			t.Fatal(err)
		}
	}
	write("10.30.17.8")
	if _, err := savedGateway(runner); err == nil {
		t.Fatal("trusted an unmarked settings folder")
	}
	if err := os.WriteFile(filepath.Join(saved, ".supralink"), nil, 0600); err != nil {
		t.Fatal(err)
	}
	original, err := savedGateway(runner)
	if err != nil || original != "10.30.17.8" {
		t.Fatal(original, err)
	}
	progress := func(percent int, _ string) {
		if percent == 75 {
			write("10.30.17.9")
		}
	}
	_, err = installWithProgress(runner, bundled, original, panel{1280, 480}, false, progress, &original, apps[0])
	if err == nil || !strings.Contains(err.Error(), "gateway changed") {
		t.Fatalf("expected a gateway change, got %v", err)
	}
	checkFiles(t, saved, map[string][]byte{"gateway-ip.txt": []byte("10.30.17.9\n")})
	if _, err := install(runner, bundled, "172.21.2.5", panel{1280, 480}, false, apps[0]); err != nil {
		t.Fatal(err)
	}
	checkFiles(t, filepath.Join(dir, "Plugins", "SupraLink"), map[string][]byte{"gateway-ip.txt": []byte("172.21.2.5\n")})
}

func TestRemovalPreviewReportsInterruptedInstall(t *testing.T) {
	dir := shellFixtureDir(t)
	lock := filepath.Join(dir, filepath.Base(installLock))
	if err := os.Symlink("missing", lock); err != nil {
		t.Fatal(err)
	}
	for _, kind := range []string{"link", "directory"} {
		if kind == "directory" {
			if err := os.Remove(lock); err != nil {
				t.Fatal(err)
			}
			if err := os.Mkdir(lock, 0700); err != nil {
				t.Fatal(err)
			}
		}
		got := removeSupraLink(shellFixture{dir: dir}, request{CheckOnly: true})
		if got.State != "" || !strings.Contains(got.Message, installLock) {
			t.Errorf("%s: %+v", kind, got)
		}
	}
}

func TestRemovalRollsBackUnsafeSettings(t *testing.T) {
	dir := shellFixtureDir(t)
	live := writePlugin(t, dir, "SupraLink", "130", map[string][]byte{
		"SupraLink.xml":   []byte(`<pluginApps><pluginApp text="SupraLink"/></pluginApps>`),
		"libSupraLink.so": []byte("plugin"),
	})
	if err := os.Symlink("SupraLink.xml", filepath.Join(live, "tire-profile")); err != nil {
		t.Fatal(err)
	}
	r := shellFixture{dir: dir}
	preview := removeSupraLink(r, request{CheckOnly: true})
	result := removeSupraLink(r, request{RemovalID: preview.RemovalID, KeepSettings: true})
	if !strings.Contains(result.Message, "Cannot preserve tire-profile") {
		t.Fatal(result)
	}
	if _, err := os.Stat(filepath.Join(live, "SupraLink.manifest")); err != nil {
		t.Fatal("rollback failed", err)
	}
	for _, name := range []string{"SupraLink-settings", "GaugeDeck-install-lock"} {
		if _, err := os.Stat(filepath.Join(dir, name)); !os.IsNotExist(err) {
			t.Fatal(name, err)
		}
	}
}
