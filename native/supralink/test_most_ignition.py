"""Exercise MOST ignition startup and fault recovery with a virtual clock."""
from pathlib import Path
import subprocess
import os
import tempfile
import statistics
from test_most_cadence import ignition_exits
from test_replay import CONTROL_IGNITION_STATS, FRAME, EXCHANGE, EXCHANGE_OFFSET, IGNITION, IGNITION_OFFSET

CYL = 63 << 25
SUMMARY = 7 << 31

def run(exe, delay, mode="group", fault=None):
    env = dict(os.environ, TEST_IGNITION_FAULT=fault) if fault else os.environ
    rows = subprocess.check_output([exe, "3", str(delay), mode], text=True, timeout=10, env=env)
    updates = []
    for line in rows.splitlines():
        if line[0].isdigit():
            t, mask, valid = map(int, line.split())
            if mask & valid != mask:
                assert fault or os.environ.get("TEST_NO_SUMMARY")
                expected = (CYL, SUMMARY, CYL | SUMMARY) if fault and fault.startswith("disconnect") else (CYL, SUMMARY)
                assert mask in expected and not valid & mask
                continue
            updates.append((t, mask))
    return updates

def gaps(rows, mask):
    ts=[t for t,m in rows if m == mask]
    assert len(ts) >= 100, ("missing group", mask, len(ts))
    delta=[b-a for a,b in zip(ts,ts[1:])]
    return statistics.median(delta), max(delta)

def grouped_only(rows):
    return all(m in (CYL, SUMMARY) for _,m in rows if m & (CYL | SUMMARY))

def check_stats(exe):
    """Slow the hidden page, skip the summary, and still confirm a repeated deviation."""
    for delay in (60, 300, 500):
        frames = subprocess.check_output([exe, "3", str(delay), "outlier", str(CONTROL_IGNITION_STATS), "0"])
        groups = []
        for offset in range(0, len(frames), FRAME.size):
            updated, *_ = EXCHANGE.unpack_from(frames, offset + EXCHANGE_OFFSET)
            assert not updated & SUMMARY
            if updated == CYL:
                stamp, comparable, *_ = IGNITION.unpack_from(frames, offset + IGNITION_OFFSET)
                if groups:
                    # Budget includes a context exchange and all six angles.
                    assert stamp - groups[-1] >= max(1000, 10 * delay)
                    assert comparable == 63, (delay, stamp, comparable)
                groups.append(stamp)
        assert len(groups) >= 5, (delay, groups)


def stream(exe, delay, fault="", control=0x81, page=3):
    return subprocess.check_output([exe, str(page), str(delay), "group", str(control), "0"],
                                   env=dict(os.environ, TEST_IGNITION_FAULT=fault), timeout=10)


def packets(data):
    for offset in range(0, len(data), FRAME.size):
        t, valid, *_ = FRAME.unpack_from(data, offset)
        mask, _, generation = EXCHANGE.unpack_from(data, offset + EXCHANGE_OFFSET)
        stamp, *_ = IGNITION.unpack_from(data, offset + IGNITION_OFFSET)
        yield t - 100000, mask, valid, stamp, generation


def load_context(exe):
    # Final snapshot byte was previously padding. The test DME simulates
    # idle, 3000, lift, unavailable filling, 7000, 7000.5, 2999.5 and 4000 RPM.
    for fault, expected in (("", [1,2,1,1,2,1,1,2]), ("reject-context", [1,0,0,0,0]),
                            ("bad-context", [1,0,0,0,0])):
        data = stream(exe, 60, fault)
        events = [data[(i+1)*FRAME.size-1] for i,(_,m,_,_,_) in enumerate(packets(data))
                  if m == SUMMARY]
        assert events[:len(expected)] == expected, (fault, events[:len(expected)])
        assert all(m == CYL for _,m,_,_,_ in packets(data) if m & CYL)
    # Even a valid response cannot open tracking if the request took too long.
    slow = stream(exe, 650)
    assert all(slow[(i+1)*FRAME.size-1] == 1 for i,(_,m,_,_,_) in enumerate(packets(slow))
               if m == SUMMARY)


