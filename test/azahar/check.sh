#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cp -R app test/azahar/* "$work/"
go build -o "$work/3dsctl" .
cd "$work"
docker run --rm -v "$work:/work" -w /work \
    devkitpro/devkitarm:20260610@sha256:116afba8df8453961de2936ffab20dd441edf4d682856c1ec8b0e53d7ed0bbf5 \
    sh build.sh
git clone -q --depth 1 --branch makerom-v0.19.0 https://github.com/3DSGuy/Project_CTR.git tools
test "$(git -C tools rev-parse HEAD)" = e8f5f529c54ff9b22a2491a480ffa69206bf7b19
make -C tools/makerom -j2 deps
make -C tools/makerom -j2
tools/makerom/bin/makerom -f cia -o fixture.cia -rsf fixture.rsf -target t -elf fixture.elf -desc app:4
curl -fsSL https://github.com/azahar-emu/azahar/releases/download/2127.1.1/azahar.AppImage -o azahar
echo '0338235f2391744ec4ce11b624e5d4b1ff59b344175f91d5e7d7c2c65fd59641  azahar' | sha256sum -c
unsquashfs -no-progress -o 944632 azahar
xvfb-run -a -s '-screen 0 1280x800x24 -nolisten tcp' python3 run.py
