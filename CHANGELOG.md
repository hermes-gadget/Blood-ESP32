# Changelog

## 0.0.0 — 2027-01-01 (M1 start)

- Created the standalone public Blood-ESP32 repository (independent distribution of the Blood
  compiler; not an official Blood or Espressif release).
- Recorded the upstream Blood baseline `f7d9eb3e638c7ec3cf9be08106c6a36b1f4e230d` (`dev`,
  2026-12-31) and the installed compiler `blood 0.0.25 (store vintage #e480e909)` in `UPSTREAM.md`.
- Recorded the measured baseline fact: the pinned Blood compiler has no ESP32/Xtensa target
  (`TargetArch` = Aarch64 | X86_64 | Wasm32; 18 profiles; `--target xtensa-esp32s3-elf` rejected).
- Added README, THIRD_PARTY_NOTICES, `docs/platform-support.md`, `docs/ASTRA-SIGNOFFS.md`.
- No compiler changes or ESP32 firmware exist yet.
