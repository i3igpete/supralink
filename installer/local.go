package main

import (
	"archive/zip"
	"bytes"
	"debug/elf"
	"encoding/json"
	"encoding/xml"
	"errors"
	"fmt"
	"io"
	"os"
	"path"
	"path/filepath"
	"regexp"
	"slices"
	"sort"
	"strings"
	"time"
	"unicode"
)

// A local build is a dashboard ZIP made on this PC, for example with
// tools/package-dashboard.py. It has no published checksum, so the installer
// checks that its files form one SupraLink vehicle build and keeps it apart
// from GitHub releases. Only the most recent ones are kept.
const (
	localBuildsKept   = 5
	localArchiveLimit = 64 << 20
)

var localID = regexp.MustCompile(`^local-[0-9a-f]{12}$`)
var snapshotABI = regexp.MustCompile("SupraLink snapshot ABI: ([1-9][0-9]*)[\n\x00]")

func (s *offlineStore) localRoot() string { return filepath.Join(s.root, "local") }

// importLocal checks a dashboard ZIP and saves its five files like a downloaded
// release. Adding the same ZIP again selects the copy already saved.
func (s *offlineStore) importLocal(name string, archive []byte) (releaseOption, error) {
	if !developerMode() {
		return releaseOption{}, errors.New("Local builds can be added in developer mode only.")
	}
	if len(archive) == 0 {
		return releaseOption{}, errors.New("Choose a dashboard ZIP file.")
	}
	if len(archive) > localArchiveLimit {
		return releaseOption{}, errors.New("The ZIP file is larger than 64 MB.")
	}
	files, err := localDashboardFiles(archive)
	if err != nil {
		return releaseOption{}, err
	}
	if err = checkLocalPayload(files); err != nil {
		return releaseOption{}, err
	}
	sum := digest(archive)
	release := releaseOption{ID: "local-" + sum[:12], Digest: sum, Local: true,
		Tag: fmt.Sprintf("Local %s (%s)", localLabel(name), sum[:12])}

	s.cache.Lock()
	defer s.cache.Unlock()
	parent := s.localRoot()
	if err = os.MkdirAll(parent, 0700); err != nil {
		return releaseOption{}, err
	}
	final := filepath.Join(parent, release.ID)
	if meta, dir, err := s.saved(release.ID); err == nil && meta.Release.Digest == sum {
		if _, err = readyPayload(dir, meta); err == nil {
			now := time.Now()
			if err = os.Chtimes(filepath.Join(dir, "release.json"), now, now); err != nil {
				return releaseOption{}, err
			}
			s.pruneLocal()
			return meta.Release, nil
		}
	}
	dir, err := os.MkdirTemp(parent, ".prepare-*")
	if err != nil {
		return releaseOption{}, err
	}
	defer os.RemoveAll(dir)
	dest := filepath.Join(dir, filepath.FromSlash(dashboardPayload))
	if err = os.MkdirAll(dest, 0700); err != nil {
		return releaseOption{}, err
	}
	meta := preparedRelease{Release: release, Files: map[string]string{}}
	names := dashboardFiles
	if _, ok := files[widgetDB]; ok {
		names = append(slices.Clone(names), widgetDB)
	}
	for _, file := range names {
		if err = os.WriteFile(filepath.Join(dest, file), files[file], 0600); err != nil {
			return releaseOption{}, err
		}
		meta.Files[file] = digest(files[file])
	}
	encoded, err := json.Marshal(meta)
	if err != nil {
		return releaseOption{}, err
	}
	if err = os.WriteFile(filepath.Join(dir, "release.json"), encoded, 0600); err != nil {
		return releaseOption{}, err
	}
	// A damaged copy of the same ZIP is replaced as a whole.
	if err = os.RemoveAll(final); err != nil {
		return releaseOption{}, err
	}
	if err = os.Rename(dir, final); err != nil {
		return releaseOption{}, err
	}
	s.pruneLocal()
	return release, nil
}

