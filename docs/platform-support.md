# Platform support

Status at the M1 start (2027-01-01). Every ESP32 row is `not started` until there is evidence for
it.

| Target | compile-link | host simulation | device boot | peripherals | real functionality | RF interoperability | Notes |
| --- | --- | --- | --- | --- | --- | --- | --- |
| ESP32-S3 (Xtensa LX7) — Heltec WiFi LoRa 32 V4 | not started | not started | not started | not started | not started | not started | First embedded target; RF-off required for future lab firmware, not implemented or validated; no RF transmission authorised |
| ESP32 (original Xtensa LX6) | not started | — | not started | not started | not started | not started | Not planned; track upstream Blood support first |
| ESP32-C3/C6 (RISC-V) | not started | — | not started | not started | not started | not started | Separate architecture; not assumed interchangeable |
| Host targets (linux-x64, linux-arm64, macOS, Windows, wasm32, Apple app targets, Android) | unchanged upstream | — | — | — | — | — | Must stay green; host regressions block every release |

## Upstream target table

The pinned Blood compiler has 18 `TARGET_PROFILES` rows and lists no ESP32/Xtensa target (see
`UPSTREAM.md`). Adding the ESP32-S3 profile and its ABI/runtime support is the purpose of this
project.

## Evidence rules

- `compile-link`: the pinned compiler produces an object or firmware image for this target from
  Blood source, with exact revisions recorded.
- `device boot`: the physical board boots a Blood-authored image and produces its expected serial
  output after a cold boot.
- `peripherals`: the named peripheral is exercised on the board.
- `real functionality`: the role-level acceptance check passes.
- `RF interoperability`: only on a verified lawful legacy profile under the MeshBlood lab policy;
  never the current UK main/narrow profile. A simulator or loopback result is never recorded as RF.
