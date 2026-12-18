package main

import (
	"archive/zip"
	"bytes"
	"cmp"
	"context"
	"errors"
	"fmt"
	"net/http"
	"net/http/httptest"
	"os"
	"path/filepath"
	"strings"
	"sync"
	"testing"
)

func TestReleaseNumbersCompareLikeSemanticVersions(t *testing.T) {
	ordered := []string{"v0.1.0-beta.1", "v0.1.0-beta.2", "v0.1.0-beta.9", "v0.1.0-beta.10", "v0.1.0-beta.9999999999", "v0.1.0-beta.10000000000", "v0.1.0-rc.1", "v0.1.0", "v0.1.1", "v0.2", "v1.0.0-alpha", "v1.0.0"}
	for i, a := range ordered {
		for j, b := range ordered {
			v, ok := parseVersion(a)
			w, ok2 := parseVersion(b)
			if !ok || !ok2 {
				t.Fatal("not a release number", a, b)
			}
			if got, want := compareVersions(v, w), cmp.Compare(i, j); got != want {
				t.Errorf("compare %s %s = %d, want %d", a, b, got, want)
			}
		}
	}
	for _, tag := range []string{"", "v", "latest", "v1..2", "v1.x", "v1.0-", "v1.0-beta..1", "Local build (abc)"} {
		if _, ok := parseVersion(tag); ok {
			t.Errorf("%q read as a release number", tag)
		}
	}
	if !newerTag("v0.1.0-beta.8", "") || newerTag("latest", "") || newerTag("v0.1.0-beta.8", "v0.1.0-beta.8") {
		t.Error("newerTag")
	}
}

// releaseFixture serves GitHub's release list and the dashboard ZIPs of the
// given tags. Asset IDs follow the order of tags.
type releaseFixture struct {
	mu       sync.Mutex
	list     string
	archives map[string][]byte
	entries  map[string]string
}

func newReleaseFixture(t *testing.T, tags ...string) (*releaseFixture, *offlineStore) {
	f := &releaseFixture{archives: map[string][]byte{}, entries: map[string]string{}}
	for i, tag := range tags {
		id := fmt.Sprint(i + 1)
		root := "SupraLink-" + tag + "-T24081I-Dashboard"
		var buf bytes.Buffer
		z := zip.NewWriter(&buf)
		for _, name := range append(append([]string(nil), dashboardFiles...), "SupraLink_ALL_Widgets.zip") {
			w, err := z.Create(root + "/" + dashboardPayload + name)
			if err != nil {
				t.Fatal(err)
			}
			fmt.Fprint(w, offlineFixtureContent(name, "downloaded "))
		}
		if err := z.Close(); err != nil {
			t.Fatal(err)
		}
		f.archives[id] = buf.Bytes()
		f.entries[tag] = fmt.Sprintf(`{"tag_name":%q,"prerelease":true,"assets":[{"id":%s,"name":%q,"digest":"sha256:%s"}]}`,
			tag, id, root+".zip", digest(buf.Bytes()))
	}
	srv := httptest.NewServer(http.HandlerFunc(func(w http.ResponseWriter, r *http.Request) {
		f.mu.Lock()
		defer f.mu.Unlock()
		if r.URL.Path == "/releases" {
			fmt.Fprint(w, f.list)
			return
		}
		if data, ok := f.archives[strings.TrimPrefix(r.URL.Path, "/releases/assets/")]; ok {
			w.Write(data)
			return
		}
		http.NotFound(w, r)
	}))
	t.Cleanup(srv.Close)
	return f, &offlineStore{root: t.TempDir(), api: srv.URL, client: srv.Client()}
}

// publish sets the release list in GitHub's order, most recently published first.
func (f *releaseFixture) publish(tags ...string) {
	f.mu.Lock()
	defer f.mu.Unlock()
	var entries []string
	for _, tag := range tags {
		entries = append(entries, f.entries[tag])
	}
	f.list = "[" + strings.Join(entries, ",") + "]"
}

func TestPublishedAndLocalBuildsStaySelectable(t *testing.T) {
	const older, newest = "v0.1.0-beta.9", "v0.1.0-beta.10"
	f, store := newReleaseFixture(t, older, newest)
	f.publish(older, newest)
	ctx := context.Background()
	best, err := store.newestRelease(ctx)
	if err != nil || best.ID != "2" {
		t.Fatalf("newest: %+v, %v", best, err)
	}
	if list := store.view("").Releases; len(list) != 2 {
		t.Fatalf("missing release: %+v", list)
	}
	for _, id := range []string{"2", "1"} {
		if err := store.download(ctx, id); err != nil {
			t.Fatal(err)
		}
	}
	local, err := store.importLocal("custom.zip", zipFixture(t, dashboardPayload, localFixture(t, "custom")))
	if err != nil {
		t.Fatal(err)
	}
	offline := &offlineStore{root: store.root}
	if v := offline.view(""); len(v.Saved) != 3 || v.Saved[0].ID != local.ID {
		t.Fatalf("offline: %+v", v)
	}
	for id, tag := range map[string]string{"1": older, "2": newest, local.ID: local.Tag, "": dashboardRelease} {
		if b, err := offline.build(id); err != nil || b.release != tag {
			t.Fatalf("offline selection %q: %s, %v", id, b.release, err)
		}
	}
}

func TestInterruptedLegacyDownloadDoesNotHideCompletedRelease(t *testing.T) {
	const a, b = "v0.1.0-beta.7", "v0.1.0-beta.8"
	f, store := newReleaseFixture(t, a, b)
	f.publish(a, b)
	ctx := context.Background()
	if err := store.refreshReleases(ctx); err != nil {
		t.Fatal(err)
	}
	for _, id := range []string{"1", "2"} {
		if err := store.download(ctx, id); err != nil {
			t.Fatal(err)
		}
	}
	root := filepath.Join(store.root, "releases")
	for id, dir := range map[string]string{"1": backupPrefix + "1", "2": ".prepare-123"} {
		if err := os.Rename(filepath.Join(root, id), filepath.Join(root, dir)); err != nil {
			t.Fatal(err)
		}
	}
	offline := &offlineStore{root: store.root}
	if v := offline.view(""); len(v.Saved) != 1 || v.PreferredID != "1" {
		t.Fatalf("interrupted download changed the offline selection: %+v", v)
	}
	if _, err := offline.build("1"); err != nil {
		t.Fatal(err)
	}
}

func TestAMissingConnectionIsReportedAsSuch(t *testing.T) {
	srv := httptest.NewServer(http.NotFoundHandler())
	store := &offlineStore{root: t.TempDir(), api: srv.URL, client: srv.Client()}
	// GitHub answered with an error: the PC is online.
	if _, err := store.newestRelease(context.Background()); err == nil || errors.Is(err, errNoConnection) {
		t.Fatal("an HTTP error is not a missing connection", err)
	}
	srv.Close()
	if _, err := store.newestRelease(context.Background()); !errors.Is(err, errNoConnection) {
		t.Fatal("no connection to GitHub must be reported as such", err)
	}
}
