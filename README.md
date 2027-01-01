# Blood-ESP32

> **EXPERIMENTAL — an independent development distribution of the Blood compiler. NOT FOR DAILY USE.**
> This is not an official Blood release and it is not affiliated with, endorsed by or sponsored by
> Anomaly or Espressif. Expect breakage; nothing here is production ready or supported for daily
> use.

Blood-ESP32 adds an ESP32 (ESP32-S3 first) target and an embedded runtime to the
[Blood](https://github.com/anomalyco/blood) programming language compiler, so that Blood source can
be compiled into firmware for boards such as the Heltec WiFi LoRa 32 V4. The `esp32s3` target now
exists for LLVM IR emission and static-library builds; what is verified is listed below.

It exists because the upstream Blood compiler at the pinned revision has no ESP32/Xtensa target
(see [UPSTREAM.md](UPSTREAM.md) and [docs/platform-support.md](docs/platform-support.md)). The work
is built on upstream Blood's compiler and on Espressif's LLVM/Clang and ESP-IDF toolchains, with
licence compliance recorded in [docs/THIRD_PARTY_NOTICES.md](docs/THIRD_PARTY_NOTICES.md).

**Status: M1 in progress.** The `esp32s3` target emits LLVM IR (`--emit ir`) and builds a static
library (`--emit staticlib`) that links into an ESP-IDF v6.1.1 application; three tiny Blood
programs built this way boot on a Heltec WiFi LoRa 32 V4 and print their results over USB serial
([docs/esp32s3-boot.md](docs/esp32s3-boot.md)). No MeshCore translation, peripheral or radio code
exists yet, and nothing here is a supported release.

## Repository contents

This repository is a development distribution of the Blood compiler: the upstream Blood tree at the
revision pinned in [UPSTREAM.md](UPSTREAM.md) (history preserved) with the Blood-ESP32 changes on
top. The upstream project's README is preserved as [README.upstream.md](README.upstream.md); the
upstream language guide is in `docs/guide/` and `skills/blood/`.

Upstream Blood's own GitHub Actions workflows (`.github/workflows/`) are removed from this
distribution so its CI, release and site automation do not run against this fork. Other upstream
`.github` files (issue templates, security policy, release seeds) are kept as-is.

## Documents

- [UPSTREAM.md](UPSTREAM.md) — pinned Blood upstream revision, installed compiler, toolchain state.
- [docs/platform-support.md](docs/platform-support.md) — target/feature support matrix.
- [docs/toolchain-probes.md](docs/toolchain-probes.md) — measured toolchain probe results.
- [docs/esp32s3-boot.md](docs/esp32s3-boot.md) — ESP32-S3 build and boot record with toolchain pins.
- [docs/recovery.md](docs/recovery.md) — backup/restore procedure and the RF-disabled lab profile.
- [docs/ASTRA-SIGNOFFS.md](docs/ASTRA-SIGNOFFS.md) — independent review ledger.
- [docs/THIRD_PARTY_NOTICES.md](docs/THIRD_PARTY_NOTICES.md) — Blood, LLVM and Espressif licence notices.
- [CHANGELOG.md](CHANGELOG.md) — Blood-ESP32 changes.

## Consumers

- [hermes-gadget/MeshBlood](https://github.com/hermes-gadget/MeshBlood) — the MeshCore-to-Blood
  translation that is intended to pin a verified Blood-ESP32 revision for its ESP32-S3 builds. No
  Blood-ESP32 release or pin exists yet.

## Licence

MIT — see [LICENSE](LICENSE), which carries the upstream Blood notice (Copyright (c) 2026 Anomaly)
and the Blood-ESP32 contributors' notice. Espressif LLVM/Clang and ESP-IDF components keep their own
upstream licences (see [docs/THIRD_PARTY_NOTICES.md](docs/THIRD_PARTY_NOTICES.md)).
