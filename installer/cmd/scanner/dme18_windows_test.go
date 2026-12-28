//go:build dme18

package main

import (
	"encoding/csv"
	"os"
	"strings"
	"testing"
)

func TestCandidateSurvey(t *testing.T) {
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
