# Changelog

## 0.0.16 — 2027-01-02 (Xtensa Movemask fix: issue #17)

- `compiler/llvm/simd/movemask.blood`: `emit_lane_movemask` no longer forms a wide
  `<W x i1>` value on Xtensa. `emit_xtensa_mask_word` folds the low bit of each
  `<W x i8>` lane with scalar `extractelement`/`and`/`zext`/`shl`/`or` into an i32
  accumulator (W=64: lo/hi words combined into i64), avoiding the Espressif LLVM Xtensa
  BR-register legalisation that miscompiled `trunc <W x i8> to <W x i1>` +
  `bitcast <W x i1> to iW` (masks read 0 for W >= 16 on the ESP32-S3). Other targets keep
  the existing generic / NEON / wasm paths.
- `compiler/llvm/llvm_simd_movemask_tests.blood`: new test asserts the Xtensa lane-fold
  IR for w=16/32/64 (no wide bool trunc/bitcast) and pins x86-64 SSSE3 16/32-lane masks
  to their bool bitcasts.
- Evidence `docs/evidence/m5-xtensa-movemask.log`: device probe before/after on the Heltec
  V4 (find 15/17/19-byte haystacks, std.bytes.find_byte, runtime 16/32-lane bitmask, OR of
  compares, from_bitmask select), esp-clang disassembly observation, LLVM host suite
  unchanged (94/39), MeshBlood 812/812 with the scalar `find_byte` workaround removed and
  a repeater CLI `set name MB-LONGNAME-16PLUS` -> OK transcript.

## 0.0.15 — 2027-01-02 (heap-alignment review fixes: doc scope, evidence provenance, test reachability)

- `docs/esp32s3-boot.md`, `CHANGELOG.md`: tag 3's wasm32 membership (freestanding
  `wasm32-unknown-unknown` and `wasm32-wasi`, `target_profile.blood` `.Wasi | .Unknown => 3`); the
  alignment claim scoped to `std.rt` buffer/string blocks (other tag-3 paths still use ESP-IDF's
  4-byte `malloc`, tracked in issue #16); the wasm cost (out-of-line wrapper, full `memset`,
  copy growth; no wasm build/test run); evidence provenance (app size/MD5 are from the build
  output, not the capture; 19 heartbeats ≈ 20 s with no timestamps; pre-fix failure was
  controller-observed, no pre-fix log committed); the `--opt 1` PEI note qualified to that demo
  build.
- `std/rt/buf.blood`, `std/rt/str.blood`, `std/rt/buf_tests.blood`: dead tag-3 test in
  `buf_resize_aligned`, duplicate tag in `buf_reallocs_aligned` and stale wasm32-only comments
  cleaned up; the new test's comment says it covers the host (tag 0) path, not the tag-3 branch.
- `scripts/smoke.sh`, `.github/workflows/host-checks.yml`: `std/rt/buf_tests.blood` and
  `std/rt/buf_realloc_tests.blood` + `str_tests` + `arena_tests` + `slab_tests` now run with the
  built compiler (143 + 107 passed); recorded in `docs/regression-status.md`.
- `docs/evidence/m5-heap-alignment.log`: CRLF line endings normalised to LF and a trailing space
  removed; no content change.
- `docs/evidence/m5-heap-alignment-recheck.log`: compiler and std store rebuilt from this
  revision, MeshBlood `12c5ace` re-linked at `--opt s` (app 2,038,624 bytes, MD5
  `9159f5e0e353e14d93832f56451adf8e`), flashed, reset; `CMD_DEVICE_QUERY` answered
  `RESP_CODE_DEVICE_INFO`.

## 0.0.14 — 2027-01-02 (Xtensa heap alignment: 16-byte allocations on ESP-IDF's 4-byte malloc)

