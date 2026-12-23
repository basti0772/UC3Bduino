# UC3Bduino unter Windows 11 x64

## Private 0.11.0-rc1 staging on Windows x64

The public feed remains on 0.10.0-rc4 with external tools. The following
builds a private feed from original vendor downloads. Only use it if your
terms permit local use. Keep the output private. No vendor setup program,
driver installer or device command runs during staging.

1. Install Arduino IDE 2.x. For preparing the feed use Python 3.11+ and a
   trusted build of [unshield](https://github.com/twogood/unshield) with
   its required host libraries. Neither AVR32 GCC nor Atmel Studio is needed.
2. From the repository root in PowerShell, use a new directory each time.
   Replace the extractor path with your own.

```powershell
python scripts/stage-tools.py .scratch/feed --unshield C:/Tools/unshield.exe
python -m http.server 8765 --bind 127.0.0.1 --directory .scratch/feed
```

3. While the server runs, use only
   `http://127.0.0.1:8765/package_uc3bduino_index.json` for UC3Bduino in
   Additional Boards Manager URLs. Remove the production URL from this test
   profile to prevent duplicate indexes. Install UC3Bduino **0.11.0-rc1**.
4. Select AT32UC3B0256 and the actual OSC0 crystal. Verify Blink. Manual
   DFU needs WinUSB on the identified bootloader. Follow the board-specific
   instructions below. Skip the external compiler setup for this feed.
   Native CDC and automatic reset remain opt-in with authorized IDs.
5. For a CLI-only test put Arduino CLI on PATH and run
   `python scripts/test-boards-package.py ".scratch/clean test" --staged --local-assets .scratch/feed`.
   It starts its own loopback server and uses a fresh directory. Internet
   access is required for Arduino discovery tools and the previous core.
   Use Ctrl+C to stop the manual server and restore the production URL
   after testing. Keep the local feed available for reinstalls.

If the Microchip archive is unavailable, supply `--disk C:/Media/Disk1`
with the original data1.cab, data1.hdr and data2.cab. Every file must match
the pinned hashes. A mismatch stops the build. Use a fresh output directory
for retries. See [toolchain provenance](TOOLCHAIN.md) for publication limits.

## Öffentliche Version 0.10.0-rc4

Der Boardverwalter installiert die Plattform für den AT32UC3B0256 mit 12- oder 16-MHz-Quarz. Der AVR32-Compiler wird separat installiert. Das einmalige Setup in Schritt 4 richtet auch dfu-programmer 1.1.0 ein.

Unter **Werkzeuge → Wire (I2C)** ist Hardware TWI voreingestellt. Für den bisherigen GPIO-Treiber wähle Software GPIO. Beachte die [Hinweise zu Adressproben und Repeated START](WIRE.md). Nach einem Update das lokale Toolchain- und USB-Setup für die neue Version erneut ausführen.

1. Installiere [Arduino IDE 2.x](https://www.arduino.cc/en/software/). Öffne **Datei → Voreinstellungen → Zusätzliche Boardverwalter-URLs** und füge folgende URL ein.

   `https://raw.githubusercontent.com/basti0772/UC3Bduino/boards-manager/package_uc3bduino_index.json`

2. Suche im Boardverwalter nach **UC3Bduino**, wähle **0.10.0-rc4** und klicke auf **Installieren**. Wähle unter **Werkzeuge → Board → UC3Bduino** das Board **UC3Bduino AT32UC3B0256**. Der FQBN lautet `uc3bduino:avr32:uc3b0256`. Bei einer früheren Sketchbook-Installation verschiebe deren Verzeichnis `hardware/uc3bduino/avr32` zur Sicherung aus dem Sketchbook und starte die IDE neu. So verwendet die IDE den Boards-Manager-Core.

3. Installiere die vollständige **AVR32 GNU Toolchain für Windows** mit Geräteheadern und Binutils. Getestet ist AVR32 GCC/G++ 4.3.2 mit Binutils 2.19.20081016. Microchip führt den [Windows-Installer 2.4.2](https://ww1.microchip.com/downloads/archive/avr32-gnu-toolchain-2.4.2-setup.exe) im [Herstellerarchiv](https://www.microchip.com/en-us/tools-resources/archives/avr-sam-mcus). Die exakte Herkunft des hier geprüften Legacy-Installers ist offen. Daher wird die Toolchain extern bezogen. Für den RC ist die Prüfung der lokalen Installation unten maßgeblich.

4. Schließe die IDE. Führe die folgenden Befehle in PowerShell aus. Bei abweichendem Arduino-Datenverzeichnis passe die erste Zeile an. Das Skript erkennt den Compiler über die Variable `AVR32_TOOLCHAIN_PATH`, den Suchpfad oder den Atmel-Standardordner. Bei eigener Installation übergib zusätzlich `-ToolchainPath` mit dem vollständigen Pfad zum installierten AVR32-Verzeichnis. Die Einrichtung prüft gcc/g++, ucr1 und die Binutils und speichert die ermittelten Pfade für diese Plattformversion. Für DFU erkennt es UC3B_DFU_TOOL_PATH oder den Suchpfad. Beim ersten Start ohne vorhandenes Werkzeug lädt es das unveränderte Windows-x64-Archiv von dfu-programmer 1.1.0 vom Hersteller, prüft Größe und SHA-256 und entpackt es unter %LOCALAPPDATA%/UC3Bduino/tools. Eine vorhandene Installation lässt sich mit -DfuToolPath auswählen.

   ```powershell
   $platform = Join-Path $env:LOCALAPPDATA 'Arduino15/packages/uc3bduino/hardware/avr32/0.10.0-rc4'
   powershell.exe -NoProfile -ExecutionPolicy Bypass -File "$platform/tools/setup-boards-manager.ps1"
   ```

5. Öffne die IDE erneut. Wähle unter **Werkzeuge → Quarzfrequenz** den bestückten Quarz, **12 MHz (Standard)** oder **16 MHz**. Für die Arduino CLI lautet der 16-MHz-FQBN `uc3bduino:avr32:uc3b0256:osc0=16MHz`. Für den ersten Upload verwende den DFU-Modus. Unter **Datei → Beispiele → UC3BduinoExamples → Blink** klicke auf **Überprüfen**. In der ausführlichen Compiler-Ausgabe muss der Plattformpfad auf `packages/uc3bduino/hardware/avr32/0.10.0-rc4` enden.

6. Prüfe die Chipmarkierung **AT32UC3B0256**. Beim bestätigten Referenzboard mit älterer Factory-DFU-Signatur wähle **Werkzeuge → DFU target identification → Confirmed AT32UC3B0256 marking (legacy DFU)**. Bei abweichender oder unklarer Markierung bleibt die automatische Signaturprüfung aktiv.

7. Aktiviere Factory-DFU mit dem Boot-/Reset-Verfahren des Boards. Bei der originalen B0/B1-Konfiguration halte **PA13** beim externen Reset auf LOW, gib RESET_N frei, warte auf die USB-Erkennung und lasse PA13 los. Eine geänderte Bootloaderkonfiguration kann einen anderen Eingang verwenden. Kontrolliere im Geräte-Manager die Hardware-ID **USB VID_03EB & PID_2FF6**. Falls der DFU-Treiber fehlt, wähle in [Zadig](https://zadig.akeo.ie/) unter **Options → List All Devices** ausschließlich dieses DFU-Gerät und installiere **WinUSB**. Der CDC-Port der Anwendung verwendet den seriellen Windows-Treiber.

8. Klicke auf **Hochladen**. Der manuell aktivierte Bootloader benötigt keinen COM-Port. Der Uploader prüft Firmwarebereich, Gerät, Bootschutz und Readback vor dem Anwendungsstart. Blink schaltet die rote D1 an **PA23** je 500 ms an und aus. LOW schaltet sie ein. Bei Fehlern kontrolliere USB-Datenkabel, DFU-ID und WinUSB. Bei einem Schutz- oder Identitätsfehler kontrolliere die Hardware und den Bootloader. [DFU-Details](DFU_UPLOAD.md)

9. Optional für **USBSerialBlink** oder **USBSerialEcho**: Die CDC-Anwendung meldet sich bei den Vorgabewerten VID=0/PID=0 absichtlich nicht an. Verwende ein dir zugewiesenes oder ausdrücklich lizenziertes Paar. Führe das Setup mit beiden Werten erneut aus und starte die IDE neu. Danach Beispiel kompilieren, erneut in Factory-DFU hochladen und den neu erschienenen CDC-Port im seriellen Monitor auswählen. Beim erneuten Setup ohne IDs gelten wieder die öffentlichen Vorgabewerte.

   ```powershell
   $vid = [Convert]::ToInt32((Read-Host 'Zugelassene VID in Hex'), 16)
   $pidValue = [Convert]::ToInt32((Read-Host 'Zugelassene PID in Hex'), 16)
   powershell.exe -NoProfile -ExecutionPolicy Bypass -File "$platform/tools/setup-boards-manager.ps1" -UsbVendorId $vid -UsbProductId $pidValue
   ```

Der native USB-Takt entsteht aus dem gewählten Quarz über PLL1 und GCLK3. Ein DFU-Upload darf nur den Anwendungsbereich ab 0x80002000 programmieren. Bei Downloadfehlern prüfe die GitHub-Erreichbarkeit und vergleiche das heruntergeladene Archiv mit SHA256SUMS.txt im Release. Der Setup-Download enthält die benötigten DLLs und die Lizenzdateien.

## Automatischer Upload bei 12 und 16 MHz

Nur für bestätigte AT32UC3B0256 mit Factory DFU 1.0.2 und geeigneter Chiprevision
(siehe [AUTO_UPLOAD](AUTO_UPLOAD.md)). Der 1200-Baud-Reset setzt GP31 dauerhaft
bis zum erfolgreichen DFU-Start. Bei einem Abbruch das Board per DFU neu flashen.
Verwende die in Schritt 9 festgelegten USB-IDs. Schließe die IDE und führe aus:

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "$platform/tools/setup-boards-manager.ps1" -UsbVendorId $vid -UsbProductId $pidValue -LegacyDevice AT32UC3B0256 -EnableLegacyAutoUpload
```

Ergänze bei Bedarf die Toolchain- und DFU-Pfade aus Schritt 4. Starte die IDE neu.
Wähle die Quarzfrequenz und kompiliere AutoFlashTest mit **Sketch → Kompilierte Binärdatei exportieren**.
Falls die bisherige Firmware keinen automatischen Upload unterstützt, aktiviere einmalig
DFU wie in Schritt 7 und übertrage die exportierte HEX-Datei:

```powershell
$hex = Read-Host 'Vollständiger Pfad zur exportierten .ino.hex'
$dfu = ((Get-Content "$platform/platform.local.txt" | Where-Object { $_ -like 'tools.uc3bdfu.path=*' }) -split '=',2)[1]
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "$platform/tools/upload-dfu.ps1" -Firmware $hex -ToolPath $dfu -LegacyDevice AT32UC3B0256
```

Ab rc3 startet der Core bei aktiviertem Auto-Upload USB vor `setup()`. Auch ein
leerer Sketch bleibt erreichbar. `SerialUSB.end()` schaltet den Port ab.
Fehlt der Port nach einem älteren Sketch, verwende einmalig das oben beschriebene DFU-Verfahren.

Wähle danach den CDC-Port, schließe den seriellen Monitor und klicke auf **Hochladen**.
Für manuellen Upload das Setup ohne `-EnableLegacyAutoUpload` wiederholen und die IDE neu starten.
