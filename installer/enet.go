package main

import (
	"bytes"
	"context"
	"encoding/binary"
	"errors"
	"fmt"
	"io"
	"net"
	"net/netip"
	"strings"
	"syscall"
	"time"
)

type endpoint struct {
	Gateway string
	Head    string
	Local   string
}

func usableIP(text string) (netip.Addr, error) {
	ip, err := netip.ParseAddr(text)
	if err != nil || !ip.Is4() || !(ip.IsLinkLocalUnicast() || ip.IsPrivate()) {
		return netip.Addr{}, errors.New("use a private IPv4 address on the car adapter")
	}
	b := ip.As4()
	if ip.IsLinkLocalUnicast() && (b[2] == 0 || b[2] == 255) {
		return netip.Addr{}, errors.New("use a usable ENET link-local address")
	}
	return ip, nil
}

type vehicleAdapter struct {
	ID, Name string
	Prefix   netip.Prefix
	Wired    bool
}

func directedBroadcast(p netip.Prefix) netip.Addr {
	ip := p.Addr()
	if !ip.Is4() || p.Bits() > 30 {
		return netip.Addr{}
	}
	b := ip.As4()
	switch {
	case ip.IsLinkLocalUnicast() && p.Bits() >= 16 && b[2] != 0 && b[2] != 255:
	case b[0] == 10 && p.Bits() >= 8:
	case b[0] == 172 && b[1] >= 16 && b[1] <= 31 && p.Bits() >= 12:
	case b[0] == 192 && b[1] == 168 && p.Bits() >= 16:
	default:
		return netip.Addr{}
	}
	binary.BigEndian.PutUint32(b[:], binary.BigEndian.Uint32(b[:])|(^uint32(0)>>p.Bits()))
	dst := netip.AddrFrom4(b)
	if ip == dst || ip == p.Masked().Addr() {
		return netip.Addr{}
	}
	return dst
}

func peerOn(p netip.Prefix, ip netip.Addr) bool {
	if _, err := usableIP(ip.String()); err != nil {
		return false
	}
	return p.Contains(ip) && ip != p.Addr() && ip != p.Masked().Addr() && ip != directedBroadcast(p)
}

func vehicleAdapters() ([]vehicleAdapter, error) {
	interfaces, err := net.Interfaces()
	if err != nil {
		return nil, err
	}
	var list []vehicleAdapter
	for _, nic := range interfaces {
		const required = net.FlagUp | net.FlagRunning | net.FlagBroadcast
		if nic.Flags&required != required || nic.Flags&(net.FlagLoopback|net.FlagPointToPoint) != 0 {
			continue
		}
		wired, eligible := vehicleMedia(nic)
		if !eligible {
			continue
		}
		addrs, err := nic.Addrs()
		if err != nil {
			return nil, err
		}
		for _, addr := range addrs {
			p, err := netip.ParsePrefix(addr.String())
			if err != nil || !directedBroadcast(p).IsValid() || (!privateDiscovery && p.Addr().IsPrivate()) {
				continue
			}
			list = append(list, vehicleAdapter{fmt.Sprintf("%d/%s", nic.Index, p), nic.Name, p, wired})
		}
	}
	return list, nil
}

func chooseAdapter(list []vehicleAdapter, id string) (vehicleAdapter, error) {
	var selected vehicleAdapter
	for _, a := range list {
		automatic := id == "" && a.Wired && a.Prefix.Addr().IsLinkLocalUnicast()
		if !automatic && a.ID != id {
			continue
		}
		if selected.ID != "" {
			return vehicleAdapter{}, errors.New("Multiple ENET connections. Select the vehicle adapter in Connection settings.")
		}
		selected = a
	}
	if selected.ID == "" {
		return vehicleAdapter{}, errors.New("No matching ENET connection. Select the vehicle adapter in Connection settings or enter the head unit IP.")
	}
	for _, a := range list {
		if a.ID != selected.ID && a.Prefix.Overlaps(selected.Prefix) {
			return vehicleAdapter{}, errors.New("Overlapping adapter subnets. Disconnect the other network before discovery.")
		}
	}
	return selected, nil
}

type identifications struct {
	gateway, head string
	ambiguous     bool
}

