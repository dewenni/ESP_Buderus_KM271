# v6.2.0

The WebUI now shows up to six hours of heating activity, updates the system and KM271 logs live, and fills in W5500 Ethernet pins through board presets.

## Six-hour operating history

The new **History** page plots temperatures and shows when the burner, pumps and hot-water priority were active. Choose a one-hour or six-hour view and inspect readings and operating states at the same time using the mouse, touch or arrow keys. Dashed segments in the activity tracks identify unknown states.

The ESP records one sample per minute in RAM, even with the browser closed. A restart clears the recorded history.

![WebUI operating history showing temperature curves and burner and pump activity](https://raw.githubusercontent.com/dewenni/ESP_Buderus_KM271/v6.2.0/Doc/webui_history.png)

[English user guide](https://github.com/dewenni/ESP_Buderus_KM271/blob/v6.2.0/README.md#dashboard) · [Deutsche Anleitung mit Screenshot](https://github.com/dewenni/ESP_Buderus_KM271/blob/v6.2.0/README_DE.md#dashboard)

## Live logger and hardware setup

- **Live system and KM271 logs.** The logger fetches new entries while the page is open and preserves the scroll position while you read older entries. EspWebUI v0.0.17 provides the shared logger UI.
- **W5500 presets for KM271-WiFi.** The ESP32 preset for boards 0.0.6–1.x and the ESP32-S3 preset for board 2.0 fill in the W5500 pin assignments. Apply the preset explicitly, then enable Ethernet separately if needed. The [hardware guide](https://github.com/dewenni/ESP_Buderus_KM271/blob/v6.2.0/Doc/hardware.md#optional-ethernet-module-w5500) covers reset wiring and the optional level shifter.

## Fixes and refinements

- Keeps fragmented system log messages together and reduces repeated Wi-Fi reconnect messages. The Ethernet IP log entry no longer adds a blank line.
- Home Assistant discovery templates for restart reason, heap and flash handle messages with missing fields. ([#203](https://github.com/dewenni/ESP_Buderus_KM271/issues/203))
- **GitHub version checks** now read release metadata directly from the HTTP response with ESP_Git_OTA v0.0.4. This reduces memory use and reports transfer and JSON parsing errors separately. ([#205](https://github.com/dewenni/ESP_Buderus_KM271/issues/205))
- The configuration import status has its own space beside the controls. Connection rows have a consistent order in the system view.
- Builds for ESP32 and ESP32-S3 use Arduino-ESP32 4.0.0 and ESP-IDF 6.1.1, with EspStrUtil v1.1.1, MycilaDS18 5.3.0 and ESPTelnet 2.3.0.

## Upgrade notes

- **WebUI login defaults to off for a fresh configuration.** Existing explicit settings are read from the saved configuration. You can enable the login under **Settings → Access & maintenance**. Setup mode still requires its own login.
- This release includes the [v6.1.1 weekly timer fix](https://github.com/dewenni/ESP_Buderus_KM271/releases/tag/v6.1.1). If an existing custom program has out-of-order switching points, re-save an existing heating period in each affected circuit to reorder the stored program.
