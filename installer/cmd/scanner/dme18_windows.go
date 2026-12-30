//go:build dme18

package main

import (
	"embed"
	"encoding/csv"
	"errors"
	"flag"
	"fmt"
	"os"
	"strconv"
	"strings"
	"time"
)

const helperPath = "data/dme18.qnx"
const reportExtension = ".csv"

//go:embed data/dme18.qnx data/dme18.tsv
var assets embed.FS

func loadCatalog() catalog {
	// The ordinary scanner checks three known reads on MOST and RPM on HSFZ.
	// Only the 18 provisional fields go into the comparison.
	c := catalog{Fields: []field{
		{Req: "224807", Name: "Engine speed", Length: 2, Width: 2, Signed: true, Mul: 1, Div: 2},
		{Req: "224205", Name: "Boost pressure", Length: 2, Width: 2, Mul: 20, Div: 256},
		{Req: "224300", Name: "Coolant temperature", Length: 2, Width: 2, Signed: true, Mul: 0.1, Div: 1, Add: -273.14},
	}}
	b, err := assets.ReadFile("data/dme18.tsv")
	if err != nil {
		panic(err)
	}
	for _, line := range strings.Split(strings.TrimSpace(string(b)), "\n") {
		req, name, ok := strings.Cut(line, "\t")
		if !ok || !strings.HasPrefix(req, "22") || len(req) != 6 {
			panic("Invalid DME candidate")
		}
		c.Requests = append(c.Requests, req)
		c.Fields = append(c.Fields, field{Req: req, Name: name})
	}
	if len(c.Requests) != 18 {
		panic("Incomplete DME list")
	}
	return c
}

func export(path, source string, _ time.Time, c catalog, samples map[string]sample, _ error) error {
	f, err := os.OpenFile(path, os.O_CREATE|os.O_EXCL|os.O_WRONLY, 0600)
	if err != nil {
		return err
	}
	rows := [][]string{{"Request", "Suggested measurement", source + " result", source + " ms", source + " hex"}}
	for _, q := range c.Requests {
		result, ms, raw := "Not queried", "", ""
		if s, ok := samples[q]; ok {
			result = c.assess(q, s).label()
			ms = strconv.FormatInt(s.MS, 10)
			if s.Raw != "" {
				raw = "0x" + s.Raw
			}
		}
		rows = append(rows, []string{q, c.first(q).Name, result, ms, raw})
	}
	return errors.Join(csv.NewWriter(f).WriteAll(rows), f.Close())
}

func main() {
	mode := flag.String("mode", "", "most | hsfz | demo")
	dir := flag.String("out", "", "new directory for this pass")
	flag.Parse()
	if *dir == "" || (*mode != "most" && *mode != "hsfz" && *mode != "demo") {
		flag.Usage()
		os.Exit(2)
	}
	fmt.Println("  SupraLink DME 18 v0.1.0   /   Raw replies only   /   ECU 0x12")
	if err := launch(*mode, *dir); err != nil {
		fmt.Println("  Stopped:", err)
		os.Exit(1)
	}
}
