# Changelog

## 0.0.4 — 2027-01-01 (RF wording correction)

- `docs/platform-support.md`: the Heltec row no longer says "radio disabled by default"; it states
  that RF-off is required for future lab firmware, is not implemented or validated, and that no RF
  transmission is authorised.

## 0.0.3 — 2027-01-01 (observation record and probe wording)

- `UPSTREAM.md`: latest observed Blood `dev` revision recorded separately from the pin
  (`cc2e22069ee8564ce6297386c0b5ca07a97b8e8a`, 2027-01-01T03:18Z; the pin stays at `f7d9eb3e6`).
- `UPSTREAM.md`: the host probe program is described accurately (five lines including
  `namespace probe` and a blank line).

## 0.0.2 — 2027-01-01 (toolchain status and notices wording)

- `UPSTREAM.md`: the Espressif toolchain table now records the esp-clang 22.1.4 probe install
  (`esp-22.1.4_20260825`, sha256 verified) as downloaded/probed but **not pinned**; ESP-IDF is not
  installed. The "no Espressif toolchain installed" line is corrected accordingly.
- `docs/THIRD_PARTY_NOTICES.md`: LLVM and ESP-IDF licence texts are stated to be linked, not
  reproduced in this repository (Blood's MIT text is reproduced).
- `README.md`: description of the project as planned work (no ESP32 target yet).

## 0.0.1 — 2027-01-01 (distribution import; documentation corrections after review)

- Repository now carries the Blood compiler source: the upstream `anomalyco/blood` history at
  `f7d9eb3e638c7ec3cf9be08106c6a36b1f4e230d` is preserved and Blood-ESP32 commits sit on top of it.
  The upstream README is kept as `README.upstream.md`; upstream `.github/workflows/` is removed so
  upstream CI/release/site automation does not run against this distribution.
- `docs/THIRD_PARTY_NOTICES.md`, `docs/toolchain-probes.md` added; `LICENSE` keeps the upstream
  notice and adds the Blood-ESP32 contributors' notice.
- README wording corrected after independent review: the ESP32 target is planned, not delivered,
  and MeshBlood has not pinned (and no release of) Blood-ESP32 yet.
- `UPSTREAM.md`: private workspace paths removed; the study copy described generically.
- Recorded the measured esp-clang 22.1.4 Xtensa probe (xtensa backend present, data layout,
  elf32-xtensa object).

## 0.0.0 — 2027-01-01 (M1 start)

- Created the standalone public Blood-ESP32 repository (independent distribution of the Blood
  compiler; not an official Blood or Espressif release).
- Recorded the upstream Blood baseline `f7d9eb3e638c7ec3cf9be08106c6a36b1f4e230d` (`dev`,
  2026-12-31) and the installed compiler `blood 0.0.25 (store vintage #e480e909)` in `UPSTREAM.md`.
- Recorded the measured baseline fact: the pinned Blood compiler has no ESP32/Xtensa target
  (`TargetArch` = Aarch64 | X86_64 | Wasm32; 18 profiles; `--target xtensa-esp32s3-elf` rejected).
- Added README, THIRD_PARTY_NOTICES, `docs/platform-support.md`, `docs/ASTRA-SIGNOFFS.md`.
- No compiler changes or ESP32 firmware exist yet.
