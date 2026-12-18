package main

import (
	"cmp"
	"strings"
)

type releaseVersion struct {
	core []string
	pre  []string
}

// parseVersion reads release numbers such as v0.1.0-beta.8: numbers separated
// by dots, optionally followed by a hyphen and prerelease identifiers.
func parseVersion(tag string) (releaseVersion, bool) {
	t := strings.TrimPrefix(tag, "v")
	t, _, _ = strings.Cut(t, "+")
	core, pre, hasPre := strings.Cut(t, "-")
	var v releaseVersion
	for _, part := range strings.Split(core, ".") {
		if !numeric(part) {
			return releaseVersion{}, false
		}
		v.core = append(v.core, part)
	}
	if hasPre {
		v.pre = strings.Split(pre, ".")
		for _, id := range v.pre {
			if id == "" {
				return releaseVersion{}, false
			}
		}
	}
	return v, true
}

func numeric(id string) bool {
	return id != "" && strings.Trim(id, "0123456789") == ""
}

// Compare digit strings without truncating large version components.
func compareNumbers(x, y string) int {
	x, y = strings.TrimLeft(x, "0"), strings.TrimLeft(y, "0")
	if c := cmp.Compare(len(x), len(y)); c != 0 {
		return c
	}
	return strings.Compare(x, y)
}

// compareVersions orders release numbers like Semantic Versioning: missing
// numbers count as zero, and a prerelease comes before its release.
func compareVersions(a, b releaseVersion) int {
	for i := 0; i < max(len(a.core), len(b.core)); i++ {
		x, y := "", ""
		if i < len(a.core) {
			x = a.core[i]
		}
		if i < len(b.core) {
			y = b.core[i]
		}
		if c := compareNumbers(x, y); c != 0 {
			return c
		}
	}
	switch {
	case len(a.pre) == 0 && len(b.pre) == 0:
		return 0
	case len(a.pre) == 0:
		return 1
	case len(b.pre) == 0:
		return -1
	}
	for i := 0; i < min(len(a.pre), len(b.pre)); i++ {
		x, y := a.pre[i], b.pre[i]
		xNumber, yNumber := numeric(x), numeric(y)
		switch {
		case xNumber && yNumber:
			if c := compareNumbers(x, y); c != 0 {
				return c
			}
		case xNumber != yNumber:
			if xNumber {
				return -1
			}
			return 1
		case x != y:
			return strings.Compare(x, y)
		}
	}
	return cmp.Compare(len(a.pre), len(b.pre))
}

// newerTag reports whether tag is a release number above current. Any release
// number is newer than none.
func newerTag(tag, current string) bool {
	v, ok := parseVersion(tag)
	if !ok {
		return false
	}
	w, ok := parseVersion(current)
	return !ok || compareVersions(v, w) > 0
}

// Equal versions and two unnumbered tags need a secondary ordering.
// Publication time breaks ties.
func preferRelease(tag, current string, winsTie bool) bool {
	return newerTag(tag, current) || (winsTie && !newerTag(current, tag))
}
