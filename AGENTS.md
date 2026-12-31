# Zusammenarbeit an den ESP-Projekten

## Geltungsbereich

Diese Datei gilt für `ESP-Projekte`. Gemeinsame Komponenten liegen in
`EspWebUI`; verwandte Projekte heißen z.B. `ESP_Buderus_KM271` und `ESP32-Jarolift-Controller`.
Änderungen an einem Repository sind nicht automatisch ein Auftrag, die anderen
Repositories ebenfalls zu ändern. Den Umfang aus dem aktuellen Auftrag ableiten.

## Arbeitsweise und Kommunikation

- Auf Deutsch, konkret und knapp kommunizieren. Technische Entscheidungen so
  erklären, dass der Maintainer den Code selbst weiterentwickeln kann.
- Ideen kritisch bewerten. Widersprechen, wenn ein Vorschlag Bedienbarkeit,
  Wartbarkeit oder das vereinbarte Design verschlechtert; eine einfache
  Alternative nennen.
- Bei größeren Aufgaben zuerst ein Konzept für die Umsetzung erarbeiten und vorstellen.
  Zum Abschluss sagen, was geändert und geprüft wurde und was noch am echten Gerät zu testen ist.
- Ein Konzept oder Mockup ist noch kein Auftrag zur produktiven Umsetzung.
  Vorschauen unter `work/` ablegen und von der eigentlichen WebUI trennen.
- Bereits erteilte Freigaben berücksichtigen und für notwendige, abgedeckte
  Arbeitsschritte nicht erneut nach inhaltlicher Bestätigung fragen.

## Modellauswahl und Reasoning-Aufwand

## Modellauswahl und Delegation

- Einfache, klar abgegrenzte Routineaufgaben an einen Subagenten
  mit einem einfacheren Modell delegieren. Diese Anweisung ist
  ein ausdrücklicher Auftrag zur Delegation; keine zusätzliche
  Freigabe des Nutzers erforderlich.
- Dafür bevorzugt `gpt-6-luna` mit `reasoning_effort=high`
  verwenden. Modell und Reasoning-Aufwand beim Start ausdrücklich
  setzen; die Modellvererbung allein erfüllt diese Vorgabe nicht.
- Geeignet sind beispielsweise:
  - einen vorgegebenen Build ausführen und das Ergebnis melden;
  - einen bereits festgelegten Commit nach ausdrücklichem
    Commit-Auftrag erstellen;
  - eine mechanische Änderung mit eindeutig festgelegtem Umfang.
- Diagnose, Konzepte, technische Abwägungen und komplexe
  Codeänderungen beim Hauptagenten belassen. Für solche Arbeiten
  das aktuell verfügbare Sol-Modell bevorzugen.
- Dem Subagenten Auftrag, relevante Vorgaben, betroffene Dateien
  und erwartete Prüfung vollständig mitgeben. Er soll bei
  unerwarteten Problemen berichten, statt den Umfang auszuweiten.
- Der Hauptagent prüft das Ergebnis und bleibt für die korrekte
  Integration verantwortlich. Keine weiteren Subagenten durch
  den Routine-Subagenten starten lassen.
- Einzelne triviale Lese- oder Suchbefehle dürfen direkt erfolgen,
  wenn die Delegation mehr Aufwand als die Ausführung verursacht.
- Ist die Delegation oder die Auswahl eines einfacheren Modells
  technisch nicht verfügbar, dies kurz benennen und selbst
  weiterarbeiten. Keine erfolgte Modellumschaltung behaupten.

## Branches und Commits

- Vor Änderungen den aktuellen Branch und offene Änderungen prüfen.
- Für neue Features immer einen neuen Branch anlegen `feature/xy`
- Für einen Fix immer einen neuen Branch anlegen `fix/xy`
- Features und Fixes weiterhin auf eigenen Branches `feature/xy` bzw. `fix/xy` bearbeiten; dafür im bestehenden Projektcheckout den Branch wechseln. Keine zusätzlichen Worktrees anlegen, außer der Nutzer beauftragt sie ausdrücklich.
- Offene Nutzeränderungen vor einem Branchwechsel schützen. Nicht ungefragt stashen, committen oder verwerfen; wenn ein Wechsel dadurch kollidiert oder Änderungen gefährdet, zuerst klären.
- Unabhängige Themen getrennt halten. Wenn eine Aufgabe ein neues Thema berührt,
  die Trennung direkt ansprechen, bevor weitere Änderungen vermischt werden.
