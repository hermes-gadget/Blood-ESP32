# Astra sign-off ledger

Independent review for Blood-ESP32 is recorded here. Reviews are requested through Hermes's
subagent delegation capability (`delegate_task`, option `astra`) against the exact revision under
review; self-review or a substitute model is never recorded as a sign-off.

| Gate | Scope | Revision(s) | Evidence inspected | Reviewer | Date (UTC) | Verdict | Blocking findings | Resolution |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| M1 (review 1) | M1 gate: compiler target, staticlib/IDF link, boot evidence, recovery/RF docs, MeshBlood pin | MeshBlood `608f72c`; Blood-ESP32 `1341627` | diffs, boot logs, link map, docs | Astra (`gpt-6.3-astra`) | 2027-01-01 | **FAIL** | B1 recovery command not executable; B2 no cold boot/timer/restart and constant-folded loops; B3 runtime/ABI unverified (heap not exercised, SysV64 borrowed); B4 reproducibility/regression evidence incomplete | docs fixes in 0.0.6; compiler fix (freestanding export wrappers/runtime) in progress; re-review pending |
| Release | Pinned Blood-ESP32 release consumed by MeshBlood | — | — | — | — | not yet requested | — | — |

Every request supplies the implementation revision, the pinned upstream Blood baseline, the actual
diffs, compiler test identifiers and raw output, object/link evidence and sanitized board logs.
The reviewer may ask the controller to run additional reproducible checks; it never compiles,
flashes or touches the board itself.
