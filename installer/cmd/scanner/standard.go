//go:build scanner

package main

import (
	"embed"
	"strconv"
	"strings"
)

const helperPath = "data/most.qnx"
const reportExtension = ".xlsx"

//go:embed data/fields.tsv data/can.tsv data/most.qnx
var assets embed.FS

func loadCatalog() catalog {
	var c catalog
	rows := func(file string) [][]string {
		b, e := assets.ReadFile("data/" + file + ".tsv")
		if e != nil {
			panic("Run tools/build-scanner.ps1 to generate catalog assets")
		}
		var rows [][]string
		for _, line := range strings.Split(strings.TrimSpace(string(b)), "\n") {
			rows = append(rows, strings.Split(line, "\t"))
		}
		return rows
	}
	num := func(x string) float64 {
		v, e := strconv.ParseFloat(x, 64)
		if e != nil {
			panic(e)
		}
		return v
	}
	lengths := map[string]int{}
	c.CAN = rows("can")
	for _, r := range rows("fields") {
		f := field{r[0], r[1], r[2], int(num(r[3])), int(num(r[4])), 0, r[5] == "signed", num(r[6]), num(r[7]), num(r[8])}
		if lengths[f.Req] == 0 {
			c.Requests = append(c.Requests, f.Req)
		}
		lengths[f.Req] = max(lengths[f.Req], f.Offset+f.Width)
		c.Fields = append(c.Fields, f)
	}
	// These service 01 PIDs return bank pairs. Only the first bank is catalogued.
	lengths["0155"], lengths["0156"] = 2, 2
	for i, f := range c.Fields {
		c.Fields[i].Length = lengths[f.Req]
	}
	if len(c.Requests) != 578 || len(c.Fields) != 582 || len(c.CAN) != 33 {
		panic("Incomplete catalog")
	}
	return c
}
