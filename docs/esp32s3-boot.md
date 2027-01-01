# ESP32-S3 build and boot record (Heltec WiFi LoRa 32 V4)

Date: 2027-01-01 UTC. Scope: Blood source compiled to a static library, linked into an ESP-IDF
application, flashed over USB and run on the physical board.

**This is reset boot evidence, not cold power-on evidence.** Every capture begins with
`rst:0x15 (USB_UART_CHIP_RESET)`, the reset the ROM performs when esptool pulses DTR/RTS (or when
the capture script does). A power-on (`rst:0x1`) capture is still outstanding: the board's USB port
cannot be power-cycled on its own (it shares a hub port with other devices), so it needs a hand
power-cycle. The support table therefore does not record device boot as verified yet
([docs/platform-support.md](platform-support.md)).

## What is verified

Two stages, both on the same board:

1. **Phase A–C (first boot).** Three tiny programs exporting a constant `blood_main()` — 42,
   5050 and 3628800. Logs: [boot-hello.log](evidence/boot-hello.log),
   [boot-sum.log](evidence/boot-sum.log), [boot-fact.log](evidence/boot-fact.log). The loops in
   those programs were constant-folded by LLVM (the linked `blood_main` of the factorial image is
   a literal load and a return), so this stage only proves a scalar `i32` return across the C ABI.
2. **Phase D (non-trivial exports).** `examples/esp32s3-idf-hello` exports `blood_sum(n)`,
   `blood_fact(n)` and `blood_tick_scale(t)`; the ESP-IDF shim (`main/main.c`) calls them with
   `volatile` runtime arguments, runs a periodic `esp_timer` whose callback calls Blood, and then
   calls `esp_restart()`. Console output after a chip reset
   ([docs/evidence/phase-d-boot.log](evidence/phase-d-boot.log)):

   ```
   blood_sum(100) = 5050
   blood_fact(10) = 3628800
   timer tick 1: blood_tick_scale = 8
   timer tick 2: blood_tick_scale = 15
   timer tick 3: blood_tick_scale = 22
   restarting via esp_restart()
   second boot after restart: staying up
   ```

   Image: app `blood_hello.bin` 228,368 bytes, MD5 `bad74deefc1d1c65eff136cc9ffbf8c8`
   (bootloader `bbe3597be0a9a0589a4d0da9174b9315`, partition table `5d61d196adc3dba01928f264eb169be7`).

So `sum` and `fact` now run their loops on the MCU from runtime arguments, a timer peripheral
callback calls into Blood, and a controlled software restart reboots the chip into the app's
second-boot path.

## What these images do not prove

- **No heap allocation through Blood yet.** The program allocates nothing: the Xtensa runtime now
  calls the ESP-IDF heap for `blood_alloc`/`blood_free` and `malloc`, but no Blood container or
  allocation call has been exercised on the board. A `std.buf` program compiles for `esp32s3` only
  with `--opt 0` at present: at `--opt 1` or higher esp-clang 21.1.3 crashes in PEI
  (`Cannot scavenge register` in `blood$std.rt.slab_free`), a backend bug to work around later.
- **A first heap attempt traps.** A `std.buf<i32>` program (`blood_heap_sum(50)`) built at
  `--opt 0` with a compiler-matched std store links and flashes, but panics on the first allocation:
  `Guru Meditation Error ... IllegalInstruction` with the backtrace
  `buf_grow_val_slow -> buf_resize_aligned -> buf_alloc_checked_aligned ->
  __blood_trap_arena_out_of_memory -> __blood_wasm_record_trap`. So the Xtensa runtime's trap
  record path is not valid on this target and/or the cell allocator's `malloc` returns null here;
  both need fixing before a heap demo can be recorded.
- **No bounds-trap path, aggregate FFI or floating point.**
- **No cold power-on boot** (see above).
- **Single task only.** Thread-local runtime state is lowered to plain globals for Xtensa, so
  Blood state is process-wide; calling (or being called by) several FreeRTOS tasks has not been
  tested.
- **No peripheral or radio code.** The link map contains no SX126x driver or transmit path
  ([link-map check](evidence/link-map-rf-check.log)); the RF policy still applies in full.
- **The exact RF front-end variant of the board is not confirmed**; the demo images never touch
  the radio, so nothing here depends on it ([device identity](evidence/device-identity.log)).

## Toolchain and pins

| Component | Version / revision |
| --- | --- |
| Blood-ESP32 compiler | the commit that adds this file (Phase A + C + D) |
| Seed compiler that built it | `blood 0.0.29` linux-x86_64 **release archive** sha256 `9b79537d6096747979ea1d63d92a14aacd4a041ab8e1b4c6e8e74329ab421083` (the extracted binary is what runs; its own hash is not recorded) |
| ESP-IDF | v6.1.1, built with its clang toolchain (`CONFIG_IDF_TOOLCHAIN="clang"`) |
| esp-clang | `esp-21.1.3_20260408` (Espressif LLVM 21.1.3) — `BLOOD_CC` for the staticlib and IDF's compiler |
| ESP32-S3 GCC toolchain | `esp-15.2.0_20251204` (libgcc for soft-float and 64-bit helpers) |
| esptool | 5.7.0 (pip, on the Raspberry Pi host) — the distro 4.7.0 cannot read this board's flash past 2 MB |
| Board | Heltec WiFi LoRa 32 V4: ESP32-S3 rev v0.2, 16 MB flash, 2 MB PSRAM, USB vid:pid `303a:1001` |
| Flash settings | 16 MB, DIO, 80 MHz; bootloader at `0x0`, partition table at `0x8000`, app at `0x10000` |