- `std/rt/buf.blood` (and a comment-only change in `std/rt/str.blood`): ESP-IDF `malloc` only
  guarantees 4-byte alignment (`UNALIGNED_MEM_ALIGNMENT_BYTES`), so a valid host block could sit
  at 4 mod 8 on the shared `target_os() == 3` tag and `buf_free_sized`'s `(addr & 7) != 0` guard
  trapped `TRAP_DOUBLE_FREE` (seen on the Heltec V4 during MeshBlood's `CompanionNode.begin`).
  On tag 3 the `std.rt` buffer/string allocator now requests at least 16-byte alignment via
  `posix_memalign`, zeroes a `buf_block` instead of calling `calloc`, and refuses host `realloc`
  (growth copies through the existing allocate/copy/free arm). Tag 3 is shared with freestanding
  `wasm32-unknown-unknown` (allocator already 16-byte aligned; behaviour-preserving apart from
  copy growth) and `wasm32-wasi` (hosted runtime; not built or tested for this change). The
  double-free traps stay. Other tag-3 allocation paths outside `std.rt` still use ESP-IDF's
  4-byte-aligned `malloc` on Xtensa — tracked in issue #16.
- `std/rt/buf_tests.blood`: uneven-size alignment, zero-fill and growth regression (host 143
  passed; `std/rt/buf_realloc_tests`, `str_tests`, `arena_tests`, `slab_tests` 107 passed).
- Verified on the Heltec V4: MeshBlood companion firmware at `--opt s` completes
  `CompanionNode.begin` and runs the role loop for about 20 s (19 1 Hz heartbeats in the
  committed capture) — `docs/evidence/m5-heap-alignment.log`, `docs/esp32s3-boot.md`.

## 0.0.13 — 2027-01-01 (M1 review 3 fixes: cold-boot log validation, smoke exit status, clean-build cold-boot records)

- `examples/esp32s3-coldboot-record/main/main.c`: a malformed stored log is zeroed before use
  (no out-of-bounds index from a stale `count`); README updated to the four-slot `cboot`/`log`
  format.
- `scripts/smoke.sh`: the host suite runs to a log, its real exit status is checked, and only
  failures in the two documented host-environment classes (clang cc gate, ASan runtime) are
  accepted.
- Rebuilt the cold-boot example from clean commit `72a87e027` (app `v0.0.28-1029-g72a87e027`)
  and re-ran two hand power cycles: POWERON records seq=6/7 in
  docs/evidence/coldboot-record-clean.log; the previous NVS log survived the app-only reflash.

## 0.0.12 — 2027-01-01 (M1 review 2 fixes: cold-boot record, complete heap example, regression record, smoke)

- new `examples/esp32s3-coldboot-record`: a complete ESP-IDF project whose shim records the reset
  reason, both Blood results, a completion marker and a CRC32 in NVS *after* the calls return
  (4-slot log, read back and compared). Two hand power cycles produced `seq=2/3 reset=1 (POWERON)
  sum(100)=5050 fact(10)=3628800 complete=0x600d0001 crc=ok` — docs/evidence/coldboot-record.log.
- `examples/esp32s3-heap-demo`: now a complete IDF project (C shim, CMake, README build steps).
- docs/regression-status.md: Phase F suite run recorded (133/94/39, identical to Phase D) with
  docs/evidence/regress-phase-f.log; docs/esp32s3-boot.md contradictory heap/trap bullets fixed.
- `scripts/smoke.sh`: clean-checkout smoke test (seed download, compiler build, Xtensa checks and
  tests, optional staticlib build).

## 0.0.11 — 2027-01-01 (trap/error-path evidence on the board)

- docs/esp32s3-boot.md: integer-overflow trap (`@overflow(trap)`) and `std.buf` bounds trap both
  reach LLVM's trap and ESP-IDF's IllegalInstruction panic with a backtrace; logs in
  docs/evidence/trap-overflow.log and trap-bounds.log.

## 0.0.10 — 2027-01-01 (Phase F: no Xtensa frame pointer — multi-word ABI fixed, heap works)

- compiler: Xtensa unit and freestanding-runtime attribute groups emit `"frame-pointer"="none"`;
  LLVM's Xtensa backend otherwise puts the frame pointer in `a7`, clobbering the sixth argument
  register and corrupting multi-word arguments/records (a 24-byte record returned garbage high
  words; `std.buf` trapped on its first allocation).
- verified on the Heltec V4: 24-byte record round-trip, `std.buf` push/one (`buf_push_len = 1`,
  `buf_one_len = 1`) and `blood_heap_sum(50) = 1225` built with `--opt 0` and a compiler-matched
  std store.
- docs/esp32s3-boot.md: Phase F section and heap evidence.

## 0.0.9 — 2027-01-01 (Xtensa multi-word ABI finding blocks the std heap)

- docs/esp32s3-boot.md: the first heap attempt's trap is root-caused to the Xtensa calling
  convention: a 24-byte record returned by value comes back with garbage high words (high half of
  `h.l` is a stack address), while direct `malloc`/`posix_memalign` calls and scalar/tuple returns
  work. `fastcc` stripping produced identical code, so it is not a fastcc issue.
- heap allocation marked blocked on that ABI finding.

## 0.0.8 — 2027-01-01 (cold power-on boot recorded; heap attempt noted)

- docs/esp32s3-boot.md: cold power-on boot evidence (ESP_RST_POWERON stored in NVS after a hand
  unplug/replug, printed on the next attach) with the evidence logs; device boot now verified in
  the support table.
- docs/esp32s3-boot.md: the first heap attempt (`std.buf`, `--opt 0`) is recorded: it links and
  flashes but panics on the first allocation through __blood_trap_arena_out_of_memory ->
  __blood_wasm_record_trap (IllegalInstruction).

## 0.0.6 — 2027-01-01 (M1 review corrections and recovery evidence)

- docs/recovery.md: fixed the restore command (`write_flash 0x0 board-backup.bin`, no length
  argument), added explicit `--port` device selection, board identity, backup integrity record and
  the recorded restore/verify validation.
- docs/esp32s3-boot.md: states reset-boot-only evidence, that the loops were constant-folded
  (scalar returns only), and what has not been shown yet; seed sha256 labelled as the release
  archive hash.
- docs/platform-support.md: device boot is not yet verified under the cold-boot evidence rule.
- New docs/regression-status.md, docs/evidence/device-identity.log, link-map-rf-check.log,
  backup-restore.log; `.github/workflows/host-checks.yml` (seed download + Xtensa checks).
- README/UPSTREAM consume statements reconciled with the MeshBlood pin.

## 0.0.7 — 2027-01-01 (Phase D: non-trivial ESP32 exports link and run on the board)

- compiler: freestanding Xtensa IR lowers `thread_local` runtime globals to plain globals and
  `@llvm.threadlocal.address.p0` calls to `getelementptr` (`lower_untls_ir`), removing undefined
  `__blood_*@TPOFF` references from non-trivial `@export` wrappers.
- compiler: the Xtensa freestanding runtime skips the bundled mini-libc and static-arena heap, so
  `libblood.a` uses ESP-IDF's newlib/heap/pthread and no longer collides on `malloc`, `memcpy`,
  `printf`, `pthread_*`, etc.; `blood_alloc`/`blood_free` forward to that heap.
- compiler: Xtensa omits the `.blood_blame` section so ESP-IDF's linker script has no unplaced
  orphan section for checked-arithmetic exports.
- compiler: the closure/drop stack helpers in the shared runtime also use `internal` linkage
  instead of `private`, matching the Phase C change for freestanding emitters.
- tests: `llvm_xtensa_rt_tests` covers the platform-libc runtime and TLS lowering; four Phase C
  `@__blood_cloning = private` expectations now expect `internal`.- verified on the board (Heltec V4, USB-Serial/JTAG console after a chip reset): `blood_sum(100) =
  5050` and `blood_fact(10) = 3628800` from runtime arguments and loops, three periodic timer ticks
  (`blood_tick_scale = 8/15/22`), then `esp_restart()` and the clean second boot.

## 0.0.5 — 2027-01-01 (Phase A–C: esp32s3 target and first boot)

- compiler: new `esp32s3` target (`LlvmTarget.XtensaEsp32S3`, CLI spelling `esp32s3`, triple
  `xtensa-esp-unknown-elf`, datalayout `e-m:e-p:32:32-v1:8:8-i64:64-i128:128-n32`, default
  `-mcpu=esp32s3`), a 19th `TARGET_PROFILES` row, target-neutral arms across the compiler, a
  minimal 64 KiB `.bss` freestanding page source and tests.
- compiler: the freestanding runtime emits `internal` linkage instead of `private` (LLVM's Xtensa
  backend mis-prints `.L`-prefixed private symbols in literal-pool/TPOFF relocations);
  `cdylib_firewall` and `thread_exit_attach` are off for freestanding targets.
- [docs/esp32s3-boot.md](docs/esp32s3-boot.md) and `docs/evidence/`: three tiny Blood programs
  built as a static library with esp-clang 21.1.3, linked into an ESP-IDF v6.1.1 app, flashed and
  booted on a Heltec WiFi LoRa 32 V4, printing 42, 5050 and 3628800 over USB serial.
- `examples/esp32s3-idf-hello`: the minimal example project (C `app_main` shim calling the Blood
  export `blood_main`).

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
