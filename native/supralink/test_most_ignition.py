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
            assert mask & valid == mask, (fault, t, mask, valid)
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
                    assert stamp - groups[-1] >= max(1000, 5 * delay)
                    assert comparable == 63, (delay, stamp, comparable)
                groups.append(stamp)
        assert len(groups) >= 5, (delay, groups)


def main():
    with tempfile.TemporaryDirectory() as d:
        exe=Path(d)/"sim"
        subprocess.run(["cc","-O2","-std=c99","-Wall","-Wextra","-Werror",
                        "-ffunction-sections","-fdata-sections","-Wl,--gc-sections",
                        Path(__file__).with_name("test_most_cadence.c"),"-pthread","-o",exe],check=True)
        check_stats(exe)
        ignition_exits(exe)
        print("PASS: comparisons stop on exit to each of the other four pages")
        for delay in [10,20,25,26,40,60,100,120,150,300]:
            rows=run(exe,delay)
            assert rows[:2]==[(delay,CYL),(2*delay,SUMMARY)], ("startup", rows[:3])
            assert grouped_only(rows)
            assert any(m & (1 << 18) for t,m in rows)
            for mask in (CYL,SUMMARY):
                assert gaps(rows,mask)[0]==2*delay, (delay,mask,gaps(rows,mask))
            print(delay, "cylinders",gaps(rows,CYL),"summary",gaps(rows,SUMMARY))
        for fault in ["missing", "busy", "timeout", "summary-busy", "first-busy"]:
            rows=run(exe,60,fault=fault)
            assert grouped_only(rows), fault
            for mask in (CYL,SUMMARY):
                median,worst=gaps(rows,mask)
                assert median==120 and worst<=(2300 if fault=="timeout" else 1000), (fault,mask,worst)
            assert rows[0]==((120,SUMMARY) if fault=="first-busy" else (60,CYL))
            print(fault, "worst cylinder gap", gaps(rows,CYL)[1])
        for fault in ["refusal", "malformed", "repeated-timeout", "silent"]:
            rows=run(exe,60,fault=fault)
            assert sum(m==CYL for t,m in rows)==(15 if fault=="malformed" else 0)
            assert all(any(m==1<<bit for t,m in rows) for bit in range(25,34)), fault
        rows=run(exe,60,fault="disconnect")
        assert gaps(rows,CYL)[0]==120 and not any(m==SUMMARY for _,m in rows)
        assert all(any(m==1<<bit for t,m in rows) for bit in range(31,34))
        os.environ["TEST_NO_SUMMARY"]="1"
        rows=run(exe,60)
        assert gaps(rows,CYL)[0]==120
        assert not any(m==SUMMARY or (m & CYL and m!=CYL) for t,m in rows)
        assert all(any(m==1<<bit for t,m in rows) for bit in range(31,34))
        rows=run(exe,60,"single")
        assert not any(m in (CYL,SUMMARY) for t,m in rows)
        print("PASS: grouped startup, transient recovery, hard fallback and background pressure")

if __name__=="__main__":
    main()
