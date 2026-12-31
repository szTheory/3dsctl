#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
export PYTHONDONTWRITEBYTECODE=1
python3 test/scan.py
python3 test/scan_test.py "$work"
go vet ./...
go test -count=1 -v ./... > "$work/go.log" || { cat "$work/go.log"; exit 1; }
grep -q "^--- PASS:" "$work/go.log" || exit 1
echo "host: Go checks passed"
go build -o "$work/3dsctl" .
cc -std=c11 -Wall -Wextra -Werror -Iapp app/core.c test/host.c \
    $(pkg-config --cflags --libs libcrypto) -o "$work/host"
python3 test/host.py "$work"
