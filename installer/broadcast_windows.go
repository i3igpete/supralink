package main

import (
	"net"

	"golang.org/x/sys/windows"
)

const privateDiscovery = true

func vehicleMedia(nic net.Interface) (wired, eligible bool) {
	row := windows.MibIfRow2{InterfaceIndex: uint32(nic.Index)}
	if windows.GetIfEntry2Ex(0, &row) != nil {
		return false, false
	}
	return physicalMedia(row)
}

func physicalMedia(row windows.MibIfRow2) (wired, eligible bool) {
	const hardwareInterface = 1
	if row.InterfaceAndOperStatusFlags&hardwareInterface == 0 {
		return false, false
	}
	wired = row.Type == windows.IF_TYPE_ETHERNET_CSMACD
	return wired, wired || row.Type == windows.IF_TYPE_IEEE80211
}

func enableBroadcast(fd uintptr) error {
	return windows.SetsockoptInt(windows.Handle(fd), windows.SOL_SOCKET, windows.SO_BROADCAST, 1)
}
