package main

import (
	"archive/zip"
	"bytes"
	"debug/elf"
	"encoding/binary"
	"io/fs"
	"maps"
	"os"
	"path/filepath"
	"slices"
	"strings"
	"testing"
	"time"
)

// A header-only 32-bit little-endian ELF file followed by the given strings.
func elfFixture(kind elf.Type, machine elf.Machine, text ...string) []byte {
	h := make([]byte, 52)
	copy(h, "\x7fELF\x01\x01\x01")
	binary.LittleEndian.PutUint16(h[16:], uint16(kind))
	binary.LittleEndian.PutUint16(h[18:], uint16(machine))
	binary.LittleEndian.PutUint32(h[20:], 1)
	binary.LittleEndian.PutUint16(h[40:], 52)
	for _, s := range text {
		h = append(h, s...)
	}
	return h
}

// Synthetic files that pass checkLocalPayload. The note makes builds differ.
func localFixture(t *testing.T, note string) map[string][]byte {
	t.Helper()
	var images bytes.Buffer
	z := zip.NewWriter(&images)
	if _, err := z.Create("5100.png"); err != nil {
		t.Fatal(err)
	}
	if err := z.Close(); err != nil {
		t.Fatal(err)
	}
	files := map[string][]byte{
		"SupraLink.manifest": []byte("<plugin><name>SupraLink</name><config><dependencies><pluginAppConnector><id>130</id>" +
			"</pluginAppConnector></dependencies></config></plugin>"),
		"SupraLink.xml":            []byte("<pluginApps><pluginApp text=\"" + note + "\"/></pluginApps>"),
		"SupraLink_ALL_Images.zip": images.Bytes(),
		"supralink-collector-qnx": elfFixture(elf.ET_EXEC, elf.EM_ARM,
			"/var/opt/hmi/data/ID5/Plugins/SupraLink/gateway-ip.txt\x00", "SupraLink snapshot ABI: 5\n"),
		"libSupraLink.so": elfFixture(elf.ET_DYN, elf.EM_ARM,
			"/var/opt/hmi/data/ID5/Plugins/SupraLink/supralink-collector-qnx\x00", "SupraLink snapshot ABI: 5\x00"),
	}
	files["SupraLink.manifest"] = append(files["SupraLink.manifest"], pairComment(files)...)
	return files
}

func pairComment(files map[string][]byte) []byte {
	return []byte("<!-- SupraLink native SHA256 " + digest(files["supralink-collector-qnx"]) + " " + digest(files["libSupraLink.so"]) + " -->")
}

func zipFixture(t *testing.T, folder string, files map[string][]byte) []byte {
	t.Helper()
	var buf bytes.Buffer
	w := zip.NewWriter(&buf)
	for name, data := range files {
		f, err := w.Create(folder + name)
		if err != nil {
			t.Fatal(err)
		}
		if _, err = f.Write(data); err != nil {
			t.Fatal(err)
		}
	}
	if err := w.Close(); err != nil {
		t.Fatal(err)
	}
	return buf.Bytes()
}

func TestLocalBuildInstallsLikeARelease(t *testing.T) {
	store := offlineStore{root: t.TempDir()}
	developerModeOn(t)
	files := localFixture(t, "first")
	archive := zipFixture(t, "SupraLink/payload/SupraLink/", files)
	added, err := store.importLocal(`C:\Builds\SupraLink-Dashboard.zip`, archive)
	if err != nil {
		t.Fatal(err)
	}
	sum := digest(archive)
	if added.ID != "local-"+sum[:12] || !added.Local || added.Digest != sum ||
		added.Tag != "Local SupraLink-Dashboard ("+sum[:12]+")" {
		t.Fatalf("unexpected local build %+v", added)
	}
	v := store.view("")
	if len(v.Saved) != 1 || v.Saved[0].ID != added.ID || !v.Saved[0].Local || v.PreferredID != added.ID || v.Message != "" {
		t.Fatalf("unexpected library %+v", v)
	}
	b, err := store.build(added.ID)
	if err != nil {
		t.Fatal(err)
	}
	if b.release != added.Tag {
		t.Fatalf("reports would name %q", b.release)
	}
	for name, want := range files {
		if got, err := fs.ReadFile(b.source, dashboardPayload+name); err != nil || !bytes.Equal(got, want) {
			t.Fatalf("%s differs: %v", name, err)
		}
	}

	// The same ZIP again selects the saved copy instead of adding a second one.
	again, err := store.importLocal("renamed.zip", archive)
	if err != nil || again != added {
		t.Fatalf("re-adding gave %+v, %v", again, err)
	}
	if v = store.view(""); len(v.Saved) != 1 {
		t.Fatalf("duplicate local build: %+v", v.Saved)
	}

	// A damaged copy is reported and cannot be installed until it is added again.
	if err = os.Remove(filepath.Join(store.localRoot(), added.ID, "payload", "SupraLink", "libSupraLink.so")); err != nil {
		t.Fatal(err)
	}
	if v = store.view(""); len(v.Saved) != 0 || !strings.Contains(v.Message, "Add these local builds again: "+added.ID) {
		t.Fatalf("damaged local build listed: %+v", v)
	}
	if _, err = store.build(added.ID); err == nil {
		t.Fatal("installed a damaged local build")
	}
	if _, err = store.importLocal("again.zip", archive); err != nil {
		t.Fatal(err)
	}
	if _, err = store.build(added.ID); err != nil {
		t.Fatalf("re-added build: %v", err)
	}
}

