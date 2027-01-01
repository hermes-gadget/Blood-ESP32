# Astra sign-off ledger

Independent review for Blood-ESP32 is recorded here. Reviews are requested through Hermes's
subagent delegation capability (`delegate_task`, option `astra`) against the exact revision under
review; self-review or a substitute model is never recorded as a sign-off.

| Gate | Scope | Revision(s) | Evidence inspected | Reviewer | Date (UTC) | Verdict | Blocking findings | Resolution |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| M1 (review 1) | M1 gate: compiler target, staticlib/IDF link, boot evidence, recovery/RF docs, MeshBlood pin | MeshBlood `608f72c`; Blood-ESP32 `1341627` | diffs, boot logs, link map, docs | Astra (`gpt-6.3-astra`) | 2027-01-01 | **FAIL** | B1 recovery command not executable; B2 no cold boot/timer/restart and constant-folded loops; B3 runtime/ABI unverified (heap not exercised, SysV64 borrowed); B4 reproducibility/regression evidence incomplete | docs fixes in 0.0.6; compiler fix (freestanding export wrappers/runtime) in progress; re-review pending |
| M1 (review 2) | M1 re-review after the review 1 fixes | MeshBlood `6f8fe74`; Blood-ESP32 `6cad219c3` | diffs, boot/heap/trap logs, docs | Astra (`gpt-6.3-astra`) | 2027-01-01 | **FAIL** | B2 cold-boot record stored only the reset reason before calling Blood, so the cold boot's own results were unproven; B4 short pin broke `tools/check_upstreams.py` (no 40-char match) and the regression record was the Phase D one; medium: heap example lacked its C shim/CMake project, docs bullets contradicted each other | cold-boot record example (results + marker + CRC after the calls, two POWERON boots), full 40-char pin + checker verified, docs reconciled, heap example completed, Phase F regression log, `scripts/smoke.sh`; re-review pending |
| M1 (review 3) | M1 re-review after the review 2 fixes | MeshBlood `13c645e`; Blood-ESP32 `6650640a` | diffs, cold-boot record logs, regression log, smoke script | Astra (`gpt-6.3-astra`) | 2027-01-01 | **PASS** | none blocking; medium: invalid stored log not reset before indexing, `smoke.sh` masked the suite exit status; low: coldboot README described the old single-record format, heap README linked the older log, firmware identified as `6cad219c3-dirty` | PASS for M1 toolchain feasibility only; review-3 fixes (log reset, smoke exit status, README links, clean-commit rebuild with POWERON records seq=6/7) in 0.0.13 |
| Release | Pinned Blood-ESP32 release consumed by MeshBlood | — | — | — | — | not yet requested | — | — |

Every request supplies the implementation revision, the pinned upstream Blood baseline, the actual
diffs, compiler test identifiers and raw output, object/link evidence and sanitized board logs.
The reviewer may ask the controller to run additional reproducible checks; it never compiles,
flashes or touches the board itself.
