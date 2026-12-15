"""Report foreground MOST response gaps using the production collector with a virtual clock."""
import argparse
import statistics
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

PAGES = ["Overview", "Oil & Cooling", "Intake", "Ignition", "G-meter"]


# Expected request intervals are independent of simulated response time
# and grouped-read support. Background reads have their own schedule.
TARGETS = [
    {"4205": 20, "4807": 20, "4436": 20, "5889": 50, "580F": 1000, "4402": 1000,
     "4300": 1000, "4650": 1000, "5512": 2000},
    {"4807": 20, "4436": 20, "4402": 1000, "4300": 2000, "5890": 2000,
     "40E6": 2000, "5910": 2000, "5593": 2000},
    {"4205": 50, "4807": 50, "4A2D": 33, "5889": 50, "5658": 50, "56C1": 50,
     "4521": 50, "580F": 1000, "5512": 2000, "59D4": 2000, "4AD5": 2500},
    {"4A49": 20, "4A4A": 20, "4A4C": 20, "4A4D": 20, "4A4E": 20, "4A4F": 20,
     "5624": 100, "59FA": 100, "59FD": 100},
    {"4807": 20, "4436": 20},
]


def measure(executable, page, cost, mode):
    rows = subprocess.check_output([executable, str(page), str(cost), mode], text=True)
    targets = {}
    readings = {}
    for row in rows.splitlines():
        if row.startswith(("D ", "W ")):
            _, ch, did, period = row.split()
            targets[int(ch)] = (did, period)
            readings[int(ch)] = []
            continue
        time, updated, valid = map(int, row.split())
        for ch, stamps in readings.items():
            if updated & (1 << ch):
                assert valid & (1 << ch), (page, ch, time)
                stamps.append(time)
    actual = {did: int(ms) for did, ms in targets.values() if ms != "0"}
    assert actual == TARGETS[page], (mode, cost, page, actual)
    for ch, (did, requested) in targets.items():
        times = readings[ch]
        gaps = [(b - a) for a, b in zip(times, times[1:])]
        warm = [gap for t, gap in zip(times, gaps) if t >= 60000]
        assert warm, (page, did, "no steady-state samples")
        if page == 2 and did == "4521":
            assert statistics.median(warm) <= max(450, 16 * cost), ("fuel flow", mode, cost)
        # With capacity to spare, the collector must deliver the 50 ms
        # targets. Separate Overview reads can put the fast trio ahead of AFR.
        if cost == 5 and did in {"5889", "5658", "56C1", "4521"} and requested != "0":
            limit = 60 if page == 0 and mode == "single" else 50
            assert statistics.median(warm) <= limit, ("fast link", page, mode, did)
            assert max(warm) <= 60, ("fast link gap", page, mode, did, max(warm))
        if requested != "0" and cost == 10:
            if page in (0, 1, 4) and did in {"4205", "4807", "4436"}:
                assert statistics.median(warm) <= 35, ("fast gauges", page, mode, did)
            if page == 2 and did in {"4205", "4807", "5658", "56C1", "4521"}:
                assert statistics.median(warm) <= 85, ("Intake", mode, did)
            if did == "5889":
                assert statistics.median(warm) <= (110 if page == 0 else 85), ("lambda", page, mode)
        if requested == "0":
            assert max(warm) <= 40000, ("background", page, did, max(warm))
            continue
        # A 50 ms reply must not switch the page to 8 s cooling or
        # 3x Intake temperature polling. Check arrivals, not just targets.
        if cost == 50 and page == 1 and did in {"4300", "5890", "40E6", "5910", "5593"}:
            assert max(warm) <= 3000, ("cooling", mode, did, max(warm))
        if cost == 50 and page == 2 and did in {"580F", "5512", "59D4", "4AD5"}:
            limit = {"580F": 2200, "5512": 3400, "59D4": 3400, "4AD5": 3900}[did]
            assert max(warm) <= limit, ("Intake temperature", mode, did, max(warm))
        if cost in (200, 300) and did in {"5889", "4436"}:
            assert max(gaps) <= 2500, (page, did, max(gaps))
        if page == 0 and did in {"4205", "4436", "4807"} and mode == "group":
            assert max(warm) <= max(20 + cost, 2 * cost), ("Overview group", cost, did, max(warm))
        if page == 0 and did == "4205" and cost <= 150:
            assert max(warm) <= max(40 + cost, 3 * cost), ("boost", cost, max(warm))
        if page == 2 and did in {"4205", "4807", "5889", "4A2D", "5658", "56C1"}:
            assert max(warm) <= max(350, 8 * cost), ("Intake & Fuel", cost, did, max(warm))
        if page == 0 and did == "4807":
            assert max(gaps) <= max(40 + cost, 3 * cost), ("shift-light RPM", cost, max(gaps))
        print(f"{mode},{PAGES[page]},{did},{requested},{times[0]},"
              f"{statistics.median(warm):g},{max(warm)},{1000/statistics.mean(warm):.3f}")