func (ids *identifications) add(p netip.Prefix, remote netip.AddrPort, b []byte) {
	if remote.Port() != 6811 || !peerOn(p, remote.Addr()) || len(b) < 15 || len(b) > 1024 ||
		binary.BigEndian.Uint32(b) != uint32(len(b)-6) || binary.BigEndian.Uint16(b[4:]) != 17 ||
		string(b[6:13]) != "DIAGADR" || (len(b) > 15 && !bytes.HasPrefix(b[15:], []byte("BMW"))) ||
		bytes.Contains(b[15:], []byte("DIAGADR")) {
		return
	}
	var field *string
	switch string(b[13:15]) {
	case "10":
		field = &ids.gateway
	case "62", "63":
		field = &ids.head
	default:
		return
	}
	ip := remote.Addr().String()
	if *field != "" && *field != ip {
		ids.ambiguous = true
	}
	*field = ip
	if ids.gateway == ids.head {
		ids.ambiguous = true
	}
}

func broadcast(p netip.Prefix) (identifications, error) {
	var ids identifications
	lc := net.ListenConfig{Control: func(_, _ string, c syscall.RawConn) error {
		var err error
		if e := c.Control(func(fd uintptr) { err = enableBroadcast(fd) }); e != nil {
			return e
		}
		return err
	}}
	conn, err := lc.ListenPacket(context.Background(), "udp4", p.Addr().String()+":0")
	if err != nil {
		return ids, err
	}
	defer conn.Close()
	if err = conn.SetDeadline(time.Now().Add(1800 * time.Millisecond)); err != nil {
		return ids, err
	}
	dest := net.UDPAddrFromAddrPort(netip.AddrPortFrom(directedBroadcast(p), 6811))
	if _, err = conn.WriteTo([]byte{0, 0, 0, 0, 0, 17}, dest); err != nil {
		return ids, err
	}
	buf := make([]byte, 1025)
	for i := 0; i < 64; i++ {
		n, remote, err := conn.ReadFrom(buf)
		if err != nil {
			if e, ok := err.(net.Error); ok && e.Timeout() {
				return ids, nil
			}
			return identifications{}, err
		}
		sender := remote.(*net.UDPAddr).AddrPort()
		ids.add(p, netip.AddrPortFrom(sender.Addr().Unmap(), sender.Port()), buf[:n])
	}
	return identifications{}, errors.New("Too many ENET replies. Check the vehicle connection.")
}

func enetDial(local, host, port string, limit time.Duration) (net.Conn, error) {
	if _, err := usableIP(host); err != nil {
		return nil, err
	}
	d := net.Dialer{Timeout: limit}
	if local != "" {
		if _, err := usableIP(local); err != nil {
			return nil, err
		}
		d.LocalAddr = &net.TCPAddr{IP: net.ParseIP(local)}
	}
	c, err := d.Dial("tcp4", net.JoinHostPort(host, port))
	if err != nil {
		return nil, err
	}
	// Restrict the local end of legacy SSH and diagnostics to private adapters.
	if _, err := usableIP(c.LocalAddr().(*net.TCPAddr).IP.String()); err != nil {
		c.Close()
		return nil, err
	}
	return c, nil
}

func readDID(local, gateway string, did uint16) ([]byte, error) {
	conn, err := enetDial(local, gateway, "6801", 2*time.Second)
	if err != nil {
		return nil, err
	}
	defer conn.Close()
	_ = conn.SetDeadline(time.Now().Add(2500 * time.Millisecond))
	hi, lo := byte(did>>8), byte(did)
	if _, err = conn.Write([]byte{0, 0, 0, 5, 0, 1, 0xf4, 0x63, 0x22, hi, lo}); err != nil {
		return nil, err
	}
	var header [6]byte
	for i := 0; i < 32; i++ {
		if _, err = io.ReadFull(conn, header[:]); err != nil {
			return nil, err
		}
		n := binary.BigEndian.Uint32(header[:4])
		if n > 4096 {
			return nil, errors.New("oversized ENET identification response")
		}
		body := make([]byte, n)
		if _, err = io.ReadFull(conn, body); err != nil {
			return nil, err
		}
		switch binary.BigEndian.Uint16(header[4:]) {
		case 0x12:
			if _, err = conn.Write([]byte{0, 0, 0, 2, 0, 0x13, 0, 0xf4}); err != nil {
				return nil, err
			}
		case 1:
			if bytes.HasPrefix(body, []byte{0x63, 0xf4, 0x62, hi, lo}) {
				return body[5:], nil
			}
			if len(body) == 5 && bytes.HasPrefix(body, []byte{0x63, 0xf4, 0x7f, 0x22}) && body[4] != 0x78 {
				return nil, fmt.Errorf("DME gateway did not return head unit identification (NRC %02X)", body[4])
			}
		}
	}
	return nil, errors.New("no matching head unit identification response")
}

