//go:build scanner

package main

import (
	"flag"
	"fmt"
	"os"
	"path/filepath"
	"strings"
)

func main() {
	mode := flag.String("mode", "", "most | hsfz | demo | adapters")
	home, _ := os.UserHomeDir()
	dir := flag.String("out", filepath.Join(home, "Documents", "SupraLink Scans"), "folder for local Excel and JSONL files")
	flag.Parse()
	fmt.Println("\n  SUPRALINK    /    B58 DIAGNOSTIC SCANNER    /    v0.1.3")
	fmt.Println("  543 enhanced DIDs     35 standard PIDs     33 PT-CAN references")
	interactive := *mode == ""
	if interactive {
		fmt.Println("\n  1    MOST via head-unit SSH    (wired ENET)")
		fmt.Println("  2    HSFZ via gateway          (separate run)")
		fmt.Println("  3    Offline demonstration     (synthetic)")
		fmt.Println("  4    Check for local ENET adapters")
		fmt.Println("  Q    Quit")
		switch strings.ToLower(ask("\n  Select [1] > ")) {
		case "1", "":
			*mode = "most"
		case "2":
			*mode = "hsfz"
		case "3":
			*mode = "demo"
		case "4":
			*mode = "adapters"
		default:
			return
		}
	}
	err := launch(*mode, *dir)
	if err != nil {
		fmt.Println("\n  Stopped:", err)
	}
	if interactive {
		ask("\n  Press Enter to close. ")
	}
	if err != nil {
		os.Exit(1)
	}
}
