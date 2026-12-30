package main

import (
	"testing"

	"golang.org/x/sys/windows"
)

func TestPhysicalVehicleMedia(t *testing.T) {
	for _, tc := range []struct {
		kind            uint32
		flags           uint8
		wired, eligible bool
	}{
		{windows.IF_TYPE_ETHERNET_CSMACD, 1, true, true},
		{windows.IF_TYPE_IEEE80211, 1, false, true},
		{windows.IF_TYPE_ETHERNET_CSMACD, 0, false, false},
		{windows.IF_TYPE_TUNNEL, 1, false, false},
		{windows.IF_TYPE_PPP, 1, false, false},
		{243, 1, false, false}, // WWAN
	} {
		wired, eligible := physicalMedia(windows.MibIfRow2{Type: tc.kind, InterfaceAndOperStatusFlags: tc.flags})
		if wired != tc.wired || eligible != tc.eligible {
			t.Fatalf("media %+v: wired=%v eligible=%v", tc, wired, eligible)
		}
	}
}
