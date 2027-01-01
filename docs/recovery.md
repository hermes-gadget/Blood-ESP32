# Recovery and lab board profile

The dedicated lab board is a Heltec WiFi LoRa 32 V4 (ESP32-S3 rev v0.2, 16 MB flash, 2 MB PSRAM,
USB hwids `303a:1001`, USB Serial/JTAG console at 115200).

## Before flashing

A full 16 MB read-back backup of the board's existing flash is taken with esptool and kept
privately (never committed). On the Pi host, esptool 5.7.0 (pip) is used because the distro 4.7.0
`--no-stub` reader fails past 2 MB:

```sh
esptool --chip esp32s3 --port /dev/ttyACM0 read_flash 0 0x1000000 board-backup.bin
```

## Restore the previous firmware

```sh
esptool --chip esp32s3 --port /dev/ttyACM0 write_flash 0 0x1000000 board-backup.bin
```

`write_flash` at 0 restores the bootloader, partition table and both app slots in one pass; the
hash is verified by esptool. Alternatively the upstream MeshCore `heltec_v4` environment can be
rebuilt from the pinned MeshCore source and flashed with the upstream instructions.

## Known-good Blood-ESP32 images

The three demo images in [esp32s3-boot.md](esp32s3-boot.md) (hello, sum, fact) are rebuilt from
`examples/esp32s3-idf-hello` with ESP-IDF v6.1.1 + esp-clang 21.1.3 and flashed with:

```sh
esptool --chip esp32s3 write_flash --flash-mode dio --flash-freq 80m --flash-size 16MB \
  0x0 bootloader.bin 0x8000 partition-table.bin 0x10000 blood_hello.bin
```

A failed boot leaves the ROM USB Serial/JTAG download mode reachable (hold BOOT, tap RESET, release
BOOT); the backup or any image above can then be written again.

## RF-disabled profile for the boot demos

The demo images contain no radio driver: the SX1262 (and the V4 RF front end) are never initialised,
no SPI transactions are issued to the radio, and no transmit/receive path exists in the linked
objects. `blood_main` is integer arithmetic only and `app_main` only calls it and prints the
result. RF interoperability is therefore impossible by construction for these images.

Requirement for later firmware (MeshBlood `docs/legacy-rf-test-policy.md`): RF is off at boot and
no transmission happens unless an allowlisted legacy profile is explicitly selected and verified.
That requirement is not implemented or validated yet; MeshBlood has no lab configuration yet.
