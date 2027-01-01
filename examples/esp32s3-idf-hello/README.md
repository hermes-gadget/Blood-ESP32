# esp32s3-idf-hello

A minimal ESP-IDF v6.1.1 application that links a Blood static library. `main/main.c` is the only C
code: `app_main` calls the Blood export `blood_main()` and prints its result. No application logic
lives in C.

## Build and run

```sh
# 1. Blood static library (from this directory; needs the Blood-ESP32 compiler and esp-clang)
BLOOD_CC="$ESP_CLANG/bin/clang" /path/to/blood build --target esp32s3 --emit staticlib -o main/libblood.a

# 2. ESP-IDF v6.1.1 application
. "$IDF_PATH/export.sh"
export IDF_TOOLCHAIN=clang
idf.py set-target esp32s3
idf.py build

# 3. Flash a Heltec WiFi LoRa 32 V4 (16 MB flash)
esptool --chip esp32s3 write_flash --flash-mode dio --flash-freq 80m --flash-size 16MB \
  0x0 build/bootloader/bootloader.bin \
  0x8000 build/partition_table/partition-table.bin \
  0x10000 build/blood_hello.bin

# 4. Read the console (115200 on the board's USB CDC port) after a reset
```

Expected line after a reset: `blood_main returned 42`.

See [docs/esp32s3-boot.md](../../docs/esp32s3-boot.md) for the recorded evidence, checksums and
toolchain pins.
