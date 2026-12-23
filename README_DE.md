# UC3Bduino

[English](README.md) · [Pinbelegung](docs/BOARD_REFERENCE.md) · [Teststand](PROJECT_STATUS.md) · [Roadmap](ROADMAP.md)

Mit UC3Bduino entwickelst du Arduino-Sketches für den **AT32UC3B0256** und
überträgst sie über den werkseitigen USB-DFU-Bootloader. Unterstützt werden
Arduino IDE 2.x und Arduino CLI unter Windows x64, mit **12 MHz** (Standard)
oder **16 MHz** an OSC0. Andere UC3-Modelle sind nicht freigegeben.

| Stand | Inhalt |
|---|---|
| Boardverwalter **0.10.0-rc4** | Veröffentlichter Release-Kandidat mit Hardware-I²C, Display-Bibliothek und optionalem Auto-Upload |
| Quellcode **0.11.0-rc1** | Unveröffentlichter Integrationsstand mit experimenteller SD-Lesebibliothek und Pakettests |

## Privater Boardverwalter-Test · 0.11.0-rc1

[Lokalen Testindex vorbereiten](docs/INSTALL_ARDUINO_WINDOWS.md). Dafür werden
Python und unshield benötigt. Das Skript bezieht die Originalpakete und
prüft die Prüfsummen. Eine vorhandene AVR32-Installation ist entbehrlich.
Danach in der IDE die lokale URL eintragen, UC3Bduino installieren, Board und
Quarz wählen und Blink kompilieren. WinUSB und optionale USB-Kennungen bleiben
lokale Schritte. Die [Lizenzprüfung](docs/TOOLCHAIN.md) für die Weitergabe
ist offen. Die folgende öffentliche Anleitung gilt weiterhin für rc4.

## Installation und Blink

1. Installiere die [Arduino IDE 2.x](https://www.arduino.cc/en/software/). Füge unter **Datei → Voreinstellungen → Zusätzliche Boardverwalter-URLs** diese URL ein.

   `https://raw.githubusercontent.com/basti0772/UC3Bduino/boards-manager/package_uc3bduino_index.json`

2. Installiere im Boardverwalter **UC3Bduino 0.10.0-rc4**. Wähle **UC3Bduino AT32UC3B0256** und unter **Werkzeuge → Quarzfrequenz** den tatsächlich bestückten Quarz. Vermeide parallele Core-Kopien im Sketchbook.
3. Installiere die **AVR32 GNU Toolchain für Windows** mit Geräteheadern und Binutils separat. Prüfe das [Microchip-Archiv](https://www.microchip.com/en-us/tools-resources/archives/avr-sam-mcus) und die [Toolchain-Hinweise](docs/TOOLCHAIN.md). Getestet ist AVR32 GCC/G++ 4.3.2. Die AVR-Toolchain für 8-Bit-Controller unterstützt diesen Chip nicht.
4. Schließe die IDE. Ersetze den Beispielpfad unten durch dein Toolchain-Verzeichnis und führe die Befehle in PowerShell aus. Das Setup prüft den Compiler und verwendet dfu-programmer 1.1.0 oder lädt das geprüfte Windows-Paket vom Hersteller. Eine vorhandene Kopie kannst du mit `-DfuToolPath` angeben. Wiederhole diesen Schritt nach jedem Versionswechsel.

```powershell
$platform = Join-Path $env:LOCALAPPDATA 'Arduino15/packages/uc3bduino/hardware/avr32/0.10.0-rc4'
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "$platform/tools/setup-boards-manager.ps1" -ToolchainPath 'C:\Tools\avr32'
```

5. Öffne in der IDE **Datei → Beispiele → UC3BduinoExamples → Blink** und klicke auf **Überprüfen**. Auf dem Referenzboard wechselt die rote LED D1 an PA23 nach dem Upload alle 500 ms ihren Zustand. LOW schaltet sie ein.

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
