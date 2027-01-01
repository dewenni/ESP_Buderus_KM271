# v6.3.0

## Deutsch

In v6.3.0 kannst du die Heizkennlinie vor dem Übernehmen prüfen, einen externen Alarmkontakt überwachen und im KM271-Log nach Messwerten oder Registern filtern.

- **Heizkreise** Die [Einstellungen für HK1 und HK2](https://github.com/dewenni/ESP_Buderus_KM271/blob/v6.3.0/Doc/weubui_hc1.png) gruppieren Raumtemperaturen, Heizkennlinie und Grenzwerte. Gib an, welchen Vorlauf du bei einer bestimmten Außentemperatur möchtest. Die WebUI schlägt dafür eine Auslegungstemperatur vor. Unter [Betriebswerte](https://github.com/dewenni/ESP_Buderus_KM271/blob/v6.3.0/Doc/weubui_hc_values.png) siehst du die drei Reglerpunkte, Vorlauf-Soll und -Ist sowie Tag-, Nacht- oder Ferienbetrieb.
- **Neue Seitenstruktur** Die Seite **Diagnose** bündelt Systemlog, KM271-Diagnose und Absturzberichte. Updates und Neustart findest du unter **Wartung** (bisher **Tools**). Beim Öffnen der WebUI prüft dein Browser GitHub auf Updates und speichert das Ergebnis für sechs Stunden. Ein Klick auf die Versionsnummer öffnet die Versionshinweise.
- **Externer Alarmeingang** Unter **Einstellungen → Gerät** kannst du einen freien GPIO für einen Alarmkontakt einrichten. Nach der Einrichtung ist ein Neustart erforderlich. Ein aktiver Alarm erscheint auf dem Dashboard und unter [Alarme](https://github.com/dewenni/ESP_Buderus_KM271/blob/v6.3.0/Doc/weubui_alarm.png). MQTT und Home Assistant melden den Zustand. Auf Wunsch informiert Pushover bei Alarm und Entwarnung. Der Eingang ist standardmäßig deaktiviert. [Idee aus Diskussion #212](https://github.com/dewenni/ESP_Buderus_KM271/discussions/212)
- **KM271-Diagnose** Prüfe die Verbindung und die Zahl der gesendeten und empfangenen Bytes. Filtere gezielt nach [Logamatic-Werten](https://github.com/dewenni/ESP_Buderus_KM271/blob/v6.3.0/Doc/weubui_logger_km271.png) oder blende in den Rohdaten einzelne [Register](https://github.com/dewenni/ESP_Buderus_KM271/blob/v6.3.0/Doc/webui_logger_raw.png) ein oder aus. So kannst du etwa nur die Vorlauftemperaturen verfolgen oder wiederkehrende Telegramme von `0x0400` ausblenden. Der Filter gilt nur im jeweiligen Browser-Tab. Identische Telegramme in Folge erscheinen als eine Zeile mit Zähler.
- **Logbücher und Verlauf** Beide Logs haben kompakte Zeitstempel und lassen sich getrennt pausieren und sortieren. Der **Verlauf** merkt sich die Kurvenauswahl und nutzt das 24-Stunden-Format. Die Außenskala zeigt mindestens ±5 °C um den letzten gerundeten Messwert.
- **Lokale Updates** Der ESP erkennt Schreibfortschritt auch bei gleichbleibender Prozentanzeige. Ein abgebrochener Upload löst keine Serie von Watchdog-Warnungen mehr aus. Die Korrektur greift ab dem Start von v6.3.0.

### Hinweise zum Update von v6.2.x

Starte unter **Tools** das [Update](https://github.com/dewenni/ESP_Buderus_KM271/blob/v6.3.0/README_DE.md#ota-updates) über GitHub oder wähle für den lokalen Upload die passende Datei.

- ESP32 · `buderus_km271_ota_update_v6.3.0.bin`
- ESP32-S3 · `buderus_km271_esp32s3_update_v6.3.0.bin`

Beim Update bleibt der Modus **Logamatic-Werte** erhalten. Alle entfallenen KM271-Modi wechseln auf **Aus**. Für Hex-Telegramme wähle **Diagnose → KM271-Diagnose → Rohwerte**. Der Wechsel zwischen den beiden aktiven Modi leert das KM271-Log.

### MQTT und Telnet

Logamatic-Werte und Pushover-Nachrichten folgen der WebUI-Sprache. Rückmeldungen auf `<base>/message` folgen der MQTT-Sprache. Prüfe Regeln, die auf einen exakten Wortlaut reagieren.

- Die MQTT-Befehle `cmd/debug`, `cmd/setdebugflt` und `cmd/getdebugflt` sowie die Topics `debug_message` und `undefined_message` entfallen. `<base>/debug` liefert weiterhin den Verbindungsstatus.
- Der Telnet-Befehl `debug` entfällt. Wähle den Aufzeichnungsmodus mit `log mode values` oder `log mode raw`.

## English

With v6.3.0 you can preview a heating curve before applying it, monitor an external alarm contact and filter the KM271 log by measurement or register.

- **Heating circuits** The [settings for HC1 and HC2](https://github.com/dewenni/ESP_Buderus_KM271/blob/v6.3.0/Doc/weubui_hc1-en.png) group room temperatures, the heating curve and limits. Set the flow temperature you want at a given outside temperature to get a suggested design temperature. The [Operating values](https://github.com/dewenni/ESP_Buderus_KM271/blob/v6.3.0/Doc/weubui_hc_values-en.png) tab shows the three controller points, target and actual flow temperatures, and the active day, night or holiday mode.
- **WebUI navigation** Open **Diagnostics** for the system log, KM271 diagnostics and crash reports. Use **Maintenance** (formerly **Tools**) to update the firmware or restart the ESP. When you open the WebUI, your browser checks GitHub for updates and caches the result for six hours. Select the version number to read the release notes.
- **External alarm input** Under **Settings → Device**, assign a spare GPIO to an alarm contact. Restart the ESP to activate the input. Active alarms appear on the dashboard and the [Alarms page](https://github.com/dewenni/ESP_Buderus_KM271/blob/v6.3.0/Doc/weubui_alarm-en.png). MQTT and Home Assistant report the state. Optional Pushover notifications cover alarms and the all-clear. The input is disabled by default. [Suggested in discussion #212](https://github.com/dewenni/ESP_Buderus_KM271/discussions/212)
- **KM271 diagnostics** Check the connection status and byte counters, then filter by [Logamatic values](https://github.com/dewenni/ESP_Buderus_KM271/blob/v6.3.0/Doc/weubui_logger_km271-en.png) or [registers](https://github.com/dewenni/ESP_Buderus_KM271/blob/v6.3.0/Doc/webui_logger_raw-en.png). Select a row to focus on flow temperatures or hide recurring telegrams from `0x0400`. Filters apply only to the current browser tab. Consecutive identical raw telegrams share one row with a repeat count.
- **Logs and history** Both logs use compact timestamps. You can pause and sort them independently. **History** remembers your selected curves and uses a 24-hour clock. The outdoor temperature scale covers at least ±5 °C around the latest reading rounded to the nearest degree.
- **Local updates** The ESP detects flash writes even when the displayed percentage stays the same. An interrupted upload no longer triggers repeated watchdog warnings. This fix takes effect once v6.3.0 is running.

### Upgrading from v6.2.x

Open **Tools** to [update](https://github.com/dewenni/ESP_Buderus_KM271/blob/v6.3.0/README.md#ota-updates) from GitHub or choose the local upload file for your chip.

- ESP32 · `buderus_km271_ota_update_v6.3.0.bin`
- ESP32-S3 · `buderus_km271_esp32s3_update_v6.3.0.bin`

The update preserves the **Logamatic values** recording mode. All retired KM271 modes switch to **Off**. For hex telegrams, select **Diagnostics → KM271 diagnostics → Raw data**. Switching between the two active modes clears the KM271 log.

### MQTT and Telnet

The WebUI language controls the display of Logamatic values and the wording of Pushover notifications. Feedback on `<base>/message` follows the MQTT language. Check rules that match exact message text.

- The ESP no longer accepts the MQTT commands `cmd/debug`, `cmd/setdebugflt` or `cmd/getdebugflt`. It also stops publishing to `debug_message` and `undefined_message`. `<base>/debug` still reports connection status.
- The Telnet `debug` command has been removed. Select the recording mode with `log mode values` or `log mode raw`.
