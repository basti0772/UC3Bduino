# UC3Bduino

**Hardware-SPI in rc3** unterstützt Route 2 über PA29, PA28 und PA15.
Der direkt angeschlossene MLX90393 bestand zwei Serien mit je 100.000
Registerzugriffen bei berechneten 8 MHz. [Beispiel](docs/MLX90393.md)
und [Messprotokoll](docs/SPI_HARDWARE_VALIDATION.md).

[English](README.md) · [Pinbelegung](docs/BOARD_REFERENCE.md) · [Teststand](PROJECT_STATUS.md) · [Roadmap](ROADMAP.md)

Mit UC3Bduino entwickelst du Arduino-Sketches für den **AT32UC3B0256** und
überträgst sie über den werkseitigen USB-DFU-Bootloader. Unterstützt werden
Arduino IDE 2.x und Arduino CLI unter Windows x64, mit **12 MHz** (Standard)
oder **16 MHz** an OSC0. Andere UC3-Modelle sind nicht freigegeben.

## Installation über den Boardverwalter

**0.11.0-rc3** enthält das Windows-Setup. Falls der Boardverwalter die Version
noch nicht anzeigt, den [Installationshinweisen](docs/INSTALL_ARDUINO_WINDOWS.md) folgen.
[Projektseite](https://basti0772.github.io/UC3Bduino/) · [Downloads](https://github.com/basti0772/UC3Bduino/releases) · [Fehler melden](https://github.com/basti0772/UC3Bduino/issues/new/choose)

Die [separate Testfirmware](docs/HARDWARE_DETECTION.md) hat 12 und 16 MHz
mit demselben Image erkannt. Für Arduino-Sketches die Quarzfrequenz weiterhin
manuell wählen. 8 MHz und andere Controller sind noch nicht auf Hardware geprüft.

![Signalbelegung](site/pins.svg)

```text
https://raw.githubusercontent.com/basti0772/UC3Bduino/boards-manager/package_uc3bduino_index.json
```

1. [Arduino IDE 2.x](https://www.arduino.cc/en/software/) installieren. Unter **Datei → Voreinstellungen** die URL als zusätzliche Boardverwalter-URL eintragen.
2. **UC3Bduino** im Boardverwalter installieren. Für rc4 die [Anleitung mit externem AVR32-Compiler](docs/INSTALL_ARDUINO_WINDOWS.md) befolgen.
3. Nach Installation von rc2 die IDE schließen und in PowerShell das Setup ausführen. Es prüft die Originaldownloads und verwendet vorhandene Werkzeuge bei Updates erneut. Kein Python erforderlich.

```powershell
$platform = Join-Path $env:LOCALAPPDATA 'Arduino15/packages/uc3bduino/hardware/avr32/0.11.0-rc3'
powershell.exe -NoProfile -ExecutionPolicy RemoteSigned -File "$platform/tools/Setup-UC3Bduino.ps1"
```

4. IDE neu starten, **UC3Bduino AT32UC3B0256** und unter **Werkzeuge → Quarzfrequenz** den vorhandenen Quarz wählen. Keine zweite Core-Kopie im Sketchbook verwenden.
5. Unter **Datei → Beispiele → UC3BduinoExamples → Blink** den Sketch überprüfen. Das Referenzboard hat eine aktive LOW-LED D1 auf PA23. Hinweise zum Upload folgen unten.

```cpp
void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
}
void loop() {
  digitalWrite(LED_BUILTIN, LED_BUILTIN_ON);
  delay(500);
  digitalWrite(LED_BUILTIN, LED_BUILTIN_OFF);
  delay(500);
}
```

Zum Lieferumfang gehören UC3BduinoExamples, UC3Bduino_ILI9341 und das
experimentelle, nur lesende UC3Bduino_SD. SPI und Wire sind Teil des Cores.
[Hinweise zu Lizenz und Verteilung](docs/DISTRIBUTION_LICENSES.md).

### Manueller Upload

Prüfe Chipmarkierung und [Schaltung](docs/BOARD_REFERENCE.md). Bei der ursprünglichen
B0/B1-Konfiguration halte PA13 beim externen Reset auf LOW. Gib RESET frei,
warte auf die DFU-Erkennung und lasse PA13 los. Windows muss das Gerät
`03EB:2FF6` mit WinUSB erkennen. Klicke auf **Hochladen**. Für DFU ist kein
COM-Port nötig. Bestätige einen Legacy-Chip nur bei geprüfter Typbezeichnung.
Der Uploader prüft Adressbereich, Zielgerät, Bootschutz und Rücklesedaten.
Die ersten 8 KiB bleiben geschützt. [DFU-Anleitung](docs/DFU_UPLOAD.md)

### Automatischer Upload

Diese Option erfordert eine geeignete Chiprevision, den bestätigten Factory-DFU-Bootloader
**1.0.2**, zugelassene USB-IDs und die Setup-Optionen
`-LegacyDevice AT32UC3B0256 -EnableLegacyAutoUpload`. Übertrage die erste
passende Firmware manuell per DFU. Wähle danach den CDC-Port.
Der DTR-Wechsel bei 1200 Baud setzt GP31 bis zum erfolgreichen DFU-Start dauerhaft.
Nach einem Abbruch kann das Board im DFU-Modus bleiben. Die Voreinstellung
VID/PID null deaktiviert die CDC-Anmeldung. Siehe [Windows-Einrichtung](docs/INSTALL_ARDUINO_WINDOWS.md)
und [Wiederherstellung](docs/AUTO_UPLOAD.md).

## Funktionsumfang und Teststand

| Bereich | Funktionen | Nachweis und Grenzen |
|---|---|---|
| [GPIO](docs/GPIO.md) und [Zeit](docs/TIMING.md) | Digitale Ein- und Ausgänge, Pull-ups, millis, micros, Wartezeiten | Referenz-LED getestet. Eigene Pinbelegung und Zeitgenauigkeit prüfen. |
| [UART](docs/SERIAL.md) und [ADC](docs/ADC.md) | HardwareSerial, Print, analogRead mit 10 Bit | Externe UART-Verbindungen und analoge Genauigkeit experimentell. UART-Pins vorab auswählen. |
| [USB](docs/USB_CDC.md) | SerialUSB, USBSerialEcho, automatischer Reset | Boardtests mit beiden Quarzen. Wiederanmeldung kann vom Host abhängen. |
| [SPI](docs/SPI.md) und [TX-DMA](docs/SPI_DMA.md) | SPI-Master, PDCA, ILI9341Test | Interner Loopback und Referenzdisplay getestet. Alternative Pinrouten und andere Geräte experimentell. |
| [Wire](docs/WIRE.md) | Hardware-TWI mit 100/400 kHz Solltakt oder GPIO | AT24C16B bei 16 MHz getestet. Offene Punkte sind der 12-MHz-Aufbau und die Messung der SCL-Signale. |
| [SD](arduino/hardware/uc3bduino/avr32/libraries/UC3Bduino_SD/README.md) | UC3Bduino_SD und ReadFile | Experimentell, nur im Entwicklungsstand. FAT16/32, 8.3-Namen im Stammverzeichnis, nur Lesen. Ein Aufbau mit 12 MHz und Display wurde getestet. |

Wire verwendet PA09/SCL und PA10/SDA mit externen Pull-ups. Diese Pins teilen
sich Funktionen mit SPI-NPCS2/3. Unter **Werkzeuge → Wire (I2C)** wählst du den
Treiber. Eine Adresssuche über Lesezugriffe kann Daten verbrauchen.
Der Core unterstützt einen Teil der Arduino-API mit C++98 und begrenztem SRAM.
Der [ILI9341-Treiber](docs/ILI9341.md) ist enthalten. TFT_eSPI benötigt eine
separate kompatible Portierung.

## Entwicklung und Lizenz

Verwende für den Quellstand den [Installer](docs/INSTALL_WINDOWS.md) in einem
frischen Sketchbook. Die Boardkennung lautet `uc3bduino:avr32:uc3b0256`.
Für 16 MHz ergänze `:osc0=16MHz`. Der Installer fügt HAL und Linkerskript
zusammen. Weitere Informationen bieten [Beispiele](examples/),
[Bibliotheken](arduino/hardware/uc3bduino/avr32/libraries/), [Paketierung](docs/PACKAGING.md),
[Testprotokolle](docs/TESTING.md) und [Fehlerbehebung](docs/TROUBLESHOOTING.md).

Es gilt die [MIT-Lizenz](LICENSE). Beachte die [Bedingungen für Drittkomponenten](docs/THIRD_PARTY.md)
und die [Lizenzhinweise](docs/THIRD_PARTY_NOTICES.md) für externe Geräteheader.
