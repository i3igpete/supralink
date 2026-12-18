"""Exercise HSFZ Ignition scheduling with the real worker and paced loopback replies."""
from contextlib import contextmanager
from pathlib import Path
import socketserver
import subprocess
import sys
import threading

from test_latency import IGN_LOAD_PAIRED, CYLINDER_BITS, CYLINDERS, LOADED_GROUP, TIMING_GROUP, GroupCostECU
from test_replay import CYLINDER_GROUP, EXCHANGE, EXCHANGE_OFFSET, FRAME, IGNITION, IGNITION_OFFSET, packets

SUMMARY = 7 << 31


class IgnitionECU(GroupCostECU):
    def reply_delay(self, pid, did_count):
        if pid == CYLINDER_GROUP and getattr(self.server, "slow_short", False):
            self.server.requests.append(pid)
            return .095
        if pid == getattr(self.server, "timeout_once", None):
            self.server.timeout_once = None
            return .800  # Beyond the 650 ms HSFZ deadline.
        return super().reply_delay(pid, did_count)


class Server(socketserver.ThreadingTCPServer):
    allow_reuse_address = True
    daemon_threads = True


@contextmanager
def trial(worker, page=3, **options):
    with Server(("127.0.0.1", 46801), IgnitionECU) as server:
        server.delay, server.group_delay, server.single_only = .010, None, False
        server.slow_once, server.requests, server.trace = set(), [], []
        vars(server).update(options)
        threading.Thread(target=server.serve_forever, daemon=True).start()
        try:
            with subprocess.Popen([worker, "--transport", "hsfz"], stdin=subprocess.PIPE,
                                  stdout=subprocess.PIPE, bufsize=0) as child:
                try:
                    child.stdin.write(bytes([page]))
                    yield child, server
                finally:
                    child.terminate()
        finally:
            server.shutdown()


def frames(child, seconds=4):
    for packet in packets(child.stdout, timeout=seconds):
        stamp, valid, *_ = FRAME.unpack(packet)
        updated, link, _ = EXCHANGE.unpack_from(packet, EXCHANGE_OFFSET)
        sweep, comparable, *_ = IGNITION.unpack_from(packet, IGNITION_OFFSET)
        yield stamp, updated, valid, link, sweep, comparable, packet[-1]