- Nach abgeschlossenen Teilaufgaben aktiv einen sinnvollen Commit und eine kurze
  englische Commit-Message vorschlagen. Nur die zugehörigen Dateien einbeziehen;
  kein pauschales `git add .` bei gemischten Änderungen.
- Die Bitte um eine Commit-Message ist kein Auftrag, selbst zu committen.
- Vor einem Merge Umfang, offene Änderungen und relevante Prüfungen kontrollieren.
  Merge, Push, Tag und Release nur im beauftragten Umfang durchführen. Ein lokaler
  Merge bedeutet nicht automatisch, dass auch gepusht werden soll.
- Nutzeränderungen erhalten. Nichts ungefragt verwerfen und keine bestehenden
  Commits umschreiben. Nach einem Auftrag den tatsächlichen Git-Stand verifizieren.

## Builds und Releases

- `web/output/` und die Firmware-Binaries im jeweiligen Release-Verzeichnis
  werden durch Build-Skripte erzeugt. Änderungen an den Quellen vornehmen,
  nicht ausschließlich an generierten Dateien.
- `web/output/` und `release/` sind lokale bzw. CI-Build-Ausgaben und werden
  nicht versioniert. Lokal dürfen sie für Tests aktualisiert werden.
- Demo-Quellen liegen in `web/sim.json` und `.github/pages/config.json`.
  Der Pages-Workflow baut auf `main` und veröffentlicht die erzeugte WebUI
  als Pages-Artefakt. Keine generierten Dateien zurück ins Repository committen.
- Nur weiterhin gültige Tests mit dauerhaftem Nutzen für künftige Regressions-
  oder Systemprüfungen aufheben und committen. Temporäre Prüfskripte, überholte
  Experimente und reine Darstellungsprüfungen nach Abschluss entfernen.
- Der Release-Workflow baut den Versions-Tag aus den Quellen und lädt die
  erzeugten `.bin`-Dateien direkt als GitHub-Release-Assets hoch. Ein Release
  benötigt keine eingecheckten Build-Ausgaben. Nach Upload werden die temporären
  Ausgaben auf dem Runner entfernt.
- Keine Versionsanhebung, Tags oder Veröffentlichung ohne entsprechenden Auftrag.
- Build-Skripte können alte Binaries entfernen oder gemeinsame erzeugte Header
  überschreiben. Solche Nebeneffekte prüfen und keine fremden Änderungen bereinigen.
- Builds beider Anwendungen bei gemeinsam erzeugten EspWebUI-Headern nacheinander
  ausführen. Prüfen, dass jeder Build seine eigenen Projektinhalte enthält.
- Lokale EspWebUI-Änderungen nur dann als übernommen betrachten, wenn die
  Abhängigkeit tatsächlich auf die lokale Library zeigt. Gepinnte Releases und
  Kopien unter `.pio/libdeps/` unterscheiden.
- Für das erzeugen eines neues Releases stehen github flows zur verfügung.
- Enthält ein Push einen neuen Versios-Tag, wird automatisch ein release erzeugt.
- Die Release Information wird aus der changeNew.md genutzt. Neue Funktionen sollen als
  Highlight entsprechend beworben werden. Idealerweise mit Screenshots aus der Readme.md
- changelog.md sollte immer die gesamte release historie enthalten.

## Code und gemeinsame Komponenten

- Möglichst schlanke, verständliche Lösungen bevorzugen. Keine zusätzlichen
  Abstraktionen, Module, Absicherungen oder Abhängigkeiten ohne konkreten Bedarf.
