# esp32s3-idf-hello

A minimal ESP-IDF v6.1.1 application that links a Blood static library. `main/main.c` is the only C
code and is a platform shim: it calls the Blood exports `blood_sum(n)`, `blood_fact(n)` and
`blood_tick_scale(t)` with runtime arguments, runs a periodic `esp_timer` whose callback calls
`blood_tick_scale`, then calls `esp_restart()`. No arithmetic lives in C.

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
esptool --chip esp32s3 --port /dev/ttyACM0 write_flash --flash-mode dio --flash-freq 80m \
  --flash-size 16MB \
  0x0 build/bootloader/bootloader.bin \
  0x8000 build/partition_table/partition-table.bin \
  0x10000 build/blood_hello.bin

# 4. Read the console (115200 on the board's USB-Serial/JTAG port) after a reset
```

Expected console output after a reset (first boot):

```
blood_sum(100) = 5050
blood_fact(10) = 3628800
timer tick 1: blood_tick_scale = 8
timer tick 2: blood_tick_scale = 15
timer tick 3: blood_tick_scale = 22
restarting via esp_restart()
```

and, on the boot that follows the restart: `second boot after restart: staying up`.

See [docs/esp32s3-boot.md](../../docs/esp32s3-boot.md) for the recorded evidence, checksums,
compiler changes and toolchain pins.