def load_recovery(exe):
    for fault in ("load-timeout", "load-busy", "disconnect-context", "load-repeat"):
        for control, event in ((0x81, 2), (CONTROL_IGNITION_STATS, 3)):
            if control == CONTROL_IGNITION_STATS and fault == "disconnect-context":
                continue
            data = stream(exe, 60, fault, control)
            good = [t for i,(t,_,_,_,_) in enumerate(packets(data))
                    if data[(i+1)*FRAME.size-1] & 3 == event]
            if fault == "load-repeat":
                assert not good
            else:
                assert good and 4000 <= good[0] <= 12500, (fault, control, good[:2])
    data = subprocess.check_output([exe,"3","60","group",str(CONTROL_IGNITION_STATS),"240"],
                                   env=dict(os.environ, TEST_IGNITION_FAULT="stats-lift"))
    # Both crossings happen between two delivered angle packets.
    resets = [t for i,(t,_,_,_,_) in enumerate(packets(data)) if data[(i+1)*FRAME.size-1] & 4]
    assert 360 in resets, resets


def recovery(exe):
    for delay in (60, 120, 200, 300, 360, 361, 400, 500):
        frames = packets(stream(exe, delay, "boot-busy"))
        first = next((t for t,m,v,_,_ in frames if m == CYL and v & m), None)
        assert first and first <= 15 * delay, ("stuck in singles", delay, first)

    # A failed third cylinder must postpone the retry until a clean pass.
    passes = []
    for _, mask, valid, _, _ in packets(stream(exe, 400, "bad-pass")):
        if mask == CYL and valid & mask:
            break
        if mask & CYL and mask != CYL:
            passes.append(mask & valid)
    else:
        raise AssertionError("no recovery after the second pass")
    ordered = [1 << i for i in range(25, 31)]
    assert passes == ordered[:2] + [0] + ordered[3:] + ordered, passes


def cooldown(exe):
    for trial in (1, 2, 3):
        frames = packets(stream(exe, 60, f"mixed{trial}"))
        first = next(t for t,m,v,_,_ in frames if m == CYL and v & m)
        assert 6060 <= first < 7500, ("timeout cooldown", trial, first)


def failures(exe):
    for fault in ("busy", "missing", "timeout", "summary-busy"):
        mask = SUMMARY if fault == "summary-busy" else CYL
        failed = [(t, stamp) for t,m,v,stamp,_ in packets(stream(exe, 60, fault))
                  if m == mask and not v & m]
        assert len(failed) == 1 and bool(failed[0][1]) == (mask == SUMMARY), (fault, failed)


def acknowledge(exe):
    first = next(packets(stream(exe, 60, "silent", 3, 0)))
    assert first == (0, 0, 0, 0, 1), ("page ack waiting on DME", first)


def hidden(exe):
    for delay in (60, 300, 500):
        rows = list(packets(stream(exe, delay, "refusal", CONTROL_IGNITION_STATS)))
        starts = [t - delay for t,m,_,_,_ in rows if m == 1 << 25]
        assert len(starts) >= 2
        assert all(b - a >= max(1000, 30 * delay) for a,b in zip(starts, starts[1:]))
        spent = sum(delay for _,m,_,_,_ in rows if m & CYL)
        # A final sweep may finish before the end of its idle interval.
        assert spent <= 30000 // 5 + 6 * delay, ("hidden budget", delay, spent)
        assert any(m & (1 << 18) for _,m,_,_,_ in rows)


def display(exe):
    program = exe.parent / "display"
    subprocess.run(["c++", "-O2", "-std=gnu++98", "-Wall", "-Wextra", "-Werror",
                    Path(__file__).with_name("test_most_display.cpp"), "-o", program], check=True)
    for delay in (60, 120, 200, 300, 360, 361, 400, 500):
        subprocess.run([program, "3", "3", "30000"], input=stream(exe, delay), check=True)


