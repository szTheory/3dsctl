import pathlib
import subprocess
import sys

repo = pathlib.Path(sys.argv[1]) / "probe"
repo.mkdir()
subprocess.run(["git", "init", "-q", repo], check=True)
cases = [
    ("sample.key", b"dummy"), ("sample.cia", b"dummy"),
    ("sample.c", b"/Users" + b"/" + b"example/private"),
    ("sample.c", b"SPDX-License-Identifier: " + b"GPL-3.0-only"),
    ("sample.txt", b"device_id=" + b"1234567890"),
    ("sample.txt", b"password" + b"=" + b"placeholder"),
    ("sample.sav", b"dummy"), ("sample.firm", b"dummy"),
]
if not cases:
    raise SystemExit("host: no leak cases")
for name, data in cases:
    path = repo / name
    path.write_bytes(data)
    subprocess.run(["git", "-C", repo, "add", "-f", name], check=True)
    path.write_bytes(b"clean working copy")
    result = subprocess.run([sys.executable, pathlib.Path(__file__).with_name("scan.py")],
                            cwd=repo, capture_output=True)
    if result.returncode != 1 or b"blocked" not in result.stderr:
        raise AssertionError(name)
    subprocess.run(["git", "-C", repo, "rm", "-q", "-f", name], check=True)
print("host: staged leak fixtures blocked")
