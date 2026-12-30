//go:build dme18

package main

import (
	"context"
	"encoding/csv"
	"os"
	"os/exec"
	"path/filepath"
	"slices"
	"strings"
	"testing"
	"time"
)

func TestCandidateSurvey(t *testing.T) {
	for _, f := range loadCatalog().Fields {
		if strings.Contains(f.Name, "2026-12-28") {
			t.Fatalf("published date leaked into a fresh scan: %q", f.Name)
		}
	}
	var seen []string
	path, err := survey(t.TempDir(), "SIMULATED", func(q string) (sample, error) {
		seen = append(seen, q)
		switch q {
		case "224807":
			return sample{Raw: "624807051F"}, nil
		case "224AAB":
			return sample{Raw: "624AAB0000", MS: 41}, nil
		case "224A36":
			return sample{Raw: "624A36"}, nil
		case "225530":
			return sample{Raw: "62553111"}, nil
		case "22554C":
			return sample{Issue: "Timeout"}, nil
		case "225593":
			return sample{Raw: "7F2278"}, nil
		case "225594":
			return sample{Raw: "7F0131"}, nil
		}
		return sample{Raw: "7F2231"}, nil
	})
	if err != nil {
		t.Fatal(err)
	}
	if strings.Join(seen, " ") != "224807 224AAB 224A36 225530 22554C 225593 225594 22565B 22565D 225717 225745 225746 225776 2257AD 2257DB 22580B 225804 225806 22594F" {
		t.Fatal(seen)
	}
	f, err := os.Open(path)
	if err != nil {
		t.Fatal(err)
	}
	defer f.Close()
	rows, err := csv.NewReader(f).ReadAll()
	if err != nil || len(rows) != 19 {
		t.Fatal(len(rows), err)
	}
	for i, want := range []string{"Raw only", "Empty payload", "Wrong echo", "Timeout", "Pending", "Wrong echo", "NRC 31"} {
		if rows[i+1][2] != want {
			t.Errorf("row %d: %v, want %s", i+1, rows[i+1], want)
		}
	}
	if rows[1][3] != "41" || rows[1][4] != "0x624AAB0000" || !strings.Contains(rows[0][2], "SIMULATED") {
		t.Fatal(rows[:2])
	}
}

func TestCandidatePartial(t *testing.T) {
	path, err := survey(t.TempDir(), "HSFZ", func(q string) (sample, error) { return sample{Issue: "Timeout"}, nil })
	if err == nil || !strings.HasSuffix(path, "-partial.csv") {
		t.Fatal(path, err)
	}
	b, err := os.ReadFile(path)
	if err != nil || strings.Count(string(b), "Not queried") != 18 {
		t.Fatal(string(b), err)
	}
}

// Stand in for the scanner subprocess with real CSV exports and no network.
func TestMain(m *testing.M) {
	if os.Getenv("SUPRALINK_DME18_FIXTURE") != "1" {
		os.Exit(m.Run())
	}
	if len(os.Args) != 5 || os.Args[1] != "-mode" || os.Args[3] != "-out" {
		os.Exit(2)
	}
	source, dir := strings.ToUpper(os.Args[2]), os.Args[4]
	attempt := filepath.Base(dir)
	if attempt == "5-MOST" { // Connection failed before polling.
		os.Exit(1)
	}
	if os.MkdirAll(dir, 0700) != nil {
		os.Exit(2)
	}
	c := loadCatalog()
	if source == "HSFZ" {
		slices.Reverse(c.Requests)
	}
	samples := map[string]sample{}
	for i, q := range c.Requests {
		if attempt == "3-MOST" && i >= 6 {
			break
		}
		samples[q] = sample{Raw: "62" + q[2:] + "00", MS: int64(attempt[0] - '0')}
	}
	if attempt == "6-MOST" { // A failed export left an incomplete CSV.
		c.Requests = c.Requests[:4]
	}
	if export(filepath.Join(dir, "fixture.csv"), source, time.Now(), c, samples, nil) != nil {
		os.Exit(2)
	}
	if attempt == "7-MOST" { // Truncated in the last hex cell, still 18 rows.
		path := filepath.Join(dir, "fixture.csv")
		info, err := os.Stat(path)
		if err != nil || os.Truncate(path, info.Size()-2) != nil {
			os.Exit(2)
		}
		os.Exit(1)
	}
	if attempt == "3-MOST" || attempt == "6-MOST" {
		os.Exit(1)
	}
	os.Exit(0)
}

func TestDME18Menu(t *testing.T) {
	dir := t.TempDir()
	launcher := filepath.Join(dir, "Run-DME18.ps1")
	for from, to := range map[string]string{
		"../../../tools/Run-DME18.ps1": launcher,
		os.Args[0]:                     filepath.Join(dir, "SupraLink-DME18-v0.1.0-Windows-x64.exe"),
	} {
		b, e := os.ReadFile(from)
		if e != nil {
			t.Fatal(e)
		}
		if e = os.WriteFile(to, b, 0600); e != nil {
			t.Fatal(e)
		}
	}
	ctx, cancel := context.WithTimeout(context.Background(), 30*time.Second)
	defer cancel()
	cmd := exec.CommandContext(ctx, "powershell.exe", "-NoProfile", "-ExecutionPolicy", "RemoteSigned", "-File", launcher, "-OutputRoot", dir)
	cmd.Env = append(os.Environ(), "SUPRALINK_DME18_FIXTURE=1")
	cmd.Stdin = strings.NewReader("1\n\n2\n3\n2\n2\n2\n3\nQ\n")
	output, err := cmd.CombinedOutput()
	files, _ := filepath.Glob(filepath.Join(dir, "DME18-*", "Comparison*.csv"))
	if err != nil || len(files) != 4 {
		t.Fatalf("%v %v %s", files, err, output)
	}
	for i, pair := range []string{"12", "32", "34", "38"} {
		if filepath.Base(files[i]) != "Comparison-MOST"+pair[:1]+"-HSFZ"+pair[1:]+".csv" {
			t.Fatal(files)
		}
		b, e := os.ReadFile(files[i])
		if e != nil {
			t.Fatal(e)
		}
		rows, e := csv.NewReader(strings.NewReader(strings.TrimPrefix(string(b), "\uFEFF"))).ReadAll()
		if e != nil || len(rows) != 19 {
			t.Fatal(e, len(rows))
		}
		for j, r := range rows[1:] {
			if len(r) != 8 || r[6] != pair[1:] || r[7] != "0x62"+r[0][2:]+"00" {
				t.Fatal(r)
			}
			if i > 0 && j >= 6 {
				if r[2] != "Not queried" || r[4] != "" {
					t.Fatal(r)
				}
			} else if r[3] != pair[:1] || r[4] != r[7] {
				t.Fatal(r)
			}
		}
	}
}
