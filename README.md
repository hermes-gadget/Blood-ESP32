# Blood-ESP32

> **EXPERIMENTAL — an independent development distribution of the Blood compiler. NOT FOR DAILY USE.**
> This is not an official Blood release and it is not affiliated with, endorsed by or sponsored by
> Anomaly or Espressif. Expect breakage; nothing here is production ready or supported for daily
> use.

Blood-ESP32 is a project to add an ESP32 (ESP32-S3 first) target and an embedded runtime to the
[Blood](https://github.com/anomalyco/blood) programming language compiler, so that Blood source can
be compiled into flashable firmware for boards such as the Heltec WiFi LoRa 32 V4. No ESP32 target
exists yet — this is the plan, not a delivered capability.

It exists because the upstream Blood compiler at the pinned revision has no ESP32/Xtensa target
(see [UPSTREAM.md](UPSTREAM.md) and [docs/platform-support.md](docs/platform-support.md)). The work
is built on upstream Blood's compiler and on Espressif's LLVM/Clang and ESP-IDF toolchains, with
licence compliance recorded in [docs/THIRD_PARTY_NOTICES.md](docs/THIRD_PARTY_NOTICES.md).

**Status: M1 start — investigation and baseline only.** No ESP32 target or firmware exists yet.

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
