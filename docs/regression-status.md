# Native test record (Blood-ESP32)

Host: Linux x86_64 build VM, 2027-01-01. Commands run from the repository root with the seed
compiler `/home/ben/meshblood-work/toolchains/blood-0.0.29/blood`.

## Compiler bootstrap

    blood build --dev blood.drive.main -o /tmp/blood-phase-c

`ok: built blood.drive.main` (about 2 minutes). That binary is the Blood-ESP32 compiler used for
every `--target esp32s3` command in this repository.

## Test suites at Phase C (`04de073`)

    blood test compiler/llvm/llvm_wasm_rt_tests.blood compiler/llvm/llvm_xtensa_rt_tests.blood \
      compiler/llvm/llvm_unit_rt_tests.blood compiler/llvm/llvm_type_glue_tests.blood \
      compiler/llvm/freestanding_tests.blood compiler/llvm/llvm_p0_tls_cone_tests.blood \
      compiler/llvm/wasm_trap_latch_tests.blood

Result: `picked=131 executed=131 passed=88 failed=43 skipped=0 refused=0`.

The 43 failures fall into two classes, both in test expectations:

- 39 tests stop at `assert cc != ""` after `ir_judge_cc()` returns `""`: this host has clang 18.1.3
  and the helper needs LLVM >= 23. Environment-only, unrelated to the port.
- 4 tests still expect the Phase-C-renamed linkage: `@__blood_cloning = private ...` should now be
  `internal` (`llvm_unit_rt_tests.blood:26`, `llvm_type_glue_tests.blood:100` and `:2063`,
  `llvm_wasm_rt_tests.blood:1670`). Fixed in the next compiler change.

    blood test compiler/llvm/llvm_xtensa_rt_tests.blood
    ok listed=0 picked=3 executed=3 passed=3 failed=0

## Wasm regression

    blood build --target wasm32-unknown --emit ir -o /tmp/ir-wasm

still emits `target triple = "wasm32-unknown-unknown"` with the wasm datalayout (Phase A run).

## Not yet available

- A CI workflow for this fork.
- A clean-checkout smoke script that a fresh user can run end to end (see docs/esp32s3-boot.md and
  examples/esp32s3-idf-hello/README.md for the manual steps).
