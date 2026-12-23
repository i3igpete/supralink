"""Installer worker with synthetic identification replies and a loopback DME."""
import socket
import struct
import sys
import os
import subprocess
import tempfile
from pathlib import Path

from test_most_fallback import SwitchableGateway, gateway, worker, wait_for
from test_replay import ENET_OFFSET, FRAME, OVERVIEW_GROUP, EXCHANGE_OFFSET

generation = EXCHANGE_OFFSET + 8
packet = struct.Struct(f"<QQI{generation-20}xI{ENET_OFFSET-generation-4}x4BB1x")
assert packet.size == FRAME.size
default = "169.254.21.3"
live = "169.254.76.53"


def reply(ip=live, tag=b"DIAGADR10", kind=17):
    return socket.inet_aton(ip) + struct.pack(">IH", len(tag), kind) + tag


def failed(frame):
    return frame[2] & 512 and not frame[1]


def fresh(frame):
    return frame[1] & 2


class DropGroup(SwitchableGateway):
    def response(self, target, req, mode):
        if req == OVERVIEW_GROUP and getattr(self.server, "drop_group", False):
            self.server.drop_group = False
            return None
        return super().response(target, req, mode)


def check(executable, temp, udp, server):
    udp.bind(("127.0.0.1", 0))
    udp.settimeout(3)
    env = dict(TEST_PORT=str(udp.getsockname()[1]), LIVE_IP=live)

    def run(mode="hsfz", fake=None, **changes):
        return worker(executable, fake, ["--transport", mode], packet, extra_env={**env, **changes})

    def identify(*answers):
        _, peer = udp.recvfrom(32)
        for answer in answers:
            udp.sendto(answer, peer)

    with run() as (frames, logs):
        identify(reply("169.254.10.1", tag=b"DIAGADR63"), reply("169.254.11.1", kind=18), reply("10.1.2.3"),
                 reply("169.254.0.1"), reply("169.254.255.1"), reply("169.254.20.1", tag=b"DIAGADR101"),
                 reply("169.254.1.2")[:-1], reply(), reply())
        assert wait_for(frames, fresh, 3)[4:] == (169, 254, 76, 53, 3)
    server.drop_group = True
    with run() as (frames, logs):
        identify(reply())
        wait_for(logs, lambda line: line.startswith(b"TCP "+live.encode()), 2)
        wait_for(logs, lambda line: line.startswith(b"TCP "+live.encode()), 3)
        assert not server.drop_group
        assert wait_for(frames, lambda frame: fresh(frame) and frame[3] > 1, 2)[-1] == 3
    local, shared = Path(temp)/"local", Path(temp)/"shared"
    local.write_text(default+"\n")
    shared.write_text(live+"\n")
    with run("auto", LOCAL_FILE=str(local), SHARED_FILE=str(shared)) as (frames, logs):
        identify(reply(), reply("169.254.2.1"))
        assert wait_for(frames, failed, 3)[2] & 1024
        assert wait_for(frames, failed, 2)[2] & 1024
        assert local.read_text() == default+"\n"
    local.write_text("169.254.12.11\n")
    with run("auto", LOCAL_FILE=str(local), SHARED_FILE=str(shared)) as (frames, logs):
        identify(reply())
        assert wait_for(frames, fresh, 3)[4:] == (169, 254, 76, 53, 3)
        assert local.read_text() == "169.254.12.11\n"
    # A stale endpoint can accept TCP but produce no usable data.
    server.phase.write_text("disconnect")
    with run(LOCAL_FILE=str(local), LIVE_IP="169.254.12.11") as (frames, logs):
        identify(reply())
        assert wait_for(frames, lambda f: failed(f) and f[-1] == 3, 3)[4:8] == (169, 254, 76, 53)
    server.phase.write_text("0")
    with run(LOCAL_FILE=str(local), SHARED_FILE=str(shared)) as (frames, logs):
        identify()
        assert wait_for(frames, failed, 2)[4:] == (169, 254, 12, 11, 1)
        local.write_text("invalid\n")
        assert wait_for(frames, fresh, 3)[-1] == 1
    with run() as (frames, logs):
        identify(reply("169.254.13.8"))
        assert wait_for(frames, failed, 2)[4:] == (169, 254, 13, 8, 3)
        assert wait_for(frames, failed, 2)[-1] == 2
    server.phase.write_text("disconnect")
    with run() as (frames, logs):
        identify(reply())
        # Two TCP sessions without any data retire the discovered endpoint.
        for source in (3, 3, 2):
            assert wait_for(frames, failed, 3)[-1] == source
    server.phase.write_text("0")
    # The menu's separate UDP-only worker reports a candidate, never a connection.
    for replies, source in [([reply()], 3), ([reply(), reply("169.254.9.1")], 4), ([], 0)]:
        with subprocess.Popen([executable, "--search-gateway"], stdout=subprocess.PIPE,
                              env={**os.environ, **env}) as search:
            identify(*replies)
            out, _ = search.communicate(timeout=2)
            assert search.returncode == 0 and len(out) == 5 and out[-1] == source
            if source == 3:
                assert out[:4] == socket.inet_aton(live)
    with worker(executable, None, ["--transport", "hsfz", live], packet, extra_env=env) as (frames, logs):
        assert wait_for(frames, fresh, 2)[-1] == 3
    with run(LIVE_IP=default) as (frames, logs):
        assert wait_for(frames, fresh, 2)[-1] == 2
    with run("auto", "up") as (frames, logs):
        assert wait_for(frames, fresh, 3)[2] & 256
    udp.settimeout(.15)
    try:
        udp.recvfrom(32)
        raise AssertionError("unexpected discovery")
    except socket.timeout:
        pass
    udp.settimeout(3)
    with run("auto") as (frames, logs):
        identify()
        assert wait_for(frames, failed, 2)[4:] == (169, 254, 21, 3, 2)


if __name__ == "__main__":
    with tempfile.TemporaryDirectory() as temp, socket.socket(type=socket.SOCK_DGRAM) as udp, gateway(handler=DropGroup) as server:
        check(sys.argv[1], temp, udp, server)
    print("PASS: automatic and manual ENET discovery, stale settings, ambiguity, shared, MOST and offline fallback")