func TestLocalBuildFindsTheFilesInCommonLayouts(t *testing.T) {
	files := localFixture(t, "layout")
	installer := map[string][]byte{"SupraLink/x64/SupraLinkInstaller.exe": []byte("MZ")}
	for name, data := range files {
		installer["SupraLink/payload/SupraLink/"+name] = data
		installer["SupraLink/payload/layouts/1280x480/"+name] = data[:1] // Not all five: ignored
	}
	for name, archive := range map[string][]byte{
		"flat":      zipFixture(t, "", files),
		"folder":    zipFixture(t, "build/native/SupraLink/", files),
		"installer": zipFixture(t, "", installer),
	} {
		got, err := localDashboardFiles(archive)
		if err != nil {
			t.Fatalf("%s: %v", name, err)
		}
		for file, want := range files {
			if !bytes.Equal(got[file], want) {
				t.Fatalf("%s: %s differs", name, file)
			}
		}
	}
}

func TestLocalBuildRejectsWhatWouldNotRunInTheCar(t *testing.T) {
	developerModeOn(t)
	change := func(name string, data []byte) map[string][]byte {
		files := localFixture(t, "bad")
		files[name] = data
		return files
	}
	without := localFixture(t, "missing")
	delete(without, "SupraLink.xml")
	twice := map[string][]byte{}
	for name, data := range localFixture(t, "twice") {
		twice["a/"+name], twice["b/"+name] = data, data
	}
	cases := map[string]struct {
		archive []byte
		want    string
	}{
		"not a zip":   {[]byte("not a zip"), "not a ZIP archive"},
		"empty":       {nil, "Choose a dashboard ZIP"},
		"missing":     {zipFixture(t, "", without), "five SupraLink files"},
		"two builds":  {zipFixture(t, "", twice), "more than one SupraLink build"},
		"x86 plugin":  {zipFixture(t, "", change("libSupraLink.so", elfFixture(elf.ET_DYN, elf.EM_X86_64))), "32-bit ARM"},
		"text plugin": {zipFixture(t, "", change("libSupraLink.so", []byte("#!/bin/sh\n"))), "not a program file"},
		"emulator collector": {zipFixture(t, "", change("supralink-collector-qnx",
			elfFixture(elf.ET_EXEC, elf.EM_ARM, "160.48.199.253\x00SupraLink snapshot ABI: 5\n"))), "not a vehicle build"},
		"BoostDeck folder": {zipFixture(t, "", change("libSupraLink.so", elfFixture(elf.ET_DYN, elf.EM_ARM,
			"/var/opt/hmi/data/ID5/Plugins/BoostDeck/supralink-collector-qnx\x00SupraLink snapshot ABI: 5\x00"))), "own SupraLink plugin folder"},
		"ABI mismatch": {zipFixture(t, "", change("libSupraLink.so", elfFixture(elf.ET_DYN, elf.EM_ARM,
			"/var/opt/hmi/data/ID5/Plugins/SupraLink/supralink-collector-qnx\x00SupraLink snapshot ABI: 8\x00"))), "different builds"},
		"connector": {zipFixture(t, "", change("SupraLink.manifest", []byte("<plugin><name>SupraLink</name><config><dependencies>"+
			"<pluginAppConnector><id>100</id></pluginAppConnector></dependencies></config></plugin>"))), "connector 130"},
		"broken layout": {zipFixture(t, "", change("SupraLink.xml", []byte("<pluginApps>"))), "not valid XML"},
		"large images":  {zipFixture(t, "", change("SupraLink_ALL_Images.zip", make([]byte, 1000*1024))), "below 1000 KiB"},
	}
	for name, c := range cases {
		store := offlineStore{root: t.TempDir()}
		if _, err := store.importLocal(name+".zip", c.archive); err == nil || !strings.Contains(err.Error(), c.want) {
			t.Errorf("%s: got %v, want %q", name, err, c.want)
		}
		if entries, _ := os.ReadDir(store.localRoot()); len(entries) != 0 {
			t.Errorf("%s: kept %d entries", name, len(entries))
		}
	}
}