def ignition_budget(executable):
    """A persistent outlier must not bypass the full-load link budget."""
    rows = subprocess.check_output([executable, "3", "60", "outlier"], text=True)
    cylinders = 63 << 25
    groups, singles = [], []
    for row in rows.splitlines():
        if row.startswith(("D ", "W ")):
            continue
        t, updated, valid = map(int, row.split())
        fresh = updated & cylinders
        if fresh == cylinders:
            assert valid & cylinders == cylinders
            groups.append(t)
        elif fresh:
            assert fresh == 1 << (25 + len(singles) % 6), ("cylinder order", t, fresh)
            singles.append(t)
    assert len(singles) >= 12 and len(groups) >= 3, ("missing ignition stream", len(singles), len(groups))
    assert groups[0] > singles[11], ("group before two individual sweeps", groups[0])
    # Count actual 60 ms exchanges across complete cycles, excluding startup.
    elapsed = groups[-1] - groups[0]
    occupied = 60 * (len(groups) - 1)
    assert 5 * occupied <= elapsed, ("full-load group share", f"{occupied / elapsed:.1%}", groups[:8])
    assert all(b - a == 300 for a, b in zip(groups, groups[1:])), groups[:8]
    print(f"PASS: 60 ms full-load outlier, groups every 300 ms, {occupied / elapsed:.1%} link time", file=sys.stderr)


def ignition_exits(executable):
    """Switch during a six-angle request. No further cylinder traffic is allowed."""
    from test_replay import FRAME, EXCHANGE, EXCHANGE_OFFSET, IGNITION, IGNITION_OFFSET
    for destination in (0, 1, 2, 4):
        frames = subprocess.check_output([executable, "3", "60", "outlier", str(destination), "1240"])
        confirmed = switched = False
        for offset in range(0, len(frames), FRAME.size):
            page, = struct.unpack_from("<I", frames, offset + 20)
            updated, *_ = EXCHANGE.unpack_from(frames, offset + EXCHANGE_OFFSET)
            sweep, comparable, *_ = IGNITION.unpack_from(frames, offset + IGNITION_OFFSET)
            if page == 3:
                assert not switched
                if sweep and comparable == 63:
                    confirmed = True
            else:
                assert page == destination and confirmed
                assert not sweep and not updated & (63 << 25)
                switched = True
        assert switched


def ignition_revisit(executable):
    """A two-second timeout still costs eight seconds of other work on return."""
    from test_replay import FRAME, EXCHANGE, EXCHANGE_OFFSET
    # A repeated page selection represents leaving and returning before acknowledgement.
    frames = subprocess.check_output([executable, "3", "60", "revisit", "3", "3300"])
    groups = []
    for offset in range(0, len(frames), FRAME.size):
        updated, _, visit = EXCHANGE.unpack_from(frames, offset + EXCHANGE_OFFSET)
        if updated == 63 << 25:
            groups.append((FRAME.unpack_from(frames, offset)[0], visit))
    assert len(groups) >= 2 and groups[1][1] > groups[0][1], groups[:2]
    # First group at 960 ms, second starts at 1200 and times out at 3200.
    assert 10300 <= groups[1][0] - groups[0][0] < 10360, groups[:2]


def changing_latency(executable):
    """The same Oil visit must keep its groups and cooling targets through a slowdown."""
    rows = subprocess.check_output([executable, "1", "10", "variable"], text=True)
    bits, coolant = {}, []
    paired = [0, 0, 0]
    for row in rows.splitlines():
        if row.startswith(("D ", "W ")):
            _, ch, did, _ = row.split()
            bits[did] = 1 << int(ch)
            continue
        t, updated, valid = map(int, row.split())
        pair = bits["4807"] | bits["4436"]
        if t > 1000 and updated & pair:
            assert updated & valid & pair == pair, ("lost valid group", t)
            paired[min(t // 30000, 2)] += 1
        if updated & valid & bits["4300"]:
            coolant.append(t)
    assert all(paired), paired
    assert len(coolant) >= 35 and max(b-a for a, b in zip(coolant, coolant[1:])) <= 3200, coolant


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--reply-ms", type=int, default=300)
    parser.add_argument("--single-only", action="store_true", help="disable grouped reads")
    args = parser.parse_args()
    mode = "single" if args.single_only else "group"
    if args.reply_ms <= 0:
        parser.error("reply time must be positive")
    with tempfile.TemporaryDirectory() as tmp:
        executable = Path(tmp) / "cadence"
        subprocess.run(["cc", "-O2", "-std=c99", "-Wall", "-Wextra", "-Werror",
                        "-ffunction-sections", "-fdata-sections", "-Wl,--gc-sections",
                        str(Path(__file__).with_suffix(".c")), "-pthread", "-o", str(executable)],
                       check=True)
        if mode == "group" and args.reply_ms == 10:
            changing_latency(executable)
            ignition_budget(executable)
            ignition_exits(executable)
            ignition_revisit(executable)
        print("Mode,Page,DID,Target ms,First reply ms,Median gap ms,Worst gap ms,Mean Hz")
        for page in range(len(PAGES)):
            measure(executable, page, args.reply_ms, mode)
        if args.reply_ms in (10, 20, 50, 100, 150, 200, 300):
            display = Path(tmp) / "display"
            subprocess.run(["c++", "-std=gnu++98", "-O2", "-Wall", "-Wextra", "-Werror",
                            str(Path(__file__).with_name("test_most_display.cpp")), "-o", str(display)],
                           check=True)
            for start, end in ((0, 2), (2, 0), (0, 1), (1, 0), (0, 4), (4, 0), (1, 4), (4, 1)):
                # Select during an exchange, including the Oil -> Overview regression.
                switches = [70750, 71150, 71750]
                if args.reply_ms in (200, 300):
                    # Exercise every exchange boundary during acquisition and
                    # the first busy rounds, including a pending watch read.
                    switches.extend(range(3003, 15000, args.reply_ms))
                for when in switches:
                    frames = subprocess.check_output([executable, str(start), str(args.reply_ms), mode,
                                                      str(end), str(when)])
                    subprocess.run([display, str(start), str(end), str(when)], input=frames, check=True)
