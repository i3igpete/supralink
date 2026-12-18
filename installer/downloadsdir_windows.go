//go:build windows

package main

import "golang.org/x/sys/windows"

// MoveFile refuses to replace the destination, including on volumes without hard links.
func publishDownload(staged, path string) error {
	from, err := windows.UTF16PtrFromString(staged)
	if err != nil {
		return err
	}
	to, err := windows.UTF16PtrFromString(path)
	if err != nil {
		return err
	}
	return windows.MoveFile(from, to)
}

// userDownloads returns the user's Downloads folder, also when it was moved.
func userDownloads() string {
	path, err := windows.KnownFolderPath(windows.FOLDERID_Downloads, windows.KF_FLAG_CREATE)
	if err != nil {
		return ""
	}
	return path
}
