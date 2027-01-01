# Toolchain probes — measured results

This file records the actual measurements taken on the build host. Items not measured here are
labelled as unverified in [platform-support.md](platform-support.md).

## 2027-01-01 — esp-clang 22.1.4 has an Xtensa backend

**Receipt**

- Release: `espressif/llvm-project` `esp-22.1.4_20260825`
- Assets used: `clang-esp-22.1.4_20260825-x86_64-linux-gnu.tar.xz` (430,529,640 bytes),
  `libs-clang-esp-22.1.4_20260825-x86_64-linux-gnu.tar.xz` (81,024,152 bytes),
  `lld-esp-22.1.4_20260825-x86_64-linux-gnu.tar.xz` (21,489,940 bytes)
- All three verified against `clang-esp-22.1.4_20260825-checksum.sha256` (sha256 OK).
- Extracted tree: `esp-clang/` ≈ 3.0 GB, `esp-lld/` ≈ 82 MB (kept outside the repository).

**Results**

```
$ esp-clang/bin/clang --version
Espressif clang version 22.1.4 (https://github.com/espressif/llvm-project.git esp-22.1.4_20260825)

$ esp-clang/bin/llc --version   (Registered Targets)
    xtensa    - Xtensa 32

$ esp-clang/bin/clang --target=xtensa-esp-elf -mcpu=esp32s3 -S -emit-llvm -x c /dev/null -o -
target datalayout = "e-m:e-p:32:32-v1:8:8-i64:64-i128:128-n32"
target triple = "xtensa-esp-unknown-elf"

$ esp-clang/bin/clang --target=xtensa-esp32s3-elf -mcpu=esp32s3 -S -emit-llvm -x c /dev/null -o -
target datalayout = "e-m:e-p:32:32-v1:8:8-i64:64-i128:128-n32"
target triple = "xtensa-esp32s3-unknown-elf"

$ esp-clang/bin/clang --target=xtensa-esp32s3-elf -O2 -c t.c -o t.o
   (t.c: int add(int a, int b) { return a + b; })
clang: warning: no multilib found matching flags: --target=xtensa-esp32s3-unknown-elf -fexceptions -fno-pic -frtti [-Wmissing-multilib]

$ esp-clang/bin/llvm-objdump -d t.o ; file t.o
t.o: ELF 32-bit LSB relocatable, Tensilica Xtensa, version 1 (SYSV), not stripped
```

The same program emitted with `-O2 -S -emit-llvm` shows
`"target-features"="… +windowed …"` in the function attributes.

**Interpretation (measured, not assumed)**

- The Espressif LLVM/Clang fork at 22.1.4 accepts an Xtensa triple, emits the data layout
  `e-m:e-p:32:32-v1:8:8-i64:64-i128:128-n32` for every Xtensa triple spelling tried
  (`xtensa-esp-elf`, `xtensa-esp32s3-elf`, `xtensa-esp-unknown-elf`), and produces an
  `elf32-xtensa` object for ESP32-S3 code.
- `-mcpu=esp32s3` is accepted. The default target features include `+windowed`.
- Compiling C for xtensa prints a `-Wmissing-multilib` warning in this build (its multilib list
  shows riscv32 entries); the object is still produced.
- **Not yet verified**: linking an Xtensa image, accepting Blood's IR (`fastcc`, `{i64,i64}`
  returns, `thread_local`), `ld.lld` for Xtensa, and any on-device run.
