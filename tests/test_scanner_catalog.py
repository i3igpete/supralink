"""Check the published vehicle survey without requiring the private scan journals."""
from collections import Counter, defaultdict
import csv
import hashlib
from html import escape
from pathlib import Path
import re
from statistics import median
import unittest

ROOT = Path(__file__).resolve().parents[1]
DOCS = ROOT / "docs/diagnostics"


# Keep an explicit redaction list so changing all three reports cannot expose a field.
PRIVATE = set("""
    0121 0130 0131 224403 224404 224411 224412 2248D0 224A00 225489 22550E
    22558E 22558F 225784 2257A4 2257E3 22583D 2258A7 2259A2 2259A3 2259B3 2259B6
""".split())


# Expected conversion text, scale and offset, independent of either published file.
FOLLOW_UP = {
    "224A36": ("U8 (0 = ----, 1 = TRUE)", 1, 0),
    "224AAB": ("U16 * 100 / 65536", 100 / 65536, 0),
    "225530": ("S16 / 1000", 0.001, 0),
    "22554C": ("S8 * 0.375", 0.375, 0),
    "225593": ("S16 / 100", 0.01, 0),
    "225594": ("S16 / 100", 0.01, 0),
    "22565B": ("U16 / 8 - 254", 0.125, -254),
    "22565D": ("U16 / 8 - 254", 0.125, -254),
    "225717": ("S16 / 10", 0.1, 0),
    "225745": ("S16 / 10", 0.1, 0),
    "225746": ("S16 / 10", 0.1, 0),
    "225776": ("U8 / 256", 1 / 256, 0),
    "2257AD": ("U16 / 10", 0.1, 0),
    "2257DB": ("U16 * 10 / 256", 10 / 256, 0),
    "225804": ("U8 * 100 / 256", 100 / 256, 0),
    "225806": ("U16 / 32768", 1 / 32768, 0),
    "22580B": ("U16 * 10 / 256", 10 / 256, 0),
    "22594F": ("U8 * 20", 20, 0),
}
SCANS = ["Earlier MOST", "Paired MOST", "Paired HSFZ"]


def display(field, scan):
    result = field[scan + " result"]
    if result != "Decoded":
        return result
    unit = field["Unit"]
    unit = {"1/min": "RPM", "1/minutes": "RPM", "-": ""}.get(unit, unit)
    number = f"{float(field[scan + ' value']):.6f}".rstrip("0").rstrip(".")
    return escape(f"{number} {unit}".strip())