def startup(worker):
    with trial(worker) as (child, server):
        groups = []
        summaries = []
        for stamp, mask, valid, _, sweep, comparable, load in frames(child):
            if mask & CYLINDER_BITS:
                assert mask == CYLINDER_BITS and valid & mask == mask and sweep and comparable == 63
                assert load == IGN_LOAD_PAIRED
                groups.append(stamp)
            if mask & SUMMARY:
                assert mask == SUMMARY and valid & mask == mask
                summaries.append(stamp)
            if len(summaries) == 8:
                break
        assert len(groups) >= 15 and server.requests.count(LOADED_GROUP) >= len(groups)
        assert not set(CYLINDERS).intersection(server.requests)
        print("HSFZ grouped startup, median visible gap (ms)", sorted(b-a for a,b in zip(groups,groups[1:]))[len(groups)//2])
        child.stdin.write(bytes([0x82]))
        hidden = []
        for stamp, mask, *_ in frames(child):
            if mask == CYLINDER_BITS:
                hidden.append(stamp)
            if len(hidden) == 4:
                break
        child.stdin.write(bytes([0x81]))
        for stamp, mask, *_ in frames(child):
            if mask == SUMMARY:
                assert stamp-hidden[-1] < 500
                break
        # Stats schedules from request start. Reply timestamps also include
        # variable ECU delay. Allow loopback scheduling jitter at the receiver.
        starts = [start for pid, start, _ in server.trace if pid == LOADED_GROUP]
        end = len(groups) + len(hidden)
        stats = starts[end-3:end]
        assert len(stats) == 3 and all(b-a >= .990 for a, b in zip(stats, stats[1:])), stats


def transitions(worker):
    # Enter Stats during a scalar pass, then resume foreground reads.
    with trial(worker, single_only=True) as (child, _):
        for _, mask, *_ in frames(child):
            if mask == 1 << 25:
                break
        child.stdin.write(bytes([0x82]))
        for _, _, _, _, _, _, event in frames(child, 3):
            if event & 4:
                break
        child.stdin.write(bytes([0x81]))
        for _, mask, *_ in frames(child):
            if mask == 1 << 30:
                break
    # Slow scalar passes on Stats charge the entire pass to its budget.
    with trial(worker, single_only=True, delay=.045) as (child, _):
        for _, mask, *_ in frames(child):
            if mask == 1 << 30:
                break
        child.stdin.write(bytes([0x82]))
        starts = []
        for t, mask, *_ in frames(child, 6):
            if mask == 1 << 25:
                starts.append(t)
            if len(starts) == 2:
                assert starts[1]-starts[0] >= 1300, starts
                break
    # A supported slow group should be checked against actual scalar cost.
    with trial(worker, group_delay=.095) as (child, server):
        for _, mask, *_ in frames(child):
            if server.requests.count(CYLINDERS[-1]) >= 3:
                break
        assert server.requests.count(LOADED_GROUP) == 3, server.requests
    print("PASS: HSFZ Stats mid-fallback, slow check budget and measured cost fallback")


def background(worker):
    with trial(worker, page=1) as (child, _):
        groups = []
        for t, mask, valid, _, sweep, _, event in frames(child, 6):
            if mask & CYLINDER_BITS:
                assert mask == CYLINDER_BITS and valid & mask == mask
                assert event == IGN_LOAD_PAIRED and sweep
                groups.append(t)
                if len(groups) == 3:
                    break
        assert all(b-a >= 990 for a,b in zip(groups,groups[1:])), groups
    # A malformed timing response must not disable a working angle request.
    with trial(worker, group_unavailable="225624") as (child, server):
        for _, mask, *_ in frames(child):
            if server.requests.count("225624") >= 5:
                break
        assert server.requests.count(TIMING_GROUP) == 1 and server.requests.count(LOADED_GROUP) > 5
    print("PASS: HSFZ background groups and independent timing fallback")


def independent_groups(worker):
    # The timing group can work even when both cylinder lists are refused.
    with trial(worker, reject_angles=True) as (child, server):
        for _, mask, *_ in frames(child, 2):
            if mask == SUMMARY:
                assert CYLINDERS[-1] in server.requests
                break
    print("PASS: HSFZ timing group survives scalar angle fallback")


def slow_fallback(worker):
    # A temporarily busy extension must remain eligible after the shorter
    # group loses to individual reads in a cost comparison.
    with trial(worker, busy_once=LOADED_GROUP, slow_short=True) as (child, server):
        for _, mask, _, _, sweep, _, event in frames(child, 7):
            if mask == CYLINDER_BITS and sweep and event == IGN_LOAD_PAIRED:
                assert server.requests.count(CYLINDER_GROUP) == 3
                assert CYLINDERS[-1] in server.requests
                break
    print("PASS: loaded group recovers after a costly fallback")


def recovery(worker):
    for fault in ("busy_once", "disconnect_after", "timeout_once"):
        with trial(worker, **{fault: LOADED_GROUP}) as (child, server):
            short = False
            for _, mask, valid, link, sweep, _, load in frames(child, 8):
                if mask != CYLINDER_BITS or not sweep:
                    continue
                if load == IGN_LOAD_PAIRED:
                    assert short and (fault == "busy_once" or link > 1)
                    break
                short = True
            assert CYLINDER_GROUP in server.requests
    print("PASS: HSFZ temporary busy and reconnect recover under load on the same visit")


if __name__ == "__main__":
    exe = Path(sys.argv[1]).resolve()
    startup(exe)
    transitions(exe)
    background(exe)
    independent_groups(exe)
    slow_fallback(exe)
    recovery(exe)
