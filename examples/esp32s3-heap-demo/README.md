# esp32s3-heap-demo

A complete ESP-IDF v6.1.1 application whose Blood half allocates on the ESP-IDF heap:
`main.blood` builds a `std.buf<i32>`, pushes 50 values (so the buffer grows several times), sums
them and returns the total; `main/main.c` is a platform shim that calls `blood_heap_sum(50)` and
prints the result (`1225`).

## Build and run

This program uses `std`, so it needs a compiler-matched std store (a sealed K2 sysroot) and, on
`esp32s3` at present, `--opt 0` (higher optimisation crashes esp-clang 21.1.3 in PEI on
`blood$std.rt.slab_free`):

```sh
# 1. Seal the std store once, from a Blood-ESP32 checkout (about a minute; PATH must not have
#    the ESP-IDF toolchain first, or the host link picks the wrong clang)
blood build --std-store /path/to/stdstore

# 2. Blood static library (from this directory)
BLOOD_STD_STORE=/path/to/stdstore BLOOD_CC="$ESP_CLANG/bin/clang" \
  blood build --opt 0 --target esp32s3 --emit staticlib -o main/libblood.a

# 3. ESP-IDF application
. "$IDF_PATH/export.sh"
export IDF_TOOLCHAIN=clang
idf.py set-target esp32s3
idf.py build

# 4. Flash a Heltec WiFi LoRa 32 V4 (16 MB flash)
esptool --chip esp32s3 --port /dev/ttyACM0 write_flash --flash-mode dio --flash-freq 80m \
  --flash-size 16MB 0x0 build/bootloader/bootloader.bin \
  0x8000 build/partition_table/partition-table.bin 0x10000 build/blood_heap_demo.bin
```

Expected console line: `blood_heap_sum(50) = 1225`.

Recorded evidence: [docs/esp32s3-boot.md](../../docs/esp32s3-boot.md) (`Phase F` and the heap
notes; logs in `docs/evidence/heap-demo-example.log` for this project build and
`docs/evidence/heap-demo.log` for the earlier probe).
