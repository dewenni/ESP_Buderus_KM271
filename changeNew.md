# v5.5.905

## what's new

Adds WebUI and MQTT control for the fixed GPIO outputs IO32/IO33, with the
output state preserved across reboots.

## changelog

- [NEW] GPIO IO32/IO33 control on the WebUI Control page and status on the Dashboard
- [NEW] MQTT setvalue command topics and status topics for GPIO IO32/IO33
- [NEW] Store the GPIO output state in NVS (committed on change) so it survives reboot/power loss
- [NEW] Active-low relay drive: logical ON drives the output pin LOW
- [UPDATE] Pin EspWebUI to a build-compatible commit

---

# v5.4.1

## what's new

this is a minor bugfix version.

## changelog

- [UPDATE]  ESP32Async/ESPAsyncWebServer @ 3.7.6
- [UPDATE]  update ArduinoJSON @ 7.4.1
- [UPDATE]  dewenni/EspWebUI @ 0.0.6
- [BUGFIX]  Recalculate the virtual oil meter value when any dependent parameter changes (#147).
- [BUGFIX]  Ensure system info is sent regardless of Logamatic initialization (#152)
- [IMPROVE] Add FAQ section to README and reference it in the issue template
- [IMPROVE] Preserve hardware oil meter value across restarts
- [IMPROVE] Automatically refresh Logger when the Logger Page is opened
- [IMPROVE] Colorize logger messages depending on log level
