//go:build !windows

package main

import (
	"os"
	"path/filepath"
)

// Link publishes the complete file without replacing an existing name.
// The caller removes the staging link.
func publishDownload(staged, path string) error {
	return os.Link(staged, path)
}

// userDownloads returns the user's Downloads folder.
func userDownloads() string {
	home, err := os.UserHomeDir()
	if err != nil {
		return ""
	}
	return filepath.Join(home, "Downloads")
}
