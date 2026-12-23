package main

import (
	"strings"
	"testing"
)

func TestGatewayWarning(t *testing.T) {
	for _, tc := range []struct{ entered, discovered, want string }{
		{"", "", "169.254.21.3"},
		{"", "169.254.21.3", "169.254.21.3"},
		{"", "169.254.90.1", "169.254.90.1"},
		{"169.254.11.2", "169.254.90.1", "169.254.11.2"},
		{"169.254.21.3", "", "169.254.21.3"},
	} {
		ip, warning := installGateway(tc.entered, tc.discovered)
		fallback := tc.entered == "" && tc.discovered == ""
		if strings.Contains(warning, "will search") {
			t.Fatal("Older dashboard builds may not support discovery")
		}
		if ip != tc.want || (warning != "") != fallback || fallback && !strings.Contains(warning, ip) {
			t.Fatalf("%+v got %q %q", tc, ip, warning)
		}
	}
}
