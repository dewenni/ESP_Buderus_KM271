# v6.2.1

This patch frees about **88 KiB of flash** on both ESP32 and ESP32-S3. The classic 4 MiB ESP32 has **more than 128 KiB of headroom** in its standard OTA slot.

## Changes

- GitHub OTA uses Espressif’s compact CA bundle. HTTPS still verifies the server certificate and hostname.
- Official builds include the W5500 driver for SPI Ethernet. Builds for custom hardware using DM9051 or KSZ8851SNL can enable their driver in PlatformIO.
- Shared firmware text tables are stored once. The release workflow checks the exact OTA image size and warns when the slot has less than 128 KiB to spare.

## Upgrade

Use the OTA image for your chip in the WebUI. This patch fits the existing 1,920 KiB OTA slots. [OTA update instructions](https://github.com/dewenni/ESP_Buderus_KM271/blob/v6.2.0/README.md#ota-updates) · [Deutsche Anleitung](https://github.com/dewenni/ESP_Buderus_KM271/blob/v6.2.0/README_DE.md#ota-updates)