func TestLocalBuildRequiresOneXMLRoot(t *testing.T) {
	for _, name := range []string{"SupraLink.xml", "SupraLink.manifest"} {
		for _, outside := range []string{"plain text", "<another/>", "   "} {
			files := localFixture(t, "layout")
			if outside == "   " {
				files[name] = []byte(outside)
			} else {
				files[name] = append(files[name], outside...)
			}
			if err := checkLocalPayload(files); err == nil {
				t.Errorf("%s accepted invalid document with %q", name, outside)
			}
		}
	}
	for _, layout := range []string{"plain text", "<other/>", "<pluginApps/><pluginApps/>"} {
		files := localFixture(t, "layout")
		files["SupraLink.xml"] = []byte(layout)
		if err := checkLocalPayload(files); err == nil {
			t.Errorf("accepted %q", layout)
		}
	}
}

func TestLocalBuildRequiresMatchingNativePair(t *testing.T) {
	developerModeOn(t)
	for _, name := range []string{"libSupraLink.so", "supralink-collector-qnx", "SupraLink.manifest"} {
		files := localFixture(t, "same ABI")
		if name == "SupraLink.manifest" {
			files[name], _, _ = bytes.Cut(files[name], []byte("<!--"))
		} else {
			files[name] = append(files[name], "another build"...)
		}
		store := offlineStore{root: t.TempDir()}
		if _, err := store.importLocal("mixed.zip", zipFixture(t, "", files)); err == nil || !strings.Contains(err.Error(), "Cannot verify the collector and plugin") {
			t.Errorf("expected a pair verification error for changed %s, got %v", name, err)
		}
	}
}

func TestLocalCacheRechecksEarlierImports(t *testing.T) {
	// Simulate an older installer that accepted and indexed invalid XML.
	dir := t.TempDir()
	if err := os.MkdirAll(filepath.Join(dir, dashboardPayload), 0700); err != nil {
		t.Fatal(err)
	}
	files := localFixture(t, "cache")
	files["SupraLink.xml"] = []byte("plain text")
	meta := preparedRelease{Release: releaseOption{Local: true}, Files: map[string]string{}}
	for name, data := range files {
		if err := os.WriteFile(filepath.Join(dir, dashboardPayload, name), data, 0600); err != nil {
			t.Fatal(err)
		}
		meta.Files[name] = digest(data)
	}
	if _, err := readyPayload(dir, meta); err == nil {
		t.Fatal("previously cached invalid layout is still available")
	}
}

func TestLocalBuildsKeepTheMostRecent(t *testing.T) {
	store := offlineStore{root: t.TempDir()}
	developerModeOn(t)
	start := time.Now().Add(-time.Hour)
	var ids []string
	for i := 0; i <= localBuildsKept; i++ {
		added, err := store.importLocal("build.zip", zipFixture(t, "", localFixture(t, string(rune('a'+i)))))
		if err != nil {
			t.Fatal(err)
		}
		ids = append(ids, added.ID)
		when := start.Add(time.Duration(i) * time.Minute)
		if err = os.Chtimes(filepath.Join(store.localRoot(), added.ID, "release.json"), when, when); err != nil {
			t.Fatal(err)
		}
	}
	store.pruneLocal()
	v := store.view("")
	if len(v.Saved) != localBuildsKept || v.PreferredID != ids[len(ids)-1] {
		t.Fatalf("kept %d builds, preferred %s", len(v.Saved), v.PreferredID)
	}
	for i, saved := range v.Saved {
		if saved.ID != ids[len(ids)-1-i] {
			t.Fatalf("position %d holds %s", i, saved.ID)
		}
	}
	if _, err := os.Stat(filepath.Join(store.localRoot(), ids[0])); !os.IsNotExist(err) {
		t.Fatalf("oldest build kept: %v", err)
	}
}