def main():
    with tempfile.TemporaryDirectory() as d:
        exe=Path(d)/"sim"
        subprocess.run(["cc","-O2","-std=c99","-Wall","-Wextra","-Werror",
                        "-ffunction-sections","-fdata-sections","-Wl,--gc-sections",
                        Path(__file__).with_name("test_most_cadence.c"),"-pthread","-o",exe],check=True)
        for check in (load_context, load_recovery, recovery, cooldown, failures, acknowledge, hidden, display):
            check(exe)
            print("PASS: MOST ignition", check.__name__)
        rows = run(exe, 60, fault="late-outlier")
        # A new deviation on the last cylinder turn gets one immediate
        # confirmation. A different pending cylinder cannot starve the summary.
        assert [m for _,m in rows[:7]] == [CYL,SUMMARY,CYL,CYL,CYL,CYL,SUMMARY], rows[:7]
        for fault, earliest, latest in [("boot-busy", 660, 660), ("boot-missing", 660, 660),
                                        ("boot-long", 3660, 5000), ("boot-timeout", 10060, 10800)]:
            rows = run(exe, 60, fault=fault)
            first = next((i for i, (_, m) in enumerate(rows) if m == CYL), None)
            assert first is not None, (fault, "no same-page recovery", rows[:12])
            assert earliest <= rows[first][0] <= latest, (fault, rows[first])
            assert [m for _,m in rows[:first] if m & CYL][:6] == [1 << i for i in range(25,31)]
            assert [m for _,m in rows[first:] if m & (CYL|SUMMARY)][:6] == [CYL,SUMMARY,CYL,CYL,CYL,SUMMARY]
            assert grouped_only(rows[first:]) and gaps(rows[first:],CYL)[0] == 60
            print(fault, "first complete group in ms", rows[first][0])
        check_stats(exe)
        ignition_exits(exe)
        print("PASS: comparisons stop on exit to each of the other four pages")
        for delay in [10,20,25,26,40,60,100,120,150,300]:
            rows=run(exe,delay)
            assert rows[:2]==[(delay,CYL),(2*delay,SUMMARY)], ("startup", rows[:3])
            assert grouped_only(rows)
            assert any(m & (1 << 18) for t,m in rows)
            for mask in (CYL,SUMMARY):
                assert gaps(rows,mask)[0]==(delay if mask==CYL else 4*delay), (delay,mask,gaps(rows,mask))
            print(delay, "cylinders",gaps(rows,CYL),"summary",gaps(rows,SUMMARY))
        for fault in ["missing", "busy", "timeout", "summary-busy", "first-busy"]:
            rows=run(exe,60,fault=fault)
            assert grouped_only(rows), fault
            for mask in (CYL,SUMMARY):
                median,worst=gaps(rows,mask)
                assert median==(60 if mask==CYL else 240) and worst<=(2300 if fault=="timeout" else 1000), (fault,mask,worst)
            assert rows[0]==((120,SUMMARY) if fault=="first-busy" else (60,CYL))
            print(fault, "worst cylinder gap", gaps(rows,CYL)[1])
        for fault in ["refusal", "malformed", "repeated-timeout", "silent"]:
            rows=run(exe,60,fault=fault)
            assert sum(m==CYL for t,m in rows)==(15 if fault=="malformed" else 0)
            assert all(any(m==1<<bit for t,m in rows) for bit in range(25,34)), fault
        rows=run(exe,60,fault="disconnect-context")
        assert gaps(rows,CYL)[0]==60 and gaps(rows,SUMMARY)[0]==240
        rows=run(exe,60,fault="disconnect")
        assert gaps(rows,CYL)[0]==60 and not any(m==SUMMARY for _,m in rows)
        assert all(any(m==1<<bit for t,m in rows) for bit in range(31,34))
        os.environ["TEST_NO_SUMMARY"]="1"
        rows=run(exe,60)
        assert gaps(rows,CYL)[0]==60
        assert not any(m==SUMMARY or (m & CYL and m!=CYL) for t,m in rows)
        assert all(any(m==1<<bit for t,m in rows) for bit in range(31,34))
        rows=run(exe,60,"single")
        assert not any(m in (CYL,SUMMARY) for t,m in rows)
        print("PASS: grouped startup, transient recovery, hard fallback and background pressure")

if __name__=="__main__":
    main()
