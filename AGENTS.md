# 3dsctl agent guide

- Public Apache-2.0 project. Go for the computer CLI, portable C with libctru for the 3DS app.
- Keep GPL code out of this tree. GPL tools may run as separate programs in CI.
- Never commit games, firmware, keys, saves, device identifiers, personal paths or credentials.
  Test fixtures are built from source in this repository.
- Installs and destructive actions need approval on the console. No test-only bypass in release builds.
- Say what was verified and where: host, emulator or hardware. An emulator pass is not a hardware pass.
- Do not touch a physical console without the owner's say-so for that run.
- Every new check needs a planted failure that turns it red; running zero cases is a failure.
- Local and CI use the same commands. Prefer small, flat dependencies.
- Keep planning content in the private `.planning/` submodule. Public builds and docs must work without it.
