package main

import (
	"encoding/binary"
	"net/netip"
	"testing"
)

func TestVehicleAdapterSelection(t *testing.T) {
	wired := vehicleAdapter{"1", "Cable", netip.MustParsePrefix("169.254.9.3/16"), true}
	wifi := vehicleAdapter{"2", "Wi-Fi", netip.MustParsePrefix("10.33.18.2/20"), false}
	lan := vehicleAdapter{"3", "LAN", netip.MustParsePrefix("192.168.5.4/24"), true}
	all := []vehicleAdapter{wifi, lan, wired}
	for _, tc := range []struct {
		key  string
		want vehicleAdapter
	}{{"", wired}, {"2", wifi}} {
		got, err := chooseAdapter(all, tc.key)
		if err != nil || got != tc.want {
			t.Fatalf("%s: %+v %v", tc.key, got, err)
		}
	}
	for _, tc := range []struct {
		list []vehicleAdapter
		key  string
	}{
		{all[:2], ""}, {all, "gone"}, {append(all, wired), ""}, {append(all, wifi), "2"},
	} {
		if _, err := chooseAdapter(tc.list, tc.key); err == nil {
			t.Errorf("ambiguous or missing selection: %+v", tc)
		}
	}
}

func TestWiredStandardHeadSSHFallback(t *testing.T) {
	p := netip.MustParsePrefix("169.254.1.7/16")
	for _, head := range []string{"169.254.199.119", "169.254.199.99"} {
		var tried []string
		got, err := sshEndpoint(p, "169.254.21.3", head, func(local, host string) bool {
			if local != "169.254.1.7" {
				t.Fatal(local)
			}
			tried = append(tried, host)
			return isStandardHeadPair(head, host)
		})
		if err != nil || !isStandardHeadPair(head, got.Head) || len(tried) != 2 || tried[0] != head {
			t.Fatalf("%+v %v tried %v", got, err, tried)
		}
	}
	if _, err := sshEndpoint(netip.MustParsePrefix("169.254.199.120/27"), "169.254.199.98", "169.254.199.99",
		func(_, host string) bool { return host == "169.254.199.119" }); err != nil {
		t.Fatal(err)
	}
}

func TestDirectedBroadcast(t *testing.T) {
	for cidr, want := range map[string]string{
		"169.254.1.5/16": "169.254.255.255", "10.33.18.2/20": "10.33.31.255",
		"172.31.9.5/23": "172.31.9.255", "192.168.1.130/26": "192.168.1.191",
		"10.0.1.8/7": "", "172.30.1.4/11": "", "192.168.1.130/15": "", "10.1.1.2/31": "",
		"192.168.1.191/26": "", "172.31.8.0/23": "", "169.254.0.1/16": "", "8.8.8.8/24": "",
	} {
		got := directedBroadcast(netip.MustParsePrefix(cidr))
		if want == "" && got.IsValid() || want != "" && got.String() != want {
			t.Errorf("%s: %s", cidr, got)
		}
	}
}

func TestPCGatewayStaysOnSelectedSubnet(t *testing.T) {
	p := netip.MustParsePrefix("169.254.76.9/23")
	for _, tc := range []struct{ dashboard, detected, want string }{
		{"169.254.76.8", "10.30.17.8", ""},
		{"10.30.17.8", "169.254.77.1", "169.254.77.1"},
		{"169.254.21.3", "", ""},
		{"169.254.76.8", "", "169.254.76.8"},
		{"169.254.76.8", "169.254.77.1", "169.254.77.1"},
	} {
		if got := pcGateway(p, tc.dashboard, tc.detected); got != tc.want {
			t.Errorf("%+v: checked %s", tc, got)
		}
	}
	if got := pcGateway(netip.MustParsePrefix("10.30.18.4/20"), "10.30.17.8", ""); got != "" {
		t.Errorf("unverified private target %s", got)
	}
}

func identityPacket(tag string) []byte {
	b := append([]byte{0, 0, 0, 0, 0, 17}, tag...)
	binary.BigEndian.PutUint32(b, uint32(len(tag)))
	return b
}

func TestIdentificationScopeAndAmbiguity(t *testing.T) {
	prefix := netip.MustParsePrefix("10.33.18.2/20")
	var ids identifications
	add := func(ip, tag string) { ids.add(prefix, netip.MustParseAddrPort(ip+":6811"), identityPacket(tag)) }
	for _, ip := range []string{"10.33.18.2", "10.33.16.0", "10.33.31.255", "10.33.32.1", "192.168.1.1"} {
		add(ip, "DIAGADR10")
	}
	for _, tag := range []string{"DIAGADR101", "xDIAGADR10", "DIAGADR10BMWDIAGADR63", "DIAGADR10xyz"} {
		add("10.33.16.3", tag)
	}
	ids.add(prefix, netip.MustParseAddrPort("10.33.16.3:6811"), identityPacket("DIAGADR10BMW")[:15])
	ids.add(prefix, netip.MustParseAddrPort("10.33.16.3:6801"), identityPacket("DIAGADR10"))
	add("10.33.17.1", "DIAGADR63")
	if ids.gateway != "" || ids.ambiguous {
		t.Fatal("invalid reply or head selected as gateway", ids)
	}
	add("10.33.31.1", "DIAGADR10BMWMAC001122334455")
	add("10.33.31.1", "DIAGADR10")
	if ids.gateway != "10.33.31.1" || ids.head != "10.33.17.1" || ids.ambiguous {
		t.Fatal(ids)
	}
	for _, tc := range []struct{ ip, tag string }{{"10.33.31.3", "DIAGADR10"}, {"10.33.31.1", "DIAGADR63"}, {"10.33.31.4", "DIAGADR62"}} {
		next := ids
		next.add(prefix, netip.MustParseAddrPort(tc.ip+":6811"), identityPacket(tc.tag))
		if !next.ambiguous {
			t.Errorf("conflicting replies accepted: %+v", next)
		}
	}
}
