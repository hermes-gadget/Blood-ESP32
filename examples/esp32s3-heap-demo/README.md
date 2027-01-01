# esp32s3-heap-demo

A tiny Blood program that allocates a `std.buf<i32>` on the ESP-IDF heap (`push` may grow the
buffer several times), sums it and returns the total. The C shim is the same `app_main` pattern as
`examples/esp32s3-idf-hello`: it calls `blood_heap_sum(50)` and prints the result (`1225`).

## Build

This program uses `std`, so it needs a compiler-matched std store (a sealed K2 sysroot) and, on
`esp32s3` at present, `--opt 0` (higher optimisation crashes esp-clang 21.1.3 in PEI on
`blood$std.rt.slab_free`):

```sh
# 1. Seal the std store once, from a Blood-ESP32 checkout (about a minute)
blood build --std-store /path/to/stdstore

# 2. Static library
BLOOD_STD_STORE=/path/to/stdstore BLOOD_CC="$ESP_CLANG/bin/clang" \
  blood build --opt 0 --target esp32s3 --emit staticlib -o main/libblood.a

# 3. Link, flash and read the console as in examples/esp32s3-idf-hello/README.md
```

Expected console line: `blood_heap_sum(50) = 1225`.

Recorded evidence: [docs/esp32s3-boot.md](../../docs/esp32s3-boot.md) (`Phase F` and the heap
notes).
