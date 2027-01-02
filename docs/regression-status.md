# Native test record (Blood-ESP32)

Host: Linux x86_64 build VM, 2027-01-01. Commands run from the repository root with the seed
compiler `/home/ben/meshblood-work/toolchains/blood-0.0.29/blood`.

## Compiler bootstrap

    blood build --dev blood.drive.main -o /tmp/blood-phase-d

`ok: built blood.drive.main` (about 2 minutes). That binary is the Blood-ESP32 compiler used for
every `--target esp32s3` command in this repository. The compiler was rebuilt the same way at
`6cad219c3` for the cold-boot record run (`/tmp/blood-cb`).

## Test suites at Phase F (compiler `5466e3cf6`..`6cad219c3`)

    blood test compiler/llvm/llvm_wasm_rt_tests.blood compiler/llvm/llvm_xtensa_rt_tests.blood \
      compiler/llvm/llvm_unit_rt_tests.blood compiler/llvm/llvm_type_glue_tests.blood \
      compiler/llvm/freestanding_tests.blood compiler/llvm/llvm_p0_tls_cone_tests.blood \
      compiler/llvm/wasm_trap_latch_tests.blood

Result: `picked=133 executed=133 passed=94 failed=39 skipped=0 refused=0` — the same totals and
the same 39 failing titles as the Phase D run (`cmp` of the two logs is byte-identical). Full
output: [docs/evidence/regress-phase-f.log](evidence/regress-phase-f.log).

All 39 failures are host-environment, by failure line:

- 38 stop at `assert cc != ""` because `ir_judge_cc()` returns `""` on host clang 18.1.3
  (`LLVM >= 23` needed);
- 1 cannot find the host's `libclang_rt.asan-x86_64.a` (the LLVM 18 tree has no ASan static
  runtime).

None of the 39 touches the Xtensa path; `llvm_xtensa_rt_tests.blood` alone is 5/5:

    blood test compiler/llvm/llvm_xtensa_rt_tests.blood
    ok listed=0 picked=5 executed=5 passed=5 failed=0

## Wasm regression

    blood build --target wasm32-unknown --emit ir -o /tmp/ir-wasm

still emits `target triple = "wasm32-unknown-unknown"` with the wasm datalayout (Phase A run).

## std/rt allocator tests (heap-alignment fix)

Run with the Blood-ESP32 compiler built from `xtensa-heap-alignment` (`/tmp/blood-m5h`):

    BLOOD_STD_STORE=/tmp/stdstore-m5h /tmp/blood-m5h test std/rt/buf_tests.blood
    BLOOD_STD_STORE=/tmp/stdstore-m5h /tmp/blood-m5h test std/rt/buf_realloc_tests.blood \
      std/rt/str_tests.blood std/rt/arena_tests.blood std/rt/slab_tests.blood

Result: `ok picked=143 executed=129 passed=143 failed=0 cached=14` and
`ok picked=107 executed=97 passed=107 failed=0 cached=10`. The same two commands run with the
pinned 0.0.29 seed compiler give 143 and 107 passed, and are now part of `scripts/smoke.sh`
and `.github/workflows/host-checks.yml`. The new alignment test runs the host (target_os tag 0)
path; the tag-3 branch is covered by the board evidence in
[docs/esp32s3-boot.md](esp32s3-boot.md#heap-alignment-on-esp-idf-m5-companion-firmware).

## CI

`.github/workflows/host-checks.yml` downloads the pinned seed compiler, checks the Xtensa target
files, runs `llvm_xtensa_rt_tests.blood` and the two std/rt allocator suites on every push and
pull request.

## Clean-checkout smoke test

`scripts/smoke.sh` (from a clean checkout): downloads the pinned 0.0.29 seed, builds the
Blood-ESP32 compiler, checks the Xtensa target files, runs the Xtensa runtime tests, the std/rt
allocator suites (143 + 107 passed) and the 7-file host suite, and — with `BLOOD_CC` set — builds
the `examples/esp32s3-idf-hello` static library. Writes only under `$TMPDIR/blood-smoke`.

## Xtensa Movemask fix (issue #17)

Compiler `/tmp/blood-m5h3` (built from `1c8f0842b` + the Movemask fix) with its own
`/tmp/stdstore-m5h3`:

    blood test compiler/llvm/llvm_simd_movemask_tests.blood -k Xtensa
    ok picked=1 executed=1 passed=1
    blood test compiler/llvm/llvm_xtensa_rt_tests.blood
    ok picked=5 executed=5 passed=5
    blood test compiler/llvm/llvm_wasm_rt_tests.blood compiler/llvm/llvm_xtensa_rt_tests.blood \
      compiler/llvm/llvm_unit_rt_tests.blood compiler/llvm/llvm_type_glue_tests.blood \
      compiler/llvm/freestanding_tests.blood compiler/llvm/llvm_p0_tls_cone_tests.blood \
      compiler/llvm/wasm_trap_latch_tests.blood
    listed=0 picked=133 executed=128 passed=94 failed=39 skipped=0 refused=0 cached=5

The 39 failures are the same host-environment ones listed above. Device proof and the
MeshBlood re-run are in [docs/evidence/m5-xtensa-movemask.log](evidence/m5-xtensa-movemask.log).
