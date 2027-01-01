# Upstream baseline

Recorded 2027-01-01 (UTC).

## Blood (compiler and standard library)

- Repository: <https://github.com/anomalyco/blood> (default branch `dev`)
- Licence: MIT — Copyright (c) 2026 Anomaly
- Documentation: <https://blood-lang.org>

| Field | Value |
| --- | --- |
| Pinned baseline | `f7d9eb3e638c7ec3cf9be08106c6a36b1f4e230d` (`dev`, 2026-12-31 18:42:18 -0800) |
| Distribution checkout | this repository, branch `main` (the pinned upstream history is preserved; Blood-ESP32 commits sit on top) |
| Latest observed | `cc2e22069ee8564ce6297386c0b5ca07a97b8e8a` (`dev`, 2027-01-01 03:16:20 +0000; observed 2027-01-01T03:18Z — observation only, not pinned) |
| Latest release notes in tree | `releases/v0.0.29.md` |
| Installed `blood` compiler on the build host | `blood 0.0.25 (store vintage #e480e909)` |

The installed compiler is older than the pinned `dev` baseline. The first `--target` probe below was
run with it; a local study copy of the v0.0.25 tree on a private branch (not an upstream commit) was
read alongside it. Neither is an upstream baseline for pinning.

### Baseline facts (measured at the pin)

- `compiler/codegen/target_profile.blood` defines `TARGET_PROFILES: [TargetProfile; 18]`: macOS,
  Linux (x86_64/arm64, glibc and musl), Windows (x64/arm64), wasm32 (unknown/wasi), the Apple app
  destinations and Android arm64.
- `TargetArch` = `Aarch64 | X86_64 | Wasm32`. There is no Xtensa/ESP32 arch.
- `CAbi` = `Aapcs64 | SysV64 | Win64 | Wasm32`.
- `PtrWidth` has `B64` and `B32`; `ObjFormat` has `MachO | Elf | Coff | Wasm`.
- No `esp32` or `xtensa` string appears in `compiler/` or `docs/targets.md`.
- A host build (`--target linux-x64`) of a minimal Blood program (`fn main() -> u8 { return 42 }`,
  five lines with its `namespace probe` line and blank line) works with the installed 0.0.25
  compiler; `--target xtensa-esp32s3-elf` is rejected as an unrecognised target.

## Espressif toolchain (to be pinned)

| Component | Version / revision | Status |
| --- | --- | --- |
| Espressif LLVM/Clang (`espressif/llvm-project`) | `esp-22.1.4_20260825` (clang/libs/lld x86_64-linux-gnu, sha256 verified) | downloaded and probed on the build host — see [docs/toolchain-probes.md](docs/toolchain-probes.md); **not pinned** for builds |
| ESP-IDF (`espressif/esp-idf`) | — | not installed, not pinned |
| ESP-IDF tools for ESP32-S3 | — | not installed, not pinned |
| Heltec WiFi LoRa 32 V4 board definition (upstream MeshCore `boards/heltec_v4.json`) | MeshCore `0ec90837…` | recorded in MeshBlood |

Licences: ESP-IDF is Apache-2.0; the espressif/llvm-project fork carries the LLVM project licence
(Apache-2.0 WITH LLVM-exception). [docs/THIRD_PARTY_NOTICES.md](docs/THIRD_PARTY_NOTICES.md)
reproduces Blood's MIT text and links the Espressif licence texts rather than copying them.

## Build environment

- Linux x86_64 build host, 12 vCPU, 20 GB RAM, Ubuntu 24.04 userland.
- gcc 13.3.0, clang 18.1.3, python 3.14.9, platformio (`pio`).
- Upstream checkouts, probes and reference builds live outside the repository so the repo stays
  source-only; their paths are not part of this public baseline.

## Known limitations at baseline

- No ESP32/Xtensa target in the pinned Blood compiler; no Blood-ESP32 compiler changes exist yet.
- An esp-clang 22.1.4 distribution has been downloaded, verified and probed (see
  [docs/toolchain-probes.md](docs/toolchain-probes.md)); no ESP-IDF install exists and no Espressif
  component is pinned for builds.
- No firmware has been built or booted.