func headIP(local, gateway string) string {
	value, err := readDID(local, gateway, 0x172a)
	if err != nil {
		return ""
	}
	result := strings.Trim(string(value), "\x00 \r\n")
	if len(value) == 4 {
		result = net.IP(value).String()
	}
	if ip, e := usableIP(result); e == nil && ip.String() != gateway && ip.String() != local {
		return ip.String()
	}
	return ""
}

func checkGateway(local, gateway string) (string, error) {
	if head := headIP(local, gateway); head != "" {
		return head, nil
	}
	// Some units do not answer the head-unit-IP DID. Still require the
	// diagnostic TCP endpoint that the installed workers will use.
	conn, err := enetDial(local, gateway, "6801", 2*time.Second)
	if err != nil {
		return "", err
	}
	_ = conn.Close()
	return "", nil
}

func isStandardHeadPair(a, b string) bool {
	return (a == standardHead && b == alternateHead) || (a == alternateHead && b == standardHead)
}

const (
	standardHead  = "169.254.199.119"
	alternateHead = "169.254.199.99"
)

func findHead(adapter vehicleAdapter, entered string) (endpoint, error) {
	p := adapter.Prefix
	local := p.Addr().String()
	ids, err := broadcast(p)
	if err != nil {
		return endpoint{}, err
	}
	if ids.ambiguous {
		return endpoint{}, errors.New("Conflicting ENET replies. Enter the head unit and gateway IPs in Connection settings.")
	}
	gateway := ids.gateway
	// A manually supplied gateway belongs to the dashboard. Use it for
	// wired identification only when it is on this link-local connection.
	if p.Addr().IsLinkLocalUnicast() && entered != "" {
		if ip, e := usableIP(entered); e == nil && peerOn(p, ip) {
			gateway = entered
		}
	}
	head := ids.head
	if head != "" && head == gateway {
		return endpoint{}, errors.New("The selected gateway identified itself as the head unit. Check Connection settings.")
	}
	if gateway != "" {
		reported := headIP(local, gateway)
		if ip, e := usableIP(reported); e == nil && peerOn(p, ip) {
			if head != "" && head != reported && !isStandardHeadPair(head, reported) {
				return endpoint{}, errors.New("The ENET gateway and head unit replies disagree. Check Connection settings.")
			}
			head = reported
		}
	}
	return sshEndpoint(p, gateway, head, sshReachable)
}

func sshReachable(local, host string) bool {
	c, err := enetDial(local, host, "22", time.Second)
	if err != nil {
		return false
	}
	c.Close()
	return true
}

func sshEndpoint(p netip.Prefix, gateway, head string, reachable func(string, string) bool) (endpoint, error) {
	local := p.Addr().String()
	if head != "" && head != standardHead && head != alternateHead {
		if ip, err := usableIP(head); err == nil && peerOn(p, ip) && head != gateway {
			return endpoint{gateway, head, local}, nil
		}
		return endpoint{}, errors.New("Invalid head unit address on the selected adapter.")
	}
	if p.Addr().IsLinkLocalUnicast() {
		// A split unit can advertise one address while SSH listens on its partner.
		first, second := standardHead, alternateHead
		if head == alternateHead {
			first, second = second, first
		}
		for _, host := range []string{first, second} {
			if !peerOn(p, netip.MustParseAddr(host)) || host == gateway {
				continue
			}
			if reachable(local, host) {
				return endpoint{gateway, host, local}, nil
			}
		}
	}
	return endpoint{}, errors.New("No head unit identified on the vehicle adapter. Enter the head unit IP in Connection settings.")
}
