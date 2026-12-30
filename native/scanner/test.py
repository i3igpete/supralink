"""Exercise the actual helper protocol with the host DSI double."""
import os, subprocess, sys, struct
from pathlib import Path

def run(mode, requests, fail=False):
    p = subprocess.run([sys.argv[1]], env=dict(os.environ, ID6_FAKE_MOST=mode),
                       input=bytes.fromhex(requests), capture_output=True, timeout=15)
    assert (p.returncode != 0) == fail, (p.returncode, p.stderr)
    data = p.stdout
    replies = []
    while data:
        status, n, ms = struct.unpack(">BHI", data[:7])
        assert len(data) >= 7+n and ms < 6000
        replies.append((status, data[7:7+n].hex()))
        data = data[7+n:]
    return replies

if len(sys.argv) > 2 and Path(sys.argv[2]).parent.name == "dme18":
    keys = [line[2:8] for line in Path(sys.argv[2]).read_text().splitlines()]
    assert len(set(keys)) == len(keys) == 21
    assert all(k.startswith("22") for k in keys)
    replies = run("up", " ".join(keys))
    assert len(replies) == 21 and all(status == 0 for status, _ in replies)
    assert replies[0] == (0,"6248071388")
    for bad in ("2e4aab", "22ffff", "01000C", "224436", "2248"):
        assert run("up", bad, True) == []
    print("PASS: 3 control reads, 18 DME candidates and rejected out-of-scope requests on fake MOST")
    sys.exit(0)

assert run("up","224807 01000C 224306") == [(0,"6248071388"), (0,"410c1af8"), (0,"7f2231")]
for bad in ("2e4807","22ffff","01010c","2248"):
    assert run("up",bad,True) == []
assert run("no-route-after-probe","224807 224807")[-1] == (2,"")
assert run("silent-after-probe","224807 224807")[-1] == (1,"")
assert run("no-server","224807",True) == []
print("PASS: MOST read-only whitelist, RPM, OBD, rejection, route refusal, timeout and unavailable server")
fields = Path("installer/cmd/scanner/data/fields.tsv").read_text(encoding="utf8")
keys = sorted({line.split("\t")[0] for line in fields.splitlines()})
cmds = [q if len(q)==6 else "0100"+q[2:] for q in keys]
all_replies = run("up"," ".join(cmds))
assert len(all_replies)==578 and all(status==0 for status,_ in all_replies)
print("PASS: all 578 catalog requests completed on fake MOST")
