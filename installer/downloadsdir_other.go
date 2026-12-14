//go:build !windows

package main

import (
	"os"
	"path/filepath"
)

// userDownloads returns the user's Downloads folder.
func userDownloads() string {
	home, err := os.UserHomeDir()
	if err != nil {
		return ""
	}
	return filepath.Join(home, "Downloads")
}
