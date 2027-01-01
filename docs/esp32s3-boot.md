# ESP32-S3 build and boot record (Heltec WiFi LoRa 32 V4)

Date: 2027-01-01 UTC. Scope: first embedded evidence — Blood source compiled to a static library,
linked into an ESP-IDF application, flashed over USB and started on the physical board.

**This is reset boot evidence, not cold power-on evidence.** Every capture begins with
`rst:0x15 (USB_UART_CHIP_RESET)`, the reset the ROM performs when esptool pulses DTR/RTS. A
power-on (`rst:0x1`) capture is still outstanding: the lab board's USB port cannot be power-cycled
on its own (it shares a hub port with other devices), so it needs a hand power-cycle. The support
table therefore does not record device boot as verified yet ([docs/platform-support.md](platform-support.md)).

## What is verified

Three small Blood programs, each exporting `blood_main()`, built with the Blood-ESP32 compiler
(`--target esp32s3 --emit staticlib`), linked into an ESP-IDF v6.1.1 app whose C `app_main` shim
calls and prints the result, flashed over USB, and captured from the USB-Serial/JTAG console at
115200 after a chip reset:

| Program | Blood source in this commit | `blood_main()` returns | Serial line |
| --- | --- | --- | --- |
| hello | `examples/esp32s3-idf-hello` | 42 | `blood_main returned 42` |
| sum | not committed yet (scratch package: `1 + 2 + … + 100` with a `while` loop) | 5050 | `blood_main returned 5050` |
| fact | not committed yet (scratch package: `10!` with a `while` loop) | 3628800 | `blood_main returned 3628800` |

Raw console logs: [docs/evidence/boot-hello.log](evidence/boot-hello.log),
[boot-sum.log](evidence/boot-sum.log), [boot-fact.log](evidence/boot-fact.log).

## What these images do not prove

- **No runtime loop execution.** The `sum` and `fact` loops were constant-folded by LLVM: the
  linked `blood_main` of the factorial image is a literal load of 3628800 and a return. The
  evidence proves a scalar `i32` return across the C ABI, not that a loop with a runtime input
  runs on the MCU. `@export` functions that take arguments or cannot be folded currently fail to
  link on this target (the export wrapper references thread-local frame state the freestanding
  runtime does not define); fixing that is the next compiler change.
- **No heap, timer, restart or trap-path evidence.** No allocation, ownership/bounds error path,
  aggregate FFI, timer, interrupt or controlled restart has been exercised on the board.
- **No peripheral or radio code.** The link map contains no SX126x driver or transmit path
  ([link-map check](evidence/link-map-rf-check.log)); the RF policy still applies in full.
- **No cold power-on boot** (see above).
- **The exact RF front-end variant of the board is not confirmed**; the demo images never touch
  the radio, so nothing here depends on it ([device identity](evidence/device-identity.log)).

## Toolchain and pins

| Component | Version / revision |
| --- | --- |
| Blood-ESP32 compiler | `main` at the commit that adds this file (Phase A + Phase C) |
| Seed compiler that built it | `blood 0.0.29` linux-x86_64 **release archive** sha256 `9b79537d6096747979ea1d63d92a14aacd4a041ab8e1b4c6e8e74329ab421083` (the extracted binary is what runs; its own hash is not recorded) |
| ESP-IDF | v6.1.1, built with its clang toolchain (`CONFIG_IDF_TOOLCHAIN="clang"`) |
| esp-clang | `esp-21.1.3_20260408` (Espressif LLVM 21.1.3) — `BLOOD_CC` for the staticlib and IDF's compiler |
| ESP32-S3 GCC toolchain | `esp-15.2.0_20251204` (libgcc for soft-float and 64-bit helpers) |
| esptool | 5.7.0 (pip, on the Raspberry Pi host) — the distro 4.7.0 cannot read this board's flash past 2 MB |
| Board | Heltec WiFi LoRa 32 V4: ESP32-S3 rev v0.2, 16 MB flash, 2 MB PSRAM, USB vid:pid `303a:1001` |
| Flash settings | 16 MB, DIO, 80 MHz; bootloader at `0x0`, partition table at `0x8000`, app at `0x10000` |

## Build pipeline

1. `BLOOD_CC=<esp-clang>/bin/clang blood build --target esp32s3 --emit staticlib -o libblood.a`
   from the package directory (the package declares `ffi: Ffi { symbols: ["blood_main"] }` and
   `@export("blood_main") pub fn blood_main() -> i32`).
2. An ESP-IDF v6.1.1 project links `libblood.a` into its `main` component; `main/main.c` is a
   platform shim only: `extern int blood_main(void); void app_main(void) { printf(...) }`.
3. `idf.py set-target esp32s3 && idf.py build` produces `bootloader.bin`,
   `partition-table.bin` and the app image (224,128 bytes for all three programs).
4. `esptool --chip esp32s3 --port /dev/ttyACM0 write_flash --flash-mode dio --flash-freq 80m
   --flash-size 16MB 0x0 bootloader.bin 0x8000 partition-table.bin 0x10000 blood_hello.bin`
   (hash verified).
5. Serial capture: pyserial on `/dev/ttyACM0` at 115200 after a DTR/RTS pulse.

Image checksums (MD5 of the app `.bin`):

| Program | MD5 |
| --- | --- |
| hello | `ac5367c6adf2398f37a0785652dfdc38` |
| sum | `9a4dd48c0f2c6116899a0385ba81a961` |
| fact | `e634825deec4a5758d8df19e8e38dd1f` |

## Compiler changes this needed (Phase A + Phase C)

- Phase A: the `esp32s3` target itself (triple `xtensa-esp-unknown-elf`, datalayout
  `e-m:e-p:32:32-v1:8:8-i64:64-i128:128-n32`, `-mcpu=esp32s3`, B32, freestanding), target-neutral
  compiler arms, a minimal `.bss` freestanding page source, tests.
- Phase C: the freestanding runtime emits `internal` linkage instead of `private` (LLVM's Xtensa
  backend prints `.L`-prefixed private symbols in literal-pool/TPOFF relocations without the
  prefix, leaving undefined symbols), and `cdylib_firewall` / `thread_exit_attach` are off for
  freestanding targets.

## Limits of this evidence

- Integer arithmetic and return values only; no allocation, timers, interrupts, peripherals or
  radio code. This is not MeshCore parity evidence.
- Cold-start repeatability and any timer/restart test are not yet demonstrated.

## Reproduce

See `examples/esp32s3-idf-hello/README.md` and
[docs/recovery.md](recovery.md) for device selection, backup and restore.
