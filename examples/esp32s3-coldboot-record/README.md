# esp32s3-coldboot-record

An ESP-IDF v6.1.1 application that proves what a **cold power-on boot** computed. The Blood
library (`main.blood`: `blood_cb_sum`, `blood_cb_fact`) does the arithmetic; `main/main.c` is a
platform shim only.

Every boot the shim:

1. prints `this boot reset reason` and the previous NVS record (magic, sequence number, reset
   reason, both inputs and results, completion marker and CRC32 — all validated before it is
   printed as valid),
2. calls `blood_cb_sum(100)` and `blood_cb_fact(10)` with runtime arguments,
3. **after both calls return** writes a new record to NVS (`cboot`/`rec`): sequence number,
   `esp_reset_reason()`, the inputs and results, the completion marker `0x600D0001` and a CRC32,
   commits it, reads it back and compares it byte for byte (`written=ok readback=ok`).

Because the record is written only after the calls return, a POWERON boot leaves proof of the
computed values in NVS, and the next attach prints it:

```
this boot reset reason: 11 (USB)
prev boot: seq=2 reset=1 (POWERON) sum(100)=5050 fact(10)=3628800 complete=0x600d0001 crc=ok
blood_cb_sum(100) = 5050
blood_cb_fact(10) = 3628800
record: seq=3 reset=USB complete=0x600d0001 written=ok readback=ok
```

## Build and run

```sh
# 1. Blood static library (needs the Blood-ESP32 compiler and esp-clang)
BLOOD_CC="$ESP_CLANG/bin/clang" /path/to/blood build --target esp32s3 --emit staticlib -o main/libblood.a

# 2. ESP-IDF v6.1.1 application
. "$IDF_PATH/export.sh"
export IDF_TOOLCHAIN=clang
idf.py set-target esp32s3
idf.py build

# 3. Flash
esptool --chip esp32s3 --port /dev/ttyACM0 write_flash --flash-mode dio --flash-freq 80m \
  --flash-size 16MB 0x0 build/bootloader/bootloader.bin 0x8000 build/partition_table/partition-table.bin \
  0x10000 build/blood_coldboot.bin

# 4. Power-cycle the board by hand (USB unplug/replug), wait a few seconds, then read the
#    console at 115200 on the board's USB-Serial/JTAG port; the previous record shows what the
#    cold boot computed.
```

See [docs/esp32s3-boot.md](../../docs/esp32s3-boot.md) (`Cold power-on boot`) for the recorded
evidence and checksums.
