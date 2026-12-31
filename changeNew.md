# v6.2.1

This patch frees about **88 KiB of flash** on both ESP32 and ESP32-S3. The classic 4 MiB ESP32 has **more than 128 KiB of headroom** in its standard OTA slot.

## Changes

- GitHub OTA uses Espressif’s compact CA bundle. HTTPS still verifies the server certificate and hostname.
- Official builds include the W5500 driver for SPI Ethernet. Builds for custom hardware using DM9051 or KSZ8851SNL can enable their driver in PlatformIO.
- Shared firmware text tables are stored once. The release workflow checks the exact OTA image size and warns when the slot has less than 128 KiB to spare.

## Upgrade

Use the OTA image for your chip in the WebUI. This patch fits the existing 1,920 KiB OTA slots. [OTA update instructions](https://github.com/dewenni/ESP_Buderus_KM271/blob/v6.2.0/README.md#ota-updates) · [Deutsche Anleitung](https://github.com/dewenni/ESP_Buderus_KM271/blob/v6.2.0/README_DE.md#ota-updates)

<!-- Draft for the next version. Replace the previous release notes when tagging.
# Unreleased

## External alarm input

Monitor a digital alarm contact independently of the oil counter and Logamatic. Configure the GPIO, polarity, debounce time and name under **Settings → Device**. Active alarms appear on the dashboard and the **Alarms** page, including alarms already present at startup. Retained MQTT state, Home Assistant discovery and optional Pushover notifications cover alarm and all-clear transitions. The input is disabled by default. [Discussion #212](https://github.com/dewenni/ESP_Buderus_KM271/discussions/212)

![External alarm and Logamatic messages](https://raw.githubusercontent.com/dewenni/ESP_Buderus_KM271/main/Doc/weubui_alarm-en.png)

## Heating circuits

- Compare the estimated heating curve with a local draft before sending changes. Choose an outside temperature and a desired flow to get a suggested design temperature.
- Inspect the three controller points alongside target and actual flow under **Operating values**. Choose automatic or fixed summer/winter operation under **Settings**.

## KM271 diagnostics

Check the Logamatic connection and traffic counters alongside live messages. Each browser can follow its own log. Pause and sort the system and KM271 logs independently. Both buffers still hold 150 lines each. The combined alarm and information mode now includes active alarms.

![KM271 diagnostics](https://raw.githubusercontent.com/dewenni/ESP_Buderus_KM271/main/Doc/weubui_logger_km271-en.png)

## Maintenance and updates

- Open crash reports under **Diagnostics**. **Maintenance** groups local and GitHub updates, configuration backups and a confirmed ESP restart.
- Active tabs use a straight amber underline. Both update methods show amber progress bars.
- Interrupted browser uploads time out after 60 seconds without flash progress. Repeated error callbacks now preserve the first error and restore an active watchdog only once.
- Existing configurations keep their KM271 recording mode and sort order. Changing system severity leaves the KM271 log intact.
-->