## Build pipeline

1. `BLOOD_CC=<esp-clang>/bin/clang blood build --target esp32s3 --emit staticlib -o libblood.a`
   from the package directory (`examples/esp32s3-idf-hello` declares
   `ffi: Ffi { symbols: ["blood_sum", "blood_fact", "blood_tick_scale"] }`).
2. An ESP-IDF v6.1.1 project links `libblood.a` into its `main` component; `main/main.c` is a
   platform shim only (timer + restart + printing; the arithmetic is Blood).
3. `idf.py set-target esp32s3 && idf.py build` produces `bootloader.bin`, `partition-table.bin`
   and `blood_hello.bin` (228,368 bytes).
4. `esptool --chip esp32s3 --port /dev/ttyACM0 write_flash --flash-mode dio --flash-freq 80m
   --flash-size 16MB 0x0 bootloader.bin 0x8000 partition-table.bin 0x10000 blood_hello.bin`
   (hash verified).
5. Serial capture: pyserial on `/dev/ttyACM0` at 115200 after a DTR/RTS pulse; the log shows
   `rst:0x15 (USB_UART_CHIP_RESET)` at the top.

First-stage image checksums (MD5 of the app `.bin`): hello `ac5367c6adf2398f37a0785652dfdc38`,
sum `9a4dd48c0f2c6116899a0385ba81a961`, fact `e634825deec4a5758d8df19e8e38dd1f`.

## Compiler changes this needed

- **Phase A:** the `esp32s3` target itself (triple `xtensa-esp-unknown-elf`, datalayout
  `e-m:e-p:32:32-v1:8:8-i64:64-i128:128-n32`, `-mcpu=esp32s3`, B32, freestanding), target-neutral
  compiler arms, a minimal `.bss` freestanding page source, tests.
- **Phase C:** the freestanding runtime emits `internal` linkage instead of `private` (LLVM's
  Xtensa backend prints `.L`-prefixed private symbols in literal-pool/TPOFF relocations without the
  prefix, leaving undefined symbols), and `cdylib_firewall` / `thread_exit_attach` are off for
  freestanding targets.
- **Phase D:**
  - *Thread-local runtime state.* The compiler emits `thread_local(initialexec)` runtime globals and
    `@llvm.threadlocal.address.p0` calls for arena/frame/drop/clone state. LLVM's Xtensa backend
    lowers those to `@TPOFF` references to undefined `__blood_*@TPOFF` symbols, and an ESP-IDF
    image has no TLS block for a Blood archive. `compiler/llvm/ir.blood::lower_untls_ir` lowers
    every compiler-generated `thread_local` global to a plain global and every
    `@llvm.threadlocal.address.p0(ptr @sym)` call to `getelementptr inbounds i8, ptr @sym, i32 0`,
    for Xtensa only; `shard_finish` applies it to unit/glue shards and
    `RtInput.emit_xtensa_rt_ir` to the runtime shard. Blood state is process-wide on this
    single-task firmware, not per-thread.
  - *Bundled mini-libc collisions.* A non-trivial export pulls in the freestanding runtime object,
    which defined `malloc`/`free`/`calloc`/`realloc`/`posix_memalign`, `memcpy`/`memmove`/`memset`/
    `memcmp`/`memchr`/`strlen`/`strcmp`, stdio stubs, `clock_gettime`, `_exit`, `pthread_*` and
    `sched_yield`, colliding with ESP-IDF's `esp_libc`, newlib and pthread. For Xtensa the runtime
    now skips the bundled mini-libc and its static-arena heap entirely
    (`freestanding_bundles_libc`): ESP-IDF supplies newlib, pthread, `-lm` and
    `clang_rt.builtins`, and Blood's `@malloc`/`@free`/`@posix_memalign` calls and
    `blood_alloc`/`blood_free` all use the ESP-IDF heap. Freestanding wasm32, which has no host
    libc, still bundles the mini-libc unchanged.
  - *`.blood_blame` orphan section.* Checked arithmetic emits a linkonce `.blood_blame` section;
    ESP-IDF's linker script has no rule for it and fails with an unplaced-orphan-section error. The
    Xtensa profile now omits the blame section (`BlameSection.Omitted`), matching freestanding
    wasm32.
  - *Closure/drop helpers* in the shared runtime also use `internal` linkage instead of `private`
    (four Phase C test expectations updated).

`llvm-nm` on the built `libblood.a`: no `TPOFF` symbol; undefined references are only platform
symbols (`malloc`, `free`, `posix_memalign`, `memcpy`, `strlen`, `_exit`, `__atomic_store_8` and
the overflow trap symbol).

## Limits of this evidence

- Integer arithmetic, loops, a timer callback and a clean software restart only: no heap
  allocation, no traps exercised, no interrupts beyond the timer, no peripherals or radio code.
  This is not MeshCore parity evidence.
- Cold-start repeatability (power-on boot) is not yet demonstrated.

## Reproduce

See `examples/esp32s3-idf-hello/README.md` and [docs/recovery.md](recovery.md) for device
selection, backup and restore.