class ScannerCatalog(unittest.TestCase):
    def test_reports(self):
        with (DOCS / "idle-comparison.csv").open(encoding="utf-8-sig") as f:
            fields = list(csv.DictReader(f))
        self.assertEqual(list(fields[0]), ["Request", "Measurement", "Unit"] + [
            f"{scan} {col}" for scan in SCANS for col in ("response", "result", "value", "ms", "hex")
        ])
        self.assertEqual(len(fields), 600)
        keys = [r["Request"] for r in fields]
        self.assertEqual(keys, sorted(keys))
        # Count each paired reply once, including PIDs that have multiple fields.
        unique = {r["Request"]: r for r in fields}
        positives = [sum(r[scan + " response"] == "positive" for r in unique.values())
                     for scan in SCANS[1:]]
        self.assertEqual(positives, [447, 398])
        report = (DOCS / "idle-comparison.html").read_text(encoding="utf8")
        self.assertEqual(re.findall(r"<div><b>([0-9 /]+)</b>", report), [
            str(len(unique)), str(len(fields)), *(f"{n} / {len(unique)}" for n in positives)
        ])
        # The three-pass totals and comparisons below apply to December 12 only.
        fields = [r for r in fields if r["Request"] not in FOLLOW_UP]
        self.assertEqual(len(fields), 582)
        requests = defaultdict(list)
        for field in fields:
            requests[field["Request"]].append(field)
        self.assertEqual(len(requests), 578)
        self.assertEqual(sum(q.startswith("22") for q in requests), 543)

        intro, article = (DOCS / "README.md").read_text(encoding="utf8").split("## Standard OBD\n", 1)
        self.assertEqual(sorted(set(requests) | FOLLOW_UP.keys()), re.findall(r"^\| .([0-9A-F]{4,6}). \|", article, re.M))
        markdown = {line.split("|")[1].strip(" `"): line for line in article.splitlines()
                    if line.startswith("| `")}
        rows = re.findall(r"<small>([0-9A-F]{4,6})</small>(.*?)</tr>", report)
        self.assertEqual(list(dict.fromkeys(keys)), [q for q, _ in rows])
        rows = [(q, row) for q, row in rows if q not in FOLLOW_UP]
        self.assertCountEqual(list(requests), [q for q, _ in rows])
        scans = SCANS
        counts = [Counter() for _ in scans]
        for q, row in rows:
            fields = requests[q]
            names = "<br>".join(escape(f["Measurement"]) for f in fields)
            self.assertTrue(row.startswith(f"</td><td>{names}</td>"), q)
            cells = re.findall(r'<td class="[^"]+">(.*?)<small>([0-9]+) ms</small>', row)
            self.assertEqual(len(cells), 3, q)
            visible = []
            replies = re.findall(r"<code>(.*?)</code>", row)
            self.assertEqual(len(replies), 3)
            for i, scan in enumerate(scans):
                response = fields[0][scan + " response"]
                shown = fields if response == "positive" else fields[:1]
                expected = "<br>".join(display(f, scan) for f in shown)
                visible.append(expected)
                self.assertEqual(cells[i], (expected, fields[0][scan + " ms"]), (q, scan))
                counts[i][response] += 1
                for field in fields:
                    self.assertEqual(response, field[scan + " response"])
                    raw = field[scan + " hex"]
                    result = field[scan + " result"]
                    self.assertEqual(bool(field[scan + " value"]), result == "Decoded", (q, scan))
                    self.assertEqual(result == "Withheld", q in PRIVATE and response == "positive", (q, scan))
                    if q in {"224ACC", "224ACD", "2255A5"} and raw.endswith("7FFF"):
                        self.assertEqual(result, "Check sentinel")
                    if result == "Withheld":
                        self.assertEqual(response, "positive")
                        self.assertFalse(raw or field[scan + " value"])
                        self.assertEqual(replies[i], "Withheld")
                    else:
                        self.assertEqual(replies[i], raw or "No reply", q)
                        if response == "positive":
                            self.assertTrue(raw.startswith(("62" if len(q) == 6 else "41") + q[2:]))
                        else:
                            self.assertEqual(raw, "" if response == "Timeout" else response)
            self.assertEqual(markdown[q], f"| `{q}` | {names} | " + " | ".join(visible) + " |")
            self.assertEqual(fields[0]["Earlier MOST response"], fields[0]["Paired MOST response"])
            if fields[0]["Paired HSFZ response"] != "Timeout":
                self.assertEqual(fields[0]["Paired HSFZ response"], fields[0]["Paired MOST response"])
        for scan, label in zip(scans, ["Earlier MOST", "Warm idle MOST", "Warm idle HSFZ"]):
            # Every withheld positive in this survey was a decoded field.
            decoded = sum(f[scan + " result"] in {"Decoded", "Withheld"}
                          for group in requests.values() for f in group)
            outcomes = Counter(group[0][scan + " response"] for group in requests.values())
            negative = outcomes["7F2231"] + outcomes["7F0112"]
            self.assertIn(f'| {label} | {outcomes["positive"]} | {negative} | '
                          f'{outcomes["Timeout"]} | {decoded} |', intro)
        self.assertEqual(counts[0], Counter({"positive": 429, "7F2231": 148, "7F0112": 1}))
        self.assertEqual(counts[2], Counter({"positive": 380, "7F2231": 123, "7F0112": 1, "Timeout": 74}))

    def test_follow_up(self):
        with (DOCS / "idle-comparison.csv").open(encoding="utf-8-sig") as f:
            fields = list(csv.DictReader(f))
        guide = (DOCS / "README.md").read_text(encoding="utf8")
        report = (DOCS / "idle-comparison.html").read_text(encoding="utf8")
        follow_up = re.findall(r'<tr data-tags="([^"]*\bfollowup\b[^"]*)">(.*?)</tr>', report)
        self.assertEqual(len(follow_up), len(FOLLOW_UP))
        self.assertIn('<option value="followup">', report)
        rows = [r for r in fields if r["Request"] in FOLLOW_UP]
        self.assertCountEqual([r["Request"] for r in rows], FOLLOW_UP.keys())
        for row, (tags, html) in zip(rows, follow_up):
            q = row["Request"]
            self.assertEqual(set(tags.split()), {"all", "b58", "ok", "followup"})
            self.assertIn(f'<b>0x{q[2:]}</b><small>{q}</small>', html)
            name = escape(row["Measurement"].removesuffix(" (2026-12-28)"))
            self.assertIn(f'<td>{name}<small>2026-12-28</small></td>', html)
            self.assertIn('>Not queried</td>', html)
            self.assertEqual(html.count("<code>"), 2)
            self.assertEqual(html.count(" ms</small>"), 2)
            formula, scale, offset = FOLLOW_UP[q]
            kind = formula.split()[0]
            self.assertTrue(row["Measurement"].endswith(" (2026-12-28)"))
            self.assertEqual(row["Earlier MOST result"], "Not queried")
            for col in ("response", "value", "ms", "hex"):
                self.assertEqual(row["Earlier MOST " + col], "")
            cells = re.findall(r'<td class="valid">.*?</td>', html)
            self.assertEqual(len(cells), 2)
            for scan, actual in zip(SCANS[1:], cells):
                self.assertEqual(row[scan + " response"], "positive")
                self.assertEqual(row[scan + " result"], "Decoded")
                cell = (f'<td class="valid">{display(row, scan)}<small>{row[scan + " ms"]} ms</small>'
                        f'<code>{row[scan + " hex"]}</code></td>')
                self.assertEqual(actual, cell)
                raw = bytes.fromhex(row[scan + " hex"])
                self.assertEqual(raw[:3], bytes.fromhex("62" + q[2:]))
                self.assertEqual(len(raw[3:]) * 8, int(kind[1:]))
                n = int.from_bytes(raw[3:], "big", signed=kind.startswith("S"))
                self.assertAlmostEqual(float(row[scan + " value"]), n * scale + offset)
            section = guide.split(f"### DIDs {q[2:4]}xx\n", 1)[1].split("\n##", 1)[0]
            values = " | ".join(display(row, scan) for scan in SCANS)
            self.assertIn(f'| `{q}` | {row["Measurement"]} | {values} |', section)
            self.assertIn(f'| `{q}` | `{formula}` |', guide)
        self.assertEqual(sum(r["Paired MOST hex"] != r["Paired HSFZ hex"] for r in rows), 8)
        for route, expected_ms in [("MOST", 57.5), ("HSFZ", 18.5)]:
            self.assertEqual(median(int(r[f"Paired {route} ms"]) for r in rows), expected_ms)
        for q, route, raw, ms in [
            ("224807", "MOST", "6248070788", 61), ("224807", "HSFZ", "62480707A0", 20),
            ("224205", "MOST", "62420531D8", 59), ("224300", "MOST", "6243000B8F", 56),
        ]:
            self.assertIn(f"| `{q}` | {route} | `{raw}` | {ms} ms |", guide)

    def test_helper_pin(self):
        helper = ROOT / "native/scanner/most-v0.1.2.qnx"
        digest = hashlib.sha256(helper.read_bytes()).hexdigest()
        self.assertIn(digest, (ROOT / "tools/build-scanner.ps1").read_text().lower())
        self.assertIn(digest, (DOCS.parent / "SCANNER.md").read_text(encoding="utf8").lower())


if __name__ == "__main__":
    unittest.main()
