"""A read-only competitor on a synthetic single-client HSFZ gateway."""
from pathlib import Path
import queue
import select
import socket
import subprocess
import sys
import threading
import time

from test_most_fallback import (RPM, SwitchableGateway, dme_over_most, full_hsfz, gateway,
                                most_rpm, wait_for, worker)


class SingleClientGateway(SwitchableGateway):
    def handle(self):
        with self.server.lock:
            reader = getattr(self.server, "reader", None)
            # The reader sends just one request. A readable socket after
            # that request indicates peer shutdown, even if its handler
            # is still waiting for the test to release a timed-out reply.
            if reader in self.server.clients and not select.select([reader], [], [], 0)[0]:
                self.server.overlap.set()
        super().handle()

    def response(self, target, req, mode):
        if target == 0x12 and req == "22f190":
            with self.server.lock:
                alone = len(self.server.clients) == 1
                self.server.reader = self.request
            self.server.requests.put(alone)
            if not alone:
                return None
            # Keep the request outstanding until the test releases or interrupts it.
            if not self.server.release.wait(3) or self.server.disconnect:
                return None
            return bytes.fromhex("62f19058")
        return super().response(target, req, mode)


def prepare(server, outcome):
    server.overlap = threading.Event()
    server.requests = queue.Queue()
    server.release = threading.Event()
    server.disconnect = outcome == "disconnect"


def compete(server, reader, outcome, logs=None):
    prepare(server, outcome)
    began = time.monotonic()
    with subprocess.Popen([reader]) as child:
        try:
            assert server.requests.get(timeout=3), "One-shot read shared the HSFZ gateway"
            acquired = time.monotonic()
            time.sleep(.12)  # Longer than the collector's handoff and retry slots.
            with server.lock:
                assert len(server.clients) == 1, "Telemetry reconnected during the read"
            held_until = time.monotonic()
            if outcome == "kill":
                child.kill()
            elif outcome == "cancel":
                child.terminate()
            elif outcome != "timeout":
                server.release.set()
            code = child.wait(timeout=2)
            done = time.monotonic_ns() // 1_000_000
            if outcome == "kill":
                assert code != 0
            else:
                assert code == {"ok": 0, "timeout": 4, "cancel": 3, "disconnect": 5}[outcome], code
        finally:
            server.release.set()
            if child.poll() is None:
                child.kill()
    assert not server.overlap.is_set(), "A second client connected before reader shutdown"
    if logs is not None:
        # Use send times, independent of when the stderr thread drains the pipe.
        def resumed(line):
            if not line.startswith(b"FAKE-MOST send "):
                return False
            sent = int(line.split()[-1]) / 1e9
            assert not acquired <= sent < held_until, "MOST issued a request under the exclusive lease"
            return sent >= held_until

        wait_for(logs, resumed, timeout=2)
    print(f"{outcome}: exclusive access after {(acquired - began) * 1000:.0f} ms")
    return acquired - began, done


def handoff(executable, reader, transport, fake, outcomes, recover=False):
    with gateway(handler=SingleClientGateway) as server, \
            worker(executable, fake, ["--transport", transport], delay_ms=15,
                   extra_env={"ID6_FAKE_MOST_TRACE_SEND": "1"}) as (frames, logs):
        healthy = fake == "up" and transport != "hsfz"
        live = dme_over_most if healthy else full_hsfz
        if fake == "drop":
            wait_for(logs, lambda line: b"transport: MOST" in line)
        before = wait_for(frames, live, timeout=6)
        for outcome in outcomes:
            _, done = compete(server, reader, outcome, logs if healthy else None)

            def fresh_rpm(f):
                updated, generation, _ = f[-3:]
                source = most_rpm(f) if healthy else generation > before[-2] and f[3] == 5000
                return f[0] > done and updated & f[1] & RPM and source

            frame = wait_for(frames, fresh_rpm, timeout=2)
            print(f"PASS: {transport}/{fake} fresh RPM after {frame[0] - done} ms")
            before = wait_for(frames, lambda f: f[0] >= frame[0] and live(f), timeout=3)
        if healthy:
            assert server.seen == {(0, 0x12, "22f190")}, "Healthy MOST switched to ENET"
        if recover:
            wait_for(frames, dme_over_most, timeout=40)
            print("PASS: background MOST probe retakes priority after an ENET handoff")


def worker_first(executable, reader):
    with gateway(handler=SingleClientGateway) as server:
        prepare(server, "timeout")
        with subprocess.Popen([reader]) as child:
            assert server.requests.get(timeout=3)
            with worker(executable, "up") as (frames, logs):
                wait_for(logs, lambda line: b"verifying RPM" in line, timeout=2)
                assert child.wait(timeout=2) == 4
                server.release.set()
                wait_for(frames, dme_over_most, timeout=4)
    # Handler records the request after response() returns. Wait for the
    # gateway context to join its handlers before checking the complete trace.
    assert server.seen == {(0, 0x12, "22f190")}, server.seen
    print("PASS: an occupied lease at startup does not demote healthy MOST")


def silent_probe(executable, reader):
    with gateway(handler=SingleClientGateway) as server, \
            worker(executable, "silent-after-probe",
                   extra_env={"ID6_FAKE_MOST_SLOW_PROBE_CLOSE": "1"}) as (frames, logs):
        wait_for(logs, lambda line: b"transport: MOST" in line)
        before = wait_for(frames, full_hsfz, timeout=22)
        wait_for(logs, lambda line: b"verifying RPM" in line, timeout=36)
        # Either the silent RPM wait or the 2.3 s DSI close would exhaust the lease budget.
        elapsed, done = compete(server, reader, "ok")
        assert elapsed < 1, "Reader waited for the silent RPM timeout"
        fresh = wait_for(frames, lambda f: f[0] > done and f[-2] > before[-2]
                         and f[-3] & f[1] & RPM and f[3] == 5000, timeout=1)
        print(f"Probe interruption: fresh ENET RPM after {fresh[0] - done} ms")
    print("PASS: a pending MOST probe yields with the ENET owner")


def telemetry_disconnect(executable, reader):
    with gateway(handler=SingleClientGateway) as server, \
            worker(executable, None, ["--transport", "hsfz"]) as (frames, _):
        before = wait_for(frames, full_hsfz)
        with server.lock:
            client, = server.clients
            client.shutdown(socket.SHUT_RDWR)
        compete(server, reader, "ok")
        wait_for(frames, lambda f: f[-2] > before[-2] and full_hsfz(f), timeout=3)
    print("PASS: disconnected telemetry releases the lease and reconnects")


def stale_waiter(executable):
    with gateway(), worker(executable, None, ["--transport", "hsfz"]) as (frames, _):
        before = wait_for(frames, full_hsfz)
        # A waiter that exits after notifying the owner leaves no live worker.
        with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as waiter:
            waiter.sendto(b"\x01", ("127.0.0.1", 42861))
        wait_for(frames, lambda f: f[-2] > before[-2] and full_hsfz(f), timeout=3)
    print("PASS: abandoned lease notification cannot strand telemetry")


if __name__ == "__main__":
    collector, reader = (Path(arg).resolve() for arg in sys.argv[1:])
    faults = ("ok", "timeout", "cancel", "kill", "disconnect")
    handoff(collector, reader, "hsfz", "up", faults)
    handoff(collector, reader, "auto", "drop", faults, recover=True)
    handoff(collector, reader, "auto", "up", ("ok",))
    handoff(collector, reader, "most", "up", ("ok",))
    worker_first(collector, reader)
    silent_probe(collector, reader)
    telemetry_disconnect(collector, reader)
    stale_waiter(collector)
