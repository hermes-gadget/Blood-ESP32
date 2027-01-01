# Recovery and lab board profile

The dedicated lab board is a Heltec WiFi LoRa 32 V4 attached by USB to the Raspberry Pi
(USB-Serial/JTAG interface, `/dev/ttyACM0`). Select the port by device identity, never the first
tty: `/dev/serial/by-id/usb-Espressif_USB_JTAG_serial_debug_unit_<board MAC>-if00`.

## Board identity (measured 2027-01-01)

| Field | Value |
| --- | --- |
| Chip | ESP32-S3 (QFN56), revision v0.2 |
| Flash | 16 MB, quad (set in eFuse), JEDEC id `68 4018` |
| PSRAM | 2 MB embedded (`AP_3v3`) |
| USB | native USB-Serial/JTAG, vid:pid `303a:1001` |
| MAC | read and kept private (redacted) |
| Stock firmware found in the backup | MeshCore v1.19.0 (`v1.19.0-a292187`, ESP-IDF v4.4.7), board string "Heltec V4.3 OLED" |

The silkscreen revision and the RF front-end variant were not inspected by hand; the stock
firmware's "V4.3 OLED" string is a software identity, not a hardware read. The demo images never
initialise the radio, so no RF behaviour depends on that variant. Log:
[docs/evidence/device-identity.log](evidence/device-identity.log).

## Backup (taken before the first flash)

A full 16 MB flash read with **esptool 5.7.0 (pip)**; the distro esptool 4.7.0 `--no-stub` reader
fails after about 2 MB with `Failed to read flash block (result was 01090000: CRC or checksum was
invalid)`:

```sh
esptool --chip esp32s3 --port /dev/ttyACM0 read_flash 0 0x1000000 board-backup.bin
```

The backup is kept privately and is not part of the repository. Integrity record:

- size 16,777,216 bytes; sha256 `ba81c5de690870019e709166adf16fc66f722f05a5e05cd8491ec8fdfea827cb`
- ESP32-S3 image magic `e9` at `0x0` (bootloader) and at `0x10000` (app); partition-table magic at
  `0x8000`
- partition table: nvs `0x9000` 20K, otadata `0xe000` 8K, app0 `0x10000` 6400K, app1 `0x650000`
  6400K, spiffs `0xc90000` 3456K, coredump `0xff0000` 64K

## Restore the previous firmware

`write_flash` takes address/file pairs. A full-flash dump is one file at address 0 — there is no
length argument:

```sh
esptool --chip esp32s3 --port /dev/ttyACM0 write_flash 0x0 board-backup.bin
```

To restore without letting the chip run the restored image, pass `--after no-reset` before the
verb, then verify the flash contents against the backup:

```sh
esptool --chip esp32s3 --port /dev/ttyACM0 --after no-reset write_flash 0x0 board-backup.bin
esptool --chip esp32s3 --port /dev/ttyACM0 --after no-reset verify_flash 0x0 board-backup.bin
```

**Recovery validation, 2027-01-01.** The backup was written to flash (`Wrote 16777216 bytes ...
Hash of data verified.`) and verified with `verify_flash` (`Verification successful (digest
matched).`), then the demo image was written back and booted. The restored stock firmware was not
booted during this validation because that image may advertise over the air on boot; only its
flash contents were verified. Log:
[docs/evidence/backup-restore.log](evidence/backup-restore.log).

## Known-good Blood-ESP32 demo image

```sh
esptool --chip esp32s3 --port /dev/ttyACM0 write_flash --flash-mode dio --flash-freq 80m \
  --flash-size 16MB 0x0 bootloader.bin 0x8000 partition-table.bin 0x10000 blood_hello.bin
```

If an image fails to start, the ROM USB-Serial/JTAG loader is always reachable (hold BOOT, tap
RESET, release BOOT); the backup or any demo image can then be written again.

## RF-disabled profile for the boot demos

The demo images contain no radio driver: the link map has no SX126x driver symbol and no
transmit/receive path ([docs/evidence/link-map-rf-check.log](evidence/link-map-rf-check.log));
`app_main` only calls the Blood exports and prints. RF is therefore not exercised by construction
for these images.

Requirement for later firmware (MeshBlood `docs/legacy-rf-test-policy.md`): RF stays off at boot
and no transmission happens unless an allowlisted legacy profile is explicitly selected and
verified. That requirement is not implemented or validated yet; MeshBlood has no lab
configuration yet.