// localLabel keeps the file name readable in the release list and reports.
func localLabel(name string) string {
	name = path.Base(strings.ReplaceAll(name, `\`, "/"))
	name = strings.TrimSuffix(name, filepath.Ext(name))
	name = strings.Map(func(r rune) rune {
		if unicode.IsPrint(r) {
			return r
		}
		return -1
	}, name)
	name = strings.TrimSpace(name)
	if runes := []rune(name); len(runes) > 48 {
		name = string(runes[:48])
	}
	if name == "" || name == "." || name == "/" {
		return "build"
	}
	return name
}

// pruneLocal keeps the most recently added local builds. The caller holds s.cache.
func (s *offlineStore) pruneLocal() {
	entries, _ := os.ReadDir(s.localRoot())
	type build struct {
		dir   string
		added time.Time
	}
	var builds []build
	for _, entry := range entries {
		if !entry.IsDir() || !localID.MatchString(entry.Name()) {
			continue
		}
		dir := filepath.Join(s.localRoot(), entry.Name())
		var added time.Time
		if info, err := os.Stat(filepath.Join(dir, "release.json")); err == nil {
			added = info.ModTime()
		}
		builds = append(builds, build{dir, added})
	}
	sort.Slice(builds, func(i, j int) bool { return builds[i].added.After(builds[j].added) })
	for i := localBuildsKept; i < len(builds); i++ {
		_ = os.RemoveAll(builds[i].dir)
	}
}

// localDashboardFiles finds the one folder in the ZIP that holds all five
// dashboard files: a dashboard ZIP, an installer ZIP or a plain folder ZIP.
func localDashboardFiles(archive []byte) (map[string][]byte, error) {
	z, err := zip.NewReader(bytes.NewReader(archive), int64(len(archive)))
	if err != nil {
		return nil, errors.New("The file is not a ZIP archive.")
	}
	folders := map[string]map[string]*zip.File{}
	for _, f := range z.File {
		if f.FileInfo().IsDir() {
			continue
		}
		dir, base := path.Split(strings.ReplaceAll(f.Name, `\`, "/"))
		if !slices.Contains(dashboardFiles, base) && base != widgetDB {
			continue
		}
		if folders[dir] == nil {
			folders[dir] = map[string]*zip.File{}
		}
		if folders[dir][base] != nil {
			return nil, fmt.Errorf("The ZIP contains %s more than once.", dir+base)
		}
		folders[dir][base] = f
	}
	var complete []string
	for dir, found := range folders {
		if !slices.ContainsFunc(dashboardFiles, func(name string) bool { return found[name] == nil }) {
			complete = append(complete, dir)
		}
	}
	// An installer ZIP can hold copies next to payload/SupraLink; that one counts.
	payload := slices.DeleteFunc(slices.Clone(complete), func(dir string) bool { return !strings.HasSuffix(dir, dashboardPayload) })
	if len(complete) > 1 && len(payload) != 0 {
		complete = payload
	}
	switch len(complete) {
	case 0:
		return nil, fmt.Errorf("The ZIP does not contain the five SupraLink files in one folder: %s.", strings.Join(dashboardFiles, ", "))
	case 1:
	default:
		return nil, errors.New("The ZIP contains more than one SupraLink build. Choose a ZIP with one build.")
	}
	files := make(map[string][]byte, len(dashboardFiles)+1)
	for base, f := range folders[complete[0]] {
		if f.UncompressedSize64 > 32<<20 {
			return nil, fmt.Errorf("%s is larger than 32 MB.", base)
		}
		r, err := f.Open()
		if err != nil {
			return nil, fmt.Errorf("Could not read %s from the ZIP: %w", base, err)
		}
		data, err := limitedRead(r, 32<<20)
		r.Close()
		if err != nil {
			return nil, fmt.Errorf("Could not read %s from the ZIP: %w", base, err)
		}
		if len(data) == 0 {
			return nil, fmt.Errorf("%s in the ZIP is empty.", base)
		}
		files[base] = data
	}
	return files, nil
}

// Older test installers accepted this specific unmarked pair. Preserve
// previously imported builds across upgrades.
const unmarkedNativePair = "2e34304f1d90b14168a96ef3d1a59326c160d2cbe207fb1b5dcecd9cf4a3edda " +
	"c15128724ebbbb71cf62fe2f3486f98d1147c08870ee319302d8a9c700a16b1e"

// Token alone accepts XML fragments. Require one complete document, including
// the expected root, and read the optional native pair comment from the manifest.
func localXML(data []byte, root string) (string, error) {
	const prefix = "SupraLink native SHA256 "
	decoder := xml.NewDecoder(bytes.NewReader(data))
	var pair string
	seen := false
	for {
		token, err := decoder.Token()
		if err == io.EOF && seen {
			return pair, nil
		}
		if err != nil {
			return "", err
		}
		switch t := token.(type) {
		case xml.StartElement:
			if seen || t.Name != (xml.Name{Local: root}) {
				return "", fmt.Errorf("expected one <%s> root", root)
			}
			seen = true
			if err := decoder.Skip(); err != nil {
				return "", err
			}
		case xml.CharData:
			if len(bytes.TrimSpace(t)) != 0 {
				return "", errors.New("text outside the root element")
			}
		case xml.Comment:
			if value, ok := strings.CutPrefix(strings.TrimSpace(string(t)), prefix); ok && root == "plugin" {
				if pair != "" {
					return "", errors.New("duplicate native pair")
				}
				pair = value
			}
		case xml.Directive:
			return "", errors.New("unexpected XML directive")
		}
	}
}

// checkLocalPayload rejects builds that would not run in the car: other
// processors, emulator builds, the shared BoostDeck folder, a collector and
// plugin from different builds, and image databases above the HMI limit.
// tools/dashboard_payload.py checks the menus and images in more detail.
func checkLocalPayload(files map[string][]byte) error {
	collector, plugin := files["supralink-collector-qnx"], files["libSupraLink.so"]
	if err := armBinary(collector, elf.ET_EXEC); err != nil {
		return fmt.Errorf("supralink-collector-qnx %w", err)
	}
	if err := armBinary(plugin, elf.ET_DYN); err != nil {
		return fmt.Errorf("libSupraLink.so %w", err)
	}
	if !bytes.Contains(collector, []byte("/var/opt/hmi/data/ID5/Plugins/SupraLink/gateway-ip.txt\x00")) ||
		bytes.Contains(collector, []byte("ID6_FAKE_MOST")) {
		return errors.New("This is not a vehicle build. Build it with tools/build-native.sh, which sets SUPRALINK_VEHICLE_GATEWAY=installer.")
	}
	if !bytes.Contains(plugin, []byte("/var/opt/hmi/data/ID5/Plugins/SupraLink/supralink-collector-qnx\x00")) ||
		bytes.Contains(plugin, []byte("/Plugins/BoostDeck/")) || bytes.Contains(collector, []byte("/Plugins/BoostDeck/")) {
		return errors.New("This build does not use its own SupraLink plugin folder.")
	}
	if worker, dashboard := abiVersions(collector), abiVersions(plugin); len(worker) != 1 || !slices.Equal(worker, dashboard) {
		return errors.New("The collector and plugin come from different builds. Rebuild them together.")
	}
	pair, err := localXML(files["SupraLink.manifest"], "plugin")
	if err != nil {
		return fmt.Errorf("SupraLink.manifest is not valid XML: %w", err)
	}
	var m manifest
	if err := xml.Unmarshal(files["SupraLink.manifest"], &m); err != nil ||
		strings.TrimSpace(m.Name) != apps[0].name || strings.TrimSpace(m.Connector) != apps[0].connector {
		return fmt.Errorf("SupraLink.manifest must name SupraLink with connector %s.", apps[0].connector)
	}
	// Swipe gestures need the widget database the manifest names. One it
	// does not name would not be installed, so it is left out.
	if declared, err := manifestUsesWidgetDB(files["SupraLink.manifest"]); err != nil {
		return fmt.Errorf("SupraLink.manifest: %w", err)
	} else if !declared {
		delete(files, widgetDB)
	} else if widgets := files[widgetDB]; widgets == nil {
		return fmt.Errorf("SupraLink.manifest names %s, but the ZIP does not contain it next to the other files.", widgetDB)
	} else if _, err := zip.NewReader(bytes.NewReader(widgets), int64(len(widgets))); err != nil {
		return fmt.Errorf("%s is not a ZIP archive.", widgetDB)
	}
	if _, err := localXML(files["SupraLink.xml"], "pluginApps"); err != nil {
		return fmt.Errorf("SupraLink.xml is not valid XML: %w", err)
	}
	images := files["SupraLink_ALL_Images.zip"]
	if len(images) >= 1000*1024 {
		return fmt.Errorf("The image database must stay below 1000 KiB for the head unit (it has %d bytes).", len(images))
	}
	if _, err := zip.NewReader(bytes.NewReader(images), int64(len(images))); err != nil {
		return errors.New("SupraLink_ALL_Images.zip is not a ZIP archive.")
	}
	actual := digest(collector) + " " + digest(plugin)
	if pair == "" {
		if actual == unmarkedNativePair {
			return nil
		}
		// Pre-fingerprint ZIPs can also match the installer's exact binaries.
		// A shared ABI alone does not establish that both came from one build.
		worker, err := bundled.ReadFile(dashboardPayload + "supralink-collector-qnx")
		if err != nil {
			return err
		}
		dashboard, err := bundled.ReadFile(dashboardPayload + "libSupraLink.so")
		if err != nil {
			return err
		}
		pair = digest(worker) + " " + digest(dashboard)
	}
	if pair != actual {
		return errors.New("Cannot verify the collector and plugin against the manifest. Rebuild them together with tools/build-native.sh.")
	}
	return nil
}

func armBinary(data []byte, kind elf.Type) error {
	f, err := elf.NewFile(bytes.NewReader(data))
	if err != nil {
		return errors.New("is not a program file.")
	}
	if f.Class != elf.ELFCLASS32 || f.Data != elf.ELFDATA2LSB || f.Machine != elf.EM_ARM || f.Type != kind {
		return errors.New("is not built for the head unit's 32-bit ARM processor.")
	}
	return nil
}

func abiVersions(data []byte) []string {
	var versions []string
	for _, match := range snapshotABI.FindAllSubmatch(data, -1) {
		if v := string(match[1]); !slices.Contains(versions, v) {
			versions = append(versions, v)
		}
	}
	sort.Strings(versions)
	return versions
}
