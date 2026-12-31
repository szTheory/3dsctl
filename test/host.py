import json
import pathlib
import subprocess
import sys

root = pathlib.Path(sys.argv[1])
cli = root / "3dsctl"
fixture = root / "fixture.cia"
fixture.write_bytes(b"host fixture")
cases = [
    ("approved", "installed", 0), ("waiting", "waiting", 5),
    ("denied", "denied", 6), ("wrong", "expired", 7),
    ("storage", "storage", 10), ("invalid", "invalid", 9),
    ("install", "install", 11),
]

def check(args, code, exit_code):
    result = subprocess.run([cli, "--json", *args], capture_output=True, timeout=5)
    doc = json.loads(result.stdout)
    if (result.returncode, doc["schema"], doc["code"], doc["exit"]) != (exit_code, 1, code, exit_code):
        raise AssertionError((result, doc))
    if not doc["actor"] or type(doc["retry"]) != bool or result.stderr:
        raise AssertionError(doc)
    if code == "waiting" and doc["message"] != "waiting for approval on device":
        raise AssertionError(doc)

if not cases:
    raise SystemExit("host: no cases")
check([], "usage", 2)
check(["install", root / "missing"], "file", 3)
for script, code, status in cases:
    server = subprocess.Popen([root / "host", script], stdin=subprocess.PIPE, stdout=subprocess.PIPE)
    try:
        if server.stdout.readline() != b"ready\n":
            raise AssertionError("host bind failed")
        args = ["install", fixture]
        if script == "waiting":
            args = ["install", "--wait", "0", fixture]
        check(args, code, status)
        server.stdin.close()
        if server.wait(timeout=3):
            raise AssertionError("unexpected publish count")
    finally:
        if server.poll() is None:
            server.kill()
            server.wait()
print("host: CLI and portable receiver passed")
