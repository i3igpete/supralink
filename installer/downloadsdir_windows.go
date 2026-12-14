//go:build windows

package main

import "golang.org/x/sys/windows"

// userDownloads returns the user's Downloads folder, also when it was moved.
func userDownloads() string {
	path, err := windows.KnownFolderPath(windows.FOLDERID_Downloads, windows.KF_FLAG_CREATE)
	if err != nil {
		return ""
	}
	return path
}
