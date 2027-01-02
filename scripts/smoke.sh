#!/bin/sh
# Clean-checkout smoke test for Blood-ESP32 (Linux x86_64).
#
#   scripts/smoke.sh            # downloads the pinned seed compiler, builds the fork,
#                               # checks the Xtensa files, runs the Xtensa runtime tests,
#                               # the std/rt allocator tests and the 7-file host suite
#                               # (prints the pass/fail line)
#   BLOOD_CC=/path/to/esp-clang/bin/clang scripts/smoke.sh
#                               # ... and also builds examples/esp32s3-idf-hello's staticlib
#
# Needs: network access to the GitHub release, python3 (for nothing here), ~2 GB free RAM,
# about 5 minutes. It never touches the network beyond that download and writes only under
# $TMPDIR (default /tmp/blood-smoke).
set -eu

SEED_URL="https://github.com/anomalyco/blood/releases/download/v0.0.29/blood-0.0.29-linux-x86_64.tar.gz"
SEED_SHA256="9b79537d6096747979ea1d63d92a14aacd4a041ab8e1b4c6e8e74329ab421083"

WORK="${TMPDIR:-/tmp}/blood-smoke"
mkdir -p "$WORK"

if [ ! -x "$WORK/seed/blood" ]; then
    echo "== seed compiler (blood 0.0.29 release archive)"
    curl -fsSL -o "$WORK/seed.tar.gz" "$SEED_URL"
    echo "$SEED_SHA256  $WORK/seed.tar.gz" | sha256sum -c -
    mkdir -p "$WORK/seed"
    tar -xzf "$WORK/seed.tar.gz" -C "$WORK/seed"
fi
SEED="$WORK/seed/blood"
"$SEED" --version

echo "== build the Blood-ESP32 compiler"
"$SEED" build --dev blood.drive.main -o "$WORK/blood-esp32"

echo "== check the Xtensa target files"
"$WORK/blood-esp32" check compiler/codegen/target_profile.blood compiler/llvm/runtime/xtensa.blood \
    compiler/llvm/runtime/freestanding.blood compiler/llvm/llvm_unit_rt.blood

echo "== Xtensa runtime tests"
"$WORK/blood-esp32" test compiler/llvm/llvm_xtensa_rt_tests.blood

echo "== std/rt heap alignment and allocator tests"
"$WORK/blood-esp32" test std/rt/buf_tests.blood
"$WORK/blood-esp32" test std/rt/buf_realloc_tests.blood std/rt/str_tests.blood std/rt/arena_tests.blood std/rt/slab_tests.blood

echo "== host regression suite (documented host/env baseline: 94 passed, 39 failed)"
SUITE_LOG="$WORK/host-suite.log"
set +e
"$WORK/blood-esp32" test compiler/llvm/llvm_wasm_rt_tests.blood compiler/llvm/llvm_xtensa_rt_tests.blood \
    compiler/llvm/llvm_unit_rt_tests.blood compiler/llvm/llvm_type_glue_tests.blood \
    compiler/llvm/freestanding_tests.blood compiler/llvm/llvm_p0_tls_cone_tests.blood \
    compiler/llvm/wasm_trap_latch_tests.blood > "$SUITE_LOG" 2>&1
SUITE_RC=$?
set -e
tail -1 "$SUITE_LOG"
SUITE_SUMMARY=$(tail -1 "$SUITE_LOG")
if [ "$SUITE_RC" -ne 0 ]; then
    PASSED=$(printf '%s\n' "$SUITE_SUMMARY" | sed -n 's/.*passed=\([0-9][0-9]*\).*/\1/p')
    FAILED=$(printf '%s\n' "$SUITE_SUMMARY" | sed -n 's/.*failed=\([0-9][0-9]*\).*/\1/p')
    # The only accepted failures are the two host-environment classes documented in
    # docs/regression-status.md: a missing clang ("" == "" cc gate) and the missing ASan runtime.
    HOSTENV=$(awk '/^  fail cases=/{getline nxt; print nxt}' "$SUITE_LOG" | grep -c -E '^"" == ""$|libclang_rt\.asan' || true)
    if [ -z "$PASSED" ] || [ -z "$FAILED" ] || [ "$PASSED" -lt 94 ] || [ "$FAILED" -gt 39 ] || [ "$HOSTENV" -lt "$FAILED" ]; then
        echo "smoke: host suite regressed (rc=$SUITE_RC; $SUITE_SUMMARY)" >&2
        exit 1
    fi
    echo "smoke: $FAILED failure(s), all host-environment (clang cc gate / ASan runtime); rc=$SUITE_RC expected on this host"
fi

if [ -n "${BLOOD_CC:-}" ]; then
    echo "== staticlib for examples/esp32s3-idf-hello (BLOOD_CC=$BLOOD_CC)"
    ( cd examples/esp32s3-idf-hello && BLOOD_CC="$BLOOD_CC" "$WORK/blood-esp32" build \
        --target esp32s3 --emit staticlib -o "$WORK/libblood.a" )
    ls -l "$WORK/libblood.a"
fi

echo "SMOKE OK"
