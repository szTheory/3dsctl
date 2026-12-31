"""Scan the exact staged blobs, including files ignored by git."""
import re
import subprocess
import sys

forbidden = re.compile(rb"\.(3dsx?|cci|cxi|cia|nds|sav|firm|bin|key|pem|p12|smdh|elf|rom|dat|seed|tik|tmd|app|der|b9s|iso|zip|7z|rar|gz|tar|img|db|jks|pfx)$", re.I)
content = re.compile(rb"(?:/Users/|/home/|[a-z]:\\Users\\)[a-z0-9_.-]+|"
                     rb"-----BEGIN [A-Z ]*PRIVATE KEY-----|"
                     rb"(?:ghp_|github_pat_|AKIA|xox[baprs]-)[a-z0-9_-]{16,}|"
                     rb"(?:password|api[_-]?key|token|secret|device[_-]?id|serial|movable|otp)\s*[:=]\s*['\"]?[a-z0-9_-]{8,}|"
                     rb"\b[0-9a-f]{32}\b|\b[A-Z]{2,3}\d{9}\b|"
                     rb"SPDX-License-Identifier:\s*(?:A?GPL|LGPL)|GNU (?:AFFERO |LESSER )?GENERAL PUBLIC LICENSE", re.I)

def scan(path, data):
    return forbidden.search(path) or b"\0" in data or content.search(data)

def main():
    entries = subprocess.check_output(["git", "ls-files", "--stage", "-z"]).split(b"\0")[:-1]
    if not entries:
        raise SystemExit("host: no staged files to scan")
    failed = False
    for entry in entries:
        meta, path = entry.split(b"\t", 1)
        mode, blob, stage = meta.split()
        if mode == b"160000" and path == b".planning" and stage == b"0":
            continue
        if mode not in (b"100644", b"100755") or stage != b"0":
            failed = True
            continue
        data = subprocess.check_output(["git", "cat-file", "blob", blob])
        if scan(path, data):
            print("host: blocked", repr(path), file=sys.stderr)
            failed = True
    return int(failed)

if __name__ == "__main__":
    sys.exit(main())
