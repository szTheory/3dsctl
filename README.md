# 3dsctl

A scriptable command-line tool and companion app for managing a Nintendo 3DS
homebrew setup over the local network, designed to be driven by people or AI agents.

The first prototype runs in Azahar on loopback. Use an isolated emulator profile
and a self-built fixture. Keep the unpaired receiver off physical consoles.

## Host checks

Install Go 1.24 or later, a C compiler, OpenSSL development headers, pkg-config,
Python 3 and Git. Enable the staged-file scan with
`git config --local core.hooksPath .githooks`. Run `sh test/check.sh` from a
Git checkout. The scan checks the entire index, including force-added files.
Review changes for sensitive material before committing.

## Emulator checks

On Ubuntu 24.04 x86-64, install Docker and the emulator dependencies listed in
[the workflow](.github/workflows/check.yml). Run `sh test/azahar/check.sh`.
It builds a temporary receiver and fixture, checks the emulator download,
and tests actual keyboard input under Xvfb.

With the receiver running, use `3dsctl install --json fixture.cia`. The app
shows the title ID, version, size and SHA-256. Press A to install or B to deny.
The receiver handles one request up to 16 MiB and expires approval after 20 seconds.
Use `--wait 0` for an immediate waiting result. The device still owns the pending
decision until it expires. The default CLI wait is 30 seconds.

Each JSON result has schema 1, a code, exit status, retry flag, actor and message.
The actor identifies who acts next.

| Code | Exit | Retry | Actor |
| --- | ---: | --- | --- |
| installed | 0 | no | none |
| usage | 2 | no | caller |
| file | 3 | no | caller |
| offline | 4 | yes | caller |
| waiting | 5 | no | owner |
| denied | 6 | no | owner |
| expired | 7 | yes | caller |
| digest | 8 | no | caller |
| invalid | 9 | no | caller |
| storage | 10 | no | owner |
| install | 11 | no | owner |
| unknown | 12 | no | owner |

## Hardware checklist

Each hardware run needs separate owner approval. Back up the card first. Use a
self-built title with the offline build, check approval and launch, then check
that damaged input leaves the card readable and no new title. Record results
without identifiers or personal paths. Hardware validation remains open.

This unofficial project is independent of Nintendo. Bring your own content.
Licensed under [Apache-2.0](LICENSE).
