//go:build !windows

package main

import (
	"net"

	"golang.org/x/sys/unix"
)

// Preserve link-local discovery on Unix. Private discovery requires
// the Windows hardware media classifier.
const privateDiscovery = false

func vehicleMedia(nic net.Interface) (wired, eligible bool) {
	return true, len(nic.HardwareAddr) == 6
}

func enableBroadcast(fd uintptr) error {
	return unix.SetsockoptInt(int(fd), unix.SOL_SOCKET, unix.SO_BROADCAST, 1)
}