// The release build in the repository must pass the same checks, so a ZIP made
// with tools/package-dashboard.py from a vehicle build is accepted.
func TestBundledPayloadPassesLocalChecks(t *testing.T) {
	developerModeOn(t)
	files := map[string][]byte{}
	for _, name := range append(slices.Clone(dashboardFiles), widgetDB) {
		data, err := fs.ReadFile(bundled, dashboardPayload+name)
		if err != nil {
			t.Fatal(err)
		}
		files[name] = data
	}
	if err := checkLocalPayload(files); err != nil {
		t.Fatal(err)
	}
	// Existing ZIPs may lack the native pair comment. Only the exact
	// bundled binaries should be accepted in that case.
	files["SupraLink.manifest"], _, _ = bytes.Cut(files["SupraLink.manifest"], []byte("<!-- SupraLink native SHA256 "))
	store := offlineStore{root: t.TempDir()}
	if _, err := store.importLocal("dashboard.zip", zipFixture(t, dashboardPayload, files)); err != nil {
		t.Fatal(err)
	}
	files["libSupraLink.so"] = append(files["libSupraLink.so"], 0)
	if _, err := store.importLocal("changed.zip", zipFixture(t, dashboardPayload, files)); err == nil {
		t.Fatal("accepted a changed plugin without a build fingerprint")
	}
}

func TestLocalLabel(t *testing.T) {
	for in, want := range map[string]string{
		`C:\Users\me\SupraLink-Dashboard.zip`: "SupraLink-Dashboard",
		"../../evil\x00name.zip":              "evilname",
		".zip":                                "build",
		strings.Repeat("x", 80) + ".zip":      strings.Repeat("x", 48),
	} {
		if got := localLabel(in); got != want {
			t.Errorf("localLabel(%q) = %q, want %q", in, got, want)
		}
	}
}

// Current builds name a widget database for swipe gestures in their manifest.
func TestLocalBuildKeepsTheWidgetDatabase(t *testing.T) {
	store := offlineStore{root: t.TempDir()}
	developerModeOn(t)
	files := localFixture(t, "widgets")
	files["SupraLink.manifest"] = []byte("<plugin><name>SupraLink</name><config><dependencies><pluginAppConnector><id>130</id>" +
		"</pluginAppConnector></dependencies><parameters><WidgetDBFile>{pluginDir}/" + widgetDB +
		"</WidgetDBFile></parameters></config></plugin>")
	files["SupraLink.manifest"] = append(files["SupraLink.manifest"], pairComment(files)...)
	files[widgetDB] = zipFixture(t, "", map[string][]byte{"widgets.xml": []byte("<widgets/>")})
	added, err := store.importLocal("SupraLink-Dashboard.zip", zipFixture(t, "payload/SupraLink/", files))
	if err != nil {
		t.Fatal(err)
	}
	if v := store.view(""); len(v.Saved) != 1 || v.Message != "" {
		t.Fatalf("the local build with widgets was not kept: %+v", v)
	}
	b, err := store.build(added.ID)
	if err != nil {
		t.Fatal(err)
	}
	if got, err := fs.ReadFile(b.source, dashboardPayload+widgetDB); err != nil || !bytes.Equal(got, files[widgetDB]) {
		t.Fatalf("widget database differs: %v", err)
	}

	missing := maps.Clone(files)
	delete(missing, widgetDB)
	if _, err = store.importLocal("no-widgets.zip", zipFixture(t, "", missing)); err == nil || !strings.Contains(err.Error(), widgetDB) {
		t.Fatalf("a manifest without its widget database was accepted: %v", err)
	}

	// A widget database the manifest does not name is left out.
	unnamed := localFixture(t, "unnamed")
	unnamed[widgetDB] = files[widgetDB]
	added, err = store.importLocal("unnamed.zip", zipFixture(t, "", unnamed))
	if err != nil {
		t.Fatal(err)
	}
	if b, err = store.build(added.ID); err != nil {
		t.Fatal(err)
	}
	if _, err = fs.Stat(b.source, dashboardPayload+widgetDB); err == nil {
		t.Fatal("kept a widget database the manifest does not name")
	}
}
