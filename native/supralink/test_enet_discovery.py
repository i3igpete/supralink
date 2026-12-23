"""Installer worker with synthetic identification replies and a loopback DME."""
import socket
import struct
import sys
import tempfile
from pathlib import Path

from test_most_fallback import gateway, worker, wait_for
from test_replay import ENET_OFFSET, FRAME

packet = struct.Struct(f"<QQI{ENET_OFFSET-20}x4BB1x")
assert packet.size == FRAME.size
default = "169.254.21.3"
live = "169.254.76.53"


def reply(ip=live, tag=b"DIAGADR10", kind=17):
    return socket.inet_aton(ip) + struct.pack(">IH", len(tag), kind) + tag


def failed(frame):
    return frame[2] & 512 and not frame[1]


def fresh(frame):
    return frame[1] & 2


with tempfile.TemporaryDirectory() as temp, socket.socket(type=socket.SOCK_DGRAM) as udp, gateway():
    udp.bind(("127.0.0.1", 0))
    udp.settimeout(3)
    env = dict(TEST_PORT=str(udp.getsockname()[1]), LIVE_IP=live)
    def run(mode="hsfz", fake=None, **changes):
        return worker(sys.argv[1], fake, ["--transport", mode], packet, extra_env={**env, **changes})

    def identify(*answers):
        _, peer = udp.recvfrom(32)
        for answer in answers:
            udp.sendto(answer, peer)

    with run() as (frames, logs):
        identify(reply("169.254.10.1", tag=b"DIAGADR63"), reply("169.254.11.1", kind=18), reply("10.1.2.3"),
                 reply("169.254.0.1"), reply("169.254.255.1"), reply("169.254.20.1", tag=b"DIAGADR101"),
                 reply("169.254.1.2")[:-1], reply(), reply())
        assert wait_for(frames, fresh, 3)[3:] == (169, 254, 76, 53, 3)
    local, shared = Path(temp)/"local", Path(temp)/"shared"
    local.write_text(default+"\n")
    shared.write_text(live+"\n")
    with run("auto", LOCAL_FILE=str(local), SHARED_FILE=str(shared)) as (frames, logs):
        identify(reply(), reply("169.254.2.1"))
        assert wait_for(frames, failed, 3)[2] & 1024
        assert wait_for(frames, failed, 2)[2] & 1024
        assert local.read_text() == default+"\n"
    local.write_text("169.254.12.11\n")
    with run(LOCAL_FILE=str(local), SHARED_FILE=str(shared)) as (frames, logs):
        assert wait_for(frames, failed, 2)[3:] == (169, 254, 12, 11, 1)
        local.write_text("invalid\n")
        assert wait_for(frames, fresh, 3)[-1] == 1
    with run() as (frames, logs):
        identify(reply("169.254.13.8"))
        assert wait_for(frames, failed, 2)[3:] == (169, 254, 13, 8, 3)
        assert wait_for(frames, failed, 2)[-1] == 2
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
        assert wait_for(frames, failed, 2)[3:] == (169, 254, 21, 3, 2)
print("PASS: ENET default, discovery, ambiguous, pinned, shared, MOST and offline fallback")
