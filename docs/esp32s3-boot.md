# ESP32-S3 build and boot record (Heltec WiFi LoRa 32 V4)

Date: 2027-01-01 UTC. Scope: Blood source compiled to a static library, linked into an ESP-IDF
application, flashed over USB and run on the physical board.

**Boot types recorded.** Most captures begin with `rst:0x15 (USB_UART_CHIP_RESET)`, the reset the
ROM performs when esptool pulses DTR/RTS (or when the capture script does). A **cold power-on
boot** was also recorded on 2027-01-01 by a hand unplug/replug of the board — see
[Cold power-on boot](#cold-power-on-boot) below.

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

## Trap behaviour (error paths)

Two error paths were exercised on the board (both end in LLVM's `llvm.trap()` → the Xtensa
`ill` instruction, which ESP-IDF reports as `Guru Meditation Error: Core 0 panic'ed
(IllegalInstruction)` with a register dump and backtrace, then reboots; the same firmware traps
again, so the console shows the boot/panic loop):

- **Integer overflow:** `@overflow(trap)` on `2147483647i32 + 1` traps — log
  [docs/evidence/trap-overflow.log](evidence/trap-overflow.log).
- **Bounds:** `std.buf.get(5u64)` on a one-element `std.buf<i32>` traps `bounds_check` — log
  [docs/evidence/trap-bounds.log](evidence/trap-bounds.log).

Traps are not turned into a printable message on this target yet (no trap-message writer); the
panic dump is the evidence. A tidy abort or message writer is future work.

## What these images do not prove

- **Heap allocation works through `std.buf` (after the Phase F ABI fix).** The first
  `std.buf<i32>` attempt trapped on the first allocation; the cause was the Xtensa frame pointer
  (see below). With the fix, `examples/esp32s3-idf-hello` style probes on the board give
  `buf_len0 = 0`, `buf_push_len = 1`, `buf_one_len = 1` and `blood_heap_sum(50) = 1225`
  (`std.buf.new<i32>()` + 50 `push`es + sum, allocating from the ESP-IDF heap). Source:
  `examples/esp32s3-heap-demo`; log: [docs/evidence/heap-demo.log](evidence/heap-demo.log). Built
  with `--opt 0` and a compiler-matched std store: at `--opt 1` or higher that demo build with
  esp-clang 21.1.3 crashed in PEI (`Cannot scavenge register` in `blood$std.rt.slab_free`; the
  later compiler revision in the M5 section below builds the companion firmware at `--opt s`).
  Rebuilt from the
  completed example project (its own C shim and CMake files) and run again on the board:
  `blood_heap_demo.bin`, 236,784 bytes, MD5 `d4db68f5828f3dea3e3e3256cc9d6ca8`, same
  `blood_heap_sum(50) = 1225` — [heap-demo-example.log](evidence/heap-demo-example.log).
- **No verified by-value aggregate FFI and no floating point.** The `@export` signatures
  exercised here are scalars and pointers. A `@repr(C)` record export does compile — the Xtensa
  `CAbi` row is borrowed from SysV64 — but its register/stack classification has not been
  checked against the ESP32-S3 C ABI on the board, so by-value records at the C boundary are
  unsupported. This is narrow integer-boundary feasibility, not general ABI support.
- **Single task only.** Thread-local runtime state is lowered to plain globals for Xtensa, so
  Blood state is process-wide; calling (or being called by) several FreeRTOS tasks has not been
  tested.
- **No peripheral or radio code.** The link map contains no SX126x driver or transmit path
  ([link-map check](evidence/link-map-rf-check.log)); the RF policy still applies in full.
- **The exact RF front-end variant of the board is not confirmed**; the demo images never touch
  the radio, so nothing here depends on it ([device identity](evidence/device-identity.log)).

## Heap alignment on ESP-IDF (M5 companion firmware)

The MeshBlood Heltec V4 companion firmware (a Blood role loop over an ESP-IDF shim) exposed an
allocator assumption the small heap demo did not: `std.rt`'s buffer and string allocator assumes
each host block is 16-byte aligned, while ESP-IDF `malloc` only guarantees 4-byte alignment
(`UNALIGNED_MEM_ALIGNMENT_BYTES` in `components/heap/heap_caps_base.c`; `malloc` →
`heap_caps_malloc_default` → `heap_caps_aligned_alloc_base(4, ...)`). The 32-bit Xtensa target
uses `std.os.target_os()` tag 3 (shared with the two wasm32 targets, freestanding
`wasm32-unknown-unknown` and `wasm32-wasi`: `compiler/codegen/target_profile.blood` maps
`.Wasi | .Unknown => 3`), where `std.rt.buf_free_sized` and `std.rt.str` trap `TRAP_DOUBLE_FREE`
for any non-zero address with `(addr & 7) != 0`. A validly malloc'd block whose address ended in
`4` or `0xc` therefore trapped `__blood_trap_double_free` inside `buf_free_sized` during
`CompanionNode.begin` at `--opt s`/`z`/`1`.

Fix (one commit, `std/rt/buf.blood`; `std/rt/str.blood` only changes comments): on tag 3 every
`std.rt` buffer and string block allocation requests at least 16-byte alignment through
`posix_memalign`; the zero-filled allocation path zeroes a `buf_block` instead of calling
`calloc`; `buf_reallocs_flags` refuses the host `realloc` (which can move a block to a four-byte
boundary) so growth keeps its alignment through the existing allocate/copy/free arm. Tag 3's
other users: freestanding `wasm32-unknown-unknown`, whose allocator already returns 16-byte
aligned blocks, and `wasm32-wasi` (a hosted target on the shared runtime; not built or tested
for this change). On wasm this is behaviour-preserving, but not cost-free: every tag-3 allocation
goes through the out-of-line `rt_host_alloc_aligned` → `posix_memalign` wrapper, zero-filled
blocks are fully `memset`, and in-place `realloc` growth becomes copy growth. All double-free
traps are unchanged. `std/rt/buf_tests` gains an uneven-size alignment/zero-fill/growth
regression (host suite: `buf_tests` 143 passed, `buf_realloc_tests` + `str_tests` + `arena_tests`
+ `slab_tests` 107 passed; both suites now also run in `scripts/smoke.sh` and CI).

Scope: this commit covers the `std.rt` buffer/string allocator only (`rt_alloc`,
`rt_host_alloc_aligned`, `buf_*`, `str_wasm_alloc`). Other tag-3 allocation paths still call
ESP-IDF's 4-byte-aligned `malloc` on Xtensa — `@__blood_cell_alloc` in
`compiler/llvm/runtime/freestanding.blood` for alignments 8 and 16, `host_cell_alloc_into`, the
raw `std.rt.cell_alloc` intrinsic and the arena segment base. None reaches `buf_free_sized`;
they are tracked separately in issue #16.

Verified on the Heltec V4 with the MeshBlood companion firmware at `--opt s` (Blood-ESP32
compiler built from this branch at `9930e6411` with esp-clang 21.1.3; MeshBlood firmware shell
`d4649b3` plus the two temporary markers below, hence `App version: d4649b3-dirty` in the
capture; app `meshblood_companion.bin`, 2,038,048 bytes, MD5
`8363700c70806e0fbd982c6ffbacb178` from the build output of that image — the serial capture
itself has no size or MD5 line): after the boot banner, `CompanionNode.begin` returns and the
role loop (`app_step` + serial pump + storage flush) runs continuously — [the capture](evidence/m5-heap-alignment.log)
shows `MB:BEGIN-OK` then 19 `MB:HB` beats at 1 Hz (about 20 s; the capture has no timestamps)
with no trap or reset. Those two markers were temporary `serial_write` calls in MeshBlood's
firmware shell (not committed there). The pre-fix failure (the same firmware trapping inside
`CompanionNode.begin`) was observed on the board through the serial console but no pre-fix
capture is committed.

Re-checked on the board after the review-fix commit `67e95eef8` (comments, dead-code cleanup and
tests/docs/smoke only): the compiler and std store were rebuilt from that revision, MeshBlood
`12c5ace` was re-linked at `--opt s` (app `meshblood_companion.bin`, 2,038,624 bytes, MD5
`9159f5e0e353e14d93832f56451adf8e`), flashed and reset; `CMD_DEVICE_QUERY` answered
`RESP_CODE_DEVICE_INFO` — [m5-heap-alignment-recheck.log](evidence/m5-heap-alignment-recheck.log).

## Cold power-on boot

The board's USB port is on a shared hub that cannot be switched, so a cold boot needs a hand
unplug/replug. A capture cannot rely on the serial port being open at the instant of power-up
(the USB device re-enumerates only after the chip has already started), so the cold boot has to
leave a record that a later attach can read.

`examples/esp32s3-coldboot-record` does that. Its ESP-IDF shim (`main/main.c`) is platform code
only: on every boot it prints the stored record log, calls the Blood exports `blood_cb_sum(100)`
and `blood_cb_fact(10)` with runtime arguments, and then — **after both calls return** — appends
a record to NVS: sequence number, `esp_reset_reason()`, both inputs and results, the completion
marker `0x600D0001` and a CRC32. It commits the record, reads it back and compares it byte for
byte (`written=ok readback=ok`). The log keeps four slots.

Sequence on 2027-01-01 (compiler built from `6cad219c3`; app image `blood_coldboot.bin`
256,496 bytes, MD5 `bda8421cd021ce132deb34cbd2197cdc`):

1. After flashing, the attach boot (`reset=11`, `ESP_RST_USB`, a DTR/RTS reset) wrote
   `seq=1 reset=11 (USB)` — [coldboot-record-first-boot.log](evidence/coldboot-record-first-boot.log).
2. The board was unplugged and replugged by hand **twice**. Each power-on boot (reset reason
   `1`, `ESP_RST_POWERON`) computed the two Blood values, appended its record and read it back.
3. On the next attach the console printed the whole log
   ([coldboot-record.log](evidence/coldboot-record.log)):

   ```
   record log (3 slot(s)):
     log[0]: seq=1 reset=11 (USB) sum(100)=5050 fact(10)=3628800 complete=0x600d0001 crc=ok
     log[1]: seq=2 reset=1 (POWERON) sum(100)=5050 fact(10)=3628800 complete=0x600d0001 crc=ok
     log[2]: seq=3 reset=1 (POWERON) sum(100)=5050 fact(10)=3628800 complete=0x600d0001 crc=ok
   ```

Both POWERON records carry the results and the completion marker the shim writes only after the
Blood calls return, with a valid CRC — the two cold power-on boots ran the Blood computations to
completion.

Repeated from the clean commit `72a87e027` (app version `v0.0.28-1029-g72a87e027`, image
256,544 bytes, MD5 `5b9ee62da9e74d8cd579508fb430eba8`), which also resets an invalid stored log
instead of indexing it and whose `main.blood` libblood.a is the same build as before. The app
was written at `0x10000` only, so NVS survived: the attach printed the previous four slots
(seq 1–4) and appended `seq=5` ([coldboot-record-clean-refash.log](evidence/coldboot-record-clean-refash.log)).
Two more hand power cycles then produced two further POWERON records; the next attach
([coldboot-record-clean.log](evidence/coldboot-record-clean.log)):

```
this boot reset reason: 11 (USB)
record log (4 slot(s)):
  log[0]: seq=4 reset=11 (USB) sum(100)=5050 fact(10)=3628800 complete=0x600d0001 crc=ok
  log[1]: seq=5 reset=11 (USB) sum(100)=5050 fact(10)=3628800 complete=0x600d0001 crc=ok
  log[2]: seq=6 reset=1 (POWERON) sum(100)=5050 fact(10)=3628800 complete=0x600d0001 crc=ok
  log[3]: seq=7 reset=1 (POWERON) sum(100)=5050 fact(10)=3628800 complete=0x600d0001 crc=ok
blood_cb_sum(100) = 5050
blood_cb_fact(10) = 3628800
record: appended seq=8 reset=USB complete=0x600d0001 written=ok readback=ok
```

(An earlier, weaker version of this test stored only the reset reason before calling Blood and
could not show that the cold boot's own results existed; it was replaced by this one.)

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

- **Phase F: no frame pointer on Xtensa (multi-word ABI fix).** A `std.buf` program trapped on
  its first allocation. Probe programs on the board showed why: a function returning a 24-byte
  `struct { p: u64, l: u64, c: u64 }` by value came back with correct low words but garbage high
  words (`h.l = 0x3fc97ff8_00000002`, the high half a stack address), so `h.l == 2u64` was false
  while `(h.l & 0xff)` was 2 — while `malloc`/`posix_memalign` called directly from Blood, scalar
  `u64` arithmetic, and `{ u64, u64 }` tuple returns all worked. Disassembly showed the callee
  saving its frame pointer into `a7`, which is also the sixth argument register, so the caller's
  last argument word was lost. LLVM's Xtensa backend places the frame pointer in `a7`; emitting
  `"frame-pointer"="none"` for Xtensa (unit attributes, runtime attributes, `ir.blood`'s
  `format_unit_attr_row` and `freestanding.rt_ir`) keeps the whole `a2..a7` argument range. With
  it: records return intact, `std.buf` push/one work and `blood_heap_sum(50) = 1225`. Stripping
  `fastcc` was tried first and produced identical code, so it was not the cause.

`llvm-nm` on the built `libblood.a`: no `TPOFF` symbol; undefined references are only platform
symbols (`malloc`, `free`, `posix_memalign`, `memcpy`, `strlen`, `_exit`, `__atomic_store_8` and
the overflow trap symbol).

## Limits of this evidence

- Integer arithmetic, loops, a timer callback, a clean software restart, one `std.buf` heap
  program and two trap paths (integer overflow, buffer bounds); heap code only at `--opt 0`.
  No interrupts beyond the timer, no peripherals or radio code, single task only. This is not
  MeshCore parity evidence.

## Reproduce

See `examples/esp32s3-idf-hello/README.md` and [docs/recovery.md](recovery.md) for device
selection, backup and restore.
