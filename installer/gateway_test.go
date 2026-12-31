package main

import (
	"os"
	"path/filepath"
	"strings"
	"testing"
)

func TestSavedDashboardGateway(t *testing.T) {
	dir := shellFixtureDir(t)
	runner := shellFixture{dir: dir}
	if got, err := savedGateway(runner); err != nil || got != "" {
		t.Fatal(got, err)
	}
	slot := writePlugin(t, dir, "SupraLink", "130", nil)
	for _, where := range []string{dir, slot} {
		ip := "10.20.1.9"
		if where == slot {
			ip = "172.17.30.1"
		}
		if err := os.WriteFile(filepath.Join(where, "gateway-ip.txt"), []byte(ip+"\r\n"), 0644); err != nil {
			t.Fatal(err)
		}
		if got, err := savedGateway(runner); err != nil || got != ip {
			t.Fatal(got, err)
		}
	}
	if err := os.WriteFile(filepath.Join(slot, "gateway-ip.txt"), []byte("invalid"), 0644); err != nil {
		t.Fatal(err)
	}
	if _, err := savedGateway(runner); err == nil {
		t.Fatal("silently replacing malformed gateway")
	}
}

func TestLegacyGatewayMigration(t *testing.T) {
	for _, name := range []string{"SupraLink", "BoostDeck"} {
		t.Run(name, func(t *testing.T) {
			dir := shellFixtureDir(t)
			r := shellFixture{dir: dir}
			writePlugin(t, dir, legacySlot, "100", map[string][]byte{
				"BoostDeck.xml":   []byte("<pluginApps><pluginApp text=\"" + name + "\"/></pluginApps>"),
				"libBoostDeck.so": []byte("_ZTV9" + name + "\x00"),
				"gateway-ip.txt":  []byte("10.30.20.1\n"),
			})
			if err := os.WriteFile(filepath.Join(dir, "gateway-ip.txt"), []byte("169.254.1.7\n"), 0644); err != nil {
				t.Fatal(err)
			}
			want := "169.254.1.7"
			if name == "SupraLink" {
				want = "10.30.20.1"
			}
			got, err := savedGateway(r)
			if err != nil || got != want {
				t.Fatalf("gateway %q, want %q, err %v", got, want, err)
			}
			writePlugin(t, dir, "SupraLink", "130", map[string][]byte{"gateway-ip.txt": []byte("172.21.2.5\n")})
			if got, err := savedGateway(r); err != nil || got != "172.21.2.5" {
				t.Fatal(got, err)
			}
		})
	}
}

func TestGatewayChangedDuringUpload(t *testing.T) {
	dir := shellFixtureDir(t)
	original := "169.254.76.53"
	slot := writePlugin(t, dir, "SupraLink", "130", map[string][]byte{"gateway-ip.txt": []byte(original + "\n")})
	path := filepath.Join(slot, "gateway-ip.txt")
	newer := []byte("10.30.17.9\n")
	progress := func(percent int, _ string) {
		if percent == 75 {
			if err := os.WriteFile(path, newer, 0600); err != nil {
				t.Fatal(err)
			}
		}
	}
	_, err := installWithProgress(shellFixture{dir: dir}, bundled, original, panel{1280, 480}, false, progress, &original, apps[0])
	if err == nil || !strings.Contains(err.Error(), "gateway changed") {
		t.Fatalf("expected concurrent gateway change to stop publication, got %v", err)
	}
	checkFiles(t, slot, map[string][]byte{"gateway-ip.txt": newer})
	if _, err := os.Stat(filepath.Join(dir, filepath.Base(installLock))); !os.IsNotExist(err) {
		t.Fatal("lock left behind", err)
	}
}

func TestGatewayWarning(t *testing.T) {
	for _, tc := range []struct{ entered, discovered, want string }{
		{"", "", "169.254.21.3"},
		{"", "169.254.21.3", "169.254.21.3"},
		{"", "169.254.90.1", "169.254.90.1"},
		{"169.254.11.2", "169.254.90.1", "169.254.11.2"},
		{"169.254.21.3", "", "169.254.21.3"},
	} {
		ip, warning := installGateway(tc.entered, tc.discovered)
		fallback := tc.entered == "" && tc.discovered == ""
		if strings.Contains(warning, "will search") {
			t.Fatal("Older dashboard builds may not support discovery")
		}
		if ip != tc.want || (warning != "") != fallback || fallback && !strings.Contains(warning, ip) {
			t.Fatalf("%+v got %q %q", tc, ip, warning)
		}
	}
}

func TestGatewayPublicationGuard(t *testing.T) {
	for _, tc := range []struct {
		name, saved, current string
		reject               bool
	}{
		{"none", "", "", false},
		{"appeared", "", "10.0.0.1\n", true},
		{"removed", "10.0.0.1", "", true},
		{"CRLF", "10.0.0.1", "10.0.0.1\r\n", false},
		{"LF", "10.0.0.1", "10.0.0.1\n", false},
		{"bare", "10.0.0.1", "10.0.0.1", false},
		{"malformed", "10.0.0.1", "10.0.0.1\n\n", true},
	} {
		t.Run(tc.name, func(t *testing.T) {
			dir := shellFixtureDir(t)
			if tc.current != "" {
				if err := os.WriteFile(filepath.Join(dir, "gateway-ip.txt"), []byte(tc.current), 0600); err != nil {
					t.Fatal(err)
				}
			}
			target, _ := installGateway(tc.saved, "")
			_, err := installWithProgress(shellFixture{dir: dir}, bundled, target, panel{1280, 480}, false, nil, &tc.saved, apps[0])
			if tc.reject != (err != nil) || err != nil && !strings.Contains(err.Error(), "gateway changed") {
				t.Fatalf("unexpected publication result: %v", err)
			}
		})
	}
}

func TestGatewayMustStillMatchConfirmation(t *testing.T) {
	in := request{CheckedGateway: "10.30.17.8"}
	if !in.gatewayConfirmed("10.30.17.8", "") {
		t.Fatal("unchanged setting rejected")
	}
	if in.gatewayConfirmed("10.30.17.9", "") {
		t.Error("changed saved gateway accepted")
	}
	ip, warning := installGateway("", "")
	if in.gatewayConfirmed(ip, warning) {
		t.Error("missing saved gateway silently replaced by default")
	}
	in.CheckedGateway = ip
	if in.gatewayConfirmed(ip, warning) {
		t.Error("default warning was never confirmed")
	}
	in.DefaultConfirmed = true
	if !in.gatewayConfirmed(ip, warning) {
		t.Error("confirmed default rejected")
	}
}

func TestPrivateDiscoveryIsNotHeadUnitConfiguration(t *testing.T) {
	for _, adapter := range []string{"10.22.3.4", "172.31.99.1", "192.168.8.1"} {
		ip, warning := installGateway("", adapter)
		if ip != "169.254.21.3" || warning == "" {
			t.Errorf("adapter %s became dashboard gateway %s without confirmation", adapter, ip)
		}
		if ip, warning := installGateway("10.50.2.7", adapter); ip != "10.50.2.7" || warning != "" {
			t.Fatalf("explicit head-unit target lost: %s %s", ip, warning)
		}
	}
}
