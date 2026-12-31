import json
import os
from pathlib import Path
import socket
import subprocess
import tempfile
import time

root = Path.cwd()
cia = root / "fixture.cia"
cases = [
    ("waiting", None, 5), ("digest", None, 8), ("denied", "s", 6),
    ("expired", "z", 7), ("installed", "a", 0),
]

def ready(process):
    until = time.monotonic() + 15
    while time.monotonic() < until:
        if process.poll() is not None:
            raise AssertionError("Azahar exited before listening")
        if "0100007F:8A19 00000000:0000 0A" in Path("/proc/net/tcp").read_text():
            return
        time.sleep(.05)
    raise AssertionError("no loopback listener")

def run(code, key, status, profile):
    sd = profile / "azahar-emu/sdmc"
    env = dict(os.environ, XDG_DATA_HOME=str(profile), XDG_CONFIG_HOME=str(profile / "config"),
               LIBGL_ALWAYS_SOFTWARE="1")
    emulator = subprocess.Popen([root / "squashfs-root/AppRun", "-w", root / "receiver.3dsx"], env=env)
    try:
        ready(emulator)
        if code == "digest":
            data = cia.read_bytes()
            with socket.create_connection(("127.0.0.1", 35353), timeout=5) as client:
                client.sendall(len(data).to_bytes(4, "big") + bytes(32) + data)
                if client.makefile("rb").readline() != b"digest\n":
                    raise AssertionError("bad digest accepted")
        else:
            wait = "0" if code == "waiting" else "35s"
            with subprocess.Popen([root / "3dsctl", "install", "--json", "--wait", wait, cia],
                                  stdout=subprocess.PIPE) as cli:
                if key:
                    deadline = time.monotonic() + 5
                    while not (sd / "3dsctl.part").exists() and time.monotonic() < deadline:
                        time.sleep(.05)
                    time.sleep(.5)
                    subprocess.run(["xdotool", "key", "--delay", "200", key], check=True)
                output = json.loads(cli.communicate(timeout=40)[0])
                if (output["code"], cli.returncode) != (code, status):
                    raise AssertionError(output)
        present = list(sd.glob("Nintendo 3DS/*/*/title/00040000/0f7a0100/content/*.tmd"))
        if bool(present) != (code == "installed"):
            raise AssertionError(f"{code}: unexpected title state")
        print(f"emulator: {code} passed", flush=True)
    finally:
        emulator.kill()
        emulator.wait()

if not cases:
    raise SystemExit("emulator: no cases")
with tempfile.TemporaryDirectory() as tmp:
    for code, key, status in cases:
        run(code, key, status, Path(tmp) / code)
