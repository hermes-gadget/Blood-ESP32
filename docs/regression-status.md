# Native test record (Blood-ESP32)

Host: Linux x86_64 build VM, 2027-01-01. Commands run from the repository root with the seed
compiler `/home/ben/meshblood-work/toolchains/blood-0.0.29/blood`.

## Compiler bootstrap

    blood build --dev blood.drive.main -o /tmp/blood-phase-d

`ok: built blood.drive.main` (about 2 minutes). That binary is the Blood-ESP32 compiler used for
every `--target esp32s3` command in this repository.

## Test suites at Phase D (this commit)

    blood test compiler/llvm/llvm_wasm_rt_tests.blood compiler/llvm/llvm_xtensa_rt_tests.blood \
      compiler/llvm/llvm_unit_rt_tests.blood compiler/llvm/llvm_type_glue_tests.blood \
      compiler/llvm/freestanding_tests.blood compiler/llvm/llvm_p0_tls_cone_tests.blood \
      compiler/llvm/wasm_trap_latch_tests.blood

Result: `picked=133 executed=133 passed=94 failed=39 skipped=0 refused=0`.

All 39 failures are host-environment: 38 stop at `assert cc != ""` because `ir_judge_cc()` returns
`""` with host clang 18.1.3 (`LLVM >= 23` needed), and 1 fails to find the host ASan runtime
(`libclang_rt.asan_static-x86_64.a`). The four stale `@__blood_cloning = private` expectations and
the Xtensa tests were fixed in this change.

    blood test compiler/llvm/llvm_xtensa_rt_tests.blood
    ok listed=0 picked=5 executed=5 passed=5 failed=0

## Wasm regression

    blood build --target wasm32-unknown --emit ir -o /tmp/ir-wasm

still emits `target triple = "wasm32-unknown-unknown"` with the wasm datalayout (Phase A run).

## CI

`.github/workflows/host-checks.yml` downloads the pinned seed compiler, checks the Xtensa target
files and runs `llvm_xtensa_rt_tests.blood` on every push and pull request.

## Not yet available

- A clean-checkout smoke script that a fresh user can run end to end (see docs/esp32s3-boot.md and
  examples/esp32s3-idf-hello/README.md for the manual steps).
