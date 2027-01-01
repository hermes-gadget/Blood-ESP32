# ESP32-S3 build and boot record (Heltec WiFi LoRa 32 V4)

Date: 2027-01-01 UTC. Scope: first embedded evidence — Blood source compiled to a
static library, linked into an ESP-IDF application, flashed and booted on the physical board.

## What is verified

Three independent Blood programs, each exporting `blood_main()`, built with the Blood-ESP32
compiler (`--target esp32s3 --emit staticlib`), linked into an ESP-IDF v6.1.1 app whose C
`app_main` shim calls and prints the result, flashed over USB, and captured from the USB
Serial/JTAG console 8 s after a chip reset:

| Program | What it computes | `blood_main()` returns | Serial line |
| --- | --- | --- | --- |
| `examples/esp32s3-idf-hello` | constant | 42 | `blood_main returned 42` |
| sum | `1 + 2 + … + 100` (`while` loop) | 5050 | `blood_main returned 5050` |
| fact | `10!` (`while` loop) | 3628800 | `blood_main returned 3628800` |

Raw console logs: [docs/evidence/boot-hello.log](evidence/boot-hello.log),
[boot-sum.log](evidence/boot-sum.log), [boot-fact.log](evidence/boot-fact.log).

## Toolchain and pins

| Component | Version / revision |
| --- | --- |
| Blood-ESP32 compiler | this repository, `main` at the commit that adds this file (Phase A + Phase C changes) |
| Seed compiler that built it | `blood 0.0.29` (release binary, sha256 `9b79537d6096747979ea1d63d92a14aacd4a041ab8e1b4c6e8e74329ab421083` for linux-x86_64) |
| ESP-IDF | v6.1.1, built with its clang toolchain (`CONFIG_IDF_TOOLCHAIN="clang"`) |
| esp-clang | `esp-21.1.3_20260408` (Espressif LLVM 21.1.3) — used as `BLOOD_CC` for the staticlib and as IDF's compiler |
| ESP32-S3 GCC toolchain | `esp-15.2.0_20251204` (libgcc for soft-float and 64-bit helpers) |
| esptool | 5.7.0 (pip, on the Raspberry Pi host) |
| Board | Heltec WiFi LoRa 32 V4: ESP32-S3 rev v0.2, 16 MB flash, 2 MB PSRAM, USB hwids `303a:1001` |
| Flash settings | 16 MB, DIO, 80 MHz; bootloader at `0x0`, partition table at `0x8000`, app at `0x10000` |

## Build pipeline

1. `BLOOD_CC=<esp-clang>/bin/clang blood build --target esp32s3 --emit staticlib -o libblood.a`
   from the package directory (the package declares `ffi: Ffi { symbols: ["blood_main"] }` and
   `@export("blood_main") pub fn blood_main() -> i32`).
2. An ESP-IDF v6.1.1 project links `libblood.a` into its `main` component; `main/main.c` is a
   platform shim only: `extern int blood_main(void); void app_main(void) { printf(...) }`.
3. `idf.py set-target esp32s3 && idf.py build` produces `bootloader.bin`,
   `partition-table.bin` and the app image (224,128 bytes for all three programs).
4. `esptool --chip esp32s3 write_flash --flash-mode dio --flash-freq 80m --flash-size 16MB
   0x0 bootloader.bin 0x8000 partition-table.bin 0x10000 blood_hello.bin` (hash verified).
5. Serial capture: pyserial on `/dev/ttyACM0` at 115200 after a DTR/RTS pulse.

Image checksums (MD5 of the app `.bin`):

| Program | MD5 |
| --- | --- |
| hello | `ac5367c6adf2398f37a0785652dfdc38` |
| sum | `9a4dd48c0f2c6116899a0385ba81a961` |
| fact | `e634825deec4a5758d8df19e8e38dd1f` |

## Compiler changes this needed (Phase C)

- The freestanding runtime emits `internal` linkage instead of `private`. LLVM's Xtensa
  backend prints `.L`-prefixed private symbol names in literal-pool and TLS TPOFF relocations
  without the prefix, which left undefined symbols in the object and failed the link.
- `cdylib_firewall` and `thread_exit_attach` are off for freestanding targets: the bare runtime
  has no host setjmp trap guard, futex wake or thread-exit hook.

## Limits of this evidence

- The programs exercise integer arithmetic, loops and return values only: no heap allocation, no
  timers, no interrupts, no peripherals and no radio code. This is not MeshCore parity evidence.
- The image contains no radio driver, so no transmission is possible; the RF policy still applies
  in full ([docs/platform-support.md](platform-support.md)).
- Cold-start repeatability beyond the captures above, and any timer/restart test, are not yet
  demonstrated.
- A full 16 MB flash backup of the board's previous contents was taken before flashing and is
  kept privately; it is not part of this repository.

## Reproduce

See `examples/esp32s3-idf-hello/README.md` for the exact commands, including the staticlib build
and the IDF project layout.