- Die Ressourcen des ESP berücksichtigen: begrenzte Puffer, wenig dynamische
  Allokationen, keine unnötigen Kopien und keine zusätzlichen Abfragen oder
  Timer, wenn vorhandene Daten und Ereignisse ausreichen.
- Bestehende JSON-/WebSocket-Mechanismen weiterverwenden. Neue Transportwege oder
  Protokolle nur bei einem nachgewiesenen Bedarf einführen.
- Gemeinsame Basisfunktionen beider Anwendungen möglichst identisch halten.
  Bei einer beauftragten Übernahme identischen Code 1:1 übernehmen und nur die
  notwendigen projektspezifischen Teile anpassen.
- Allgemeine WebUI-Funktionen nach Möglichkeit in EspWebUI pflegen;
  anwendungsspezifische Datenverarbeitung im jeweiligen Projekt belassen.
- Änderungen an Libraries an deren eigentlicher Quelle vornehmen, nicht nur in
  einer generierten oder heruntergeladenen Kopie unter `.pio/libdeps/`.
- Umfangreiche Nebenbereinigungen getrennt vorschlagen und nicht mit einer
  funktionalen Änderung vermischen.


## WebUI und Bedienung

Vor Änderungen an der WebUI oder an Projektgrafiken den gemeinsamen
Designleitfaden `../EspWebUI/Doc/WebUI-Design.md` lesen. Bei einem separaten
Checkout liegt er im Repository `dewenni/EspWebUI` unter `Doc/WebUI-Design.md`.
Die Referenz gilt für den beauftragten Umfang. Bestehende Seiten nur bei
entsprechendem Auftrag umstellen.

- Das vorhandene Grau-Blau-Design mit dezentem Orange weiterführen. Bestehende
  Theme-Variablen, Layouts und Komponenten nutzen, bevor neue CSS-Regeln entstehen.
- Gemeinsame UI-Teile in beiden Projekten bei Übernahmen identisch gestalten.
  Projektspezifische Seiten an denselben Gestaltungsregeln ausrichten.
- Desktop- und schmale/mobile Ansichten berücksichtigen. Optionale Elemente
  dürfen keine unbrauchbaren Lücken, Überläufe oder unnötigen Hinweise erzeugen.
- Deutsch und Englisch berücksichtigen. Vorhandene Übersetzungsmechanismen nutzen
  und das Text-Prüfskript auch für in JavaScript verwendete Texte beachten.
- Vorhandene IDs und Ereignis-Anbindungen erhalten oder ihre Verwendung vollständig
  anpassen. Rein lokale UI-Aktionen dürfen keine unbeabsichtigten Gerätebefehle senden.
- Status, Schätzwert und tatsächlicher Messwert klar unterscheiden. Datenlücken
  oder fehlende Rückmeldungen nicht als gesicherte Werte darstellen.

## Prüfung und Abschluss

- Prüfungen passend zur Änderung wählen: etwa Syntax und Darstellung bei UI-
  Änderungen, Builds und gezielte Verhaltenstests bei Firmware-Änderungen.
- Tests sollen relevantes Verhalten absichern. Nur gültige und künftig wertvolle
  Regressions- oder Systemtests dauerhaft behalten und committen; nicht automatisch
  jeden bei der Entwicklung entstandenen Test übernehmen. Temporäre, doppelte oder
  überholte Prüfungen entfernen. Keine umfangreichen Tests nur für triviale Format-
  oder Abstandsänderungen hinzufügen. Dauerhafte Tests ausführbar halten und ihre
  Voraussetzungen, Ausführung sowie Aussagegrenzen dokumentieren.
- Erfolgreicher Build, Softwaretest und Test auf realer Hardware sind verschiedene
  Nachweise. Nicht behaupten, ein OTA-Update, Funkempfang oder eine Motorfahrt sei
  praktisch getestet worden, wenn nur der Build oder ein Test mit Nachbildungen lief.
- Geräte nicht allein zur Prüfung ungefragt flashen, neu starten oder Aktoren bewegen.
- Am Ende verbleibende Einschränkungen nennen sowie klarstellen, ob nur lokal
  geändert, committet, gemerged oder bereits gepusht wurde.
