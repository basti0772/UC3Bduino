# Wire am Hardware-TWI des AT32UC3B0256

Der synchrone Wire-Master verwendet den TWI-Controller bei `0xFFFF2C00`. Die Boardvariante und der Geräteheader `uc3b0256.h` stimmen mit Tabelle 4-1 des Datenblatts überein. `Wire.begin()` aktiviert den TWI-Takt auf PBA (Bit 6 in PBAMASK), setzt den Controller zurück und schaltet die beiden Pads auf Funktion A. Das TWI steuert START, Takt, ACK/NACK und STOP. `Wire.end()` gibt die Pads als Eingänge frei. [UC3B-Datenblatt, Tabelle 4-1 und Kapitel 19](https://ww1.microchip.com/downloads/en/DeviceDoc/doc32059.pdf)

| Signal | Arduino-Index | MCU-Pad | Pin im 64-poligen Gehäuse |
| --- | ---: | --- | ---: |
| SDA | 14 | PA10, Funktion A | 29 |
| SCL | 15 | PA09, Funktion A | 28 |

Am beschriebenen Board haben SCL und SDA jeweils 10 kΩ Pull-up gegen 3,3 V und 100 Ω in Serie. Der EEPROM hat gemeinsame Masse mit dem UC3B und WP liegt auf GND. Der bestehende Arduino-Name `LED_BUILTIN` bezeichnet weiterhin PA23.

## Takt

`setClock(hz)` unterstützt 1 bis 400 kHz im Hardwaremodus und 1 bis 100 kHz bei GPIO. Die HAL liest `uc3b_clock_get_pba_hz()`. Der Clock-Startup setzt den PBA-Teiler in beiden Quarzprofilen auf 1. PLL1 liefert separat den USB-Takt. Für gleiche High- und Low-Intervalle gilt `f_SCL = f_PBA / (2 × (4 + DIV × 2^CKDIV))`. Die HAL wählt den kleinsten passenden Vorteiler und rundet die Periodendauer auf. Anstiegszeit, Synchronisation und Clock Stretching können die gemessene Frequenz verringern. [UC3B-Datenblatt, Abschnitte 19.10.4 und 19.14.5](https://ww1.microchip.com/downloads/en/DeviceDoc/doc32059.pdf#page=251)

| OSC0 / PBA | Ziel | CKDIV | CHDIV / CLDIV | Nominal |
| --- | ---: | ---: | ---: | ---: |
| 12 MHz | 100 kHz | 0 | 56 / 56 | 100 kHz |
| 16 MHz | 100 kHz | 0 | 76 / 76 | 100 kHz |
| 12 MHz | 400 kHz | 0 | 10 / 12 | 400 kHz |
| 16 MHz | 400 kHz | 0 | 15 / 17 | 400 kHz |

Im Fast Mode erhält die Low-Phase mindestens 1,3 µs. Bei CKDIV=0 ist
die Periodendauer in PBA-Zyklen gleich 8 + CHDIV + CLDIV. Der Controller
berücksichtigt Clock Stretching. Die Transaktion bleibt zeitlich begrenzt.
PA09 und PA10 dürfen nicht gleichzeitig als SPI-NPCS2 bzw. NPCS3 dienen.

## Auswahl und Migration

Im Sketchbook-Installer dieses Branches unter **Werkzeuge → Wire (I2C)**
Hardware TWI (Standard) oder Software GPIO wählen. CLI-Beispiele
`uc3bduino:avr32:uc3b0256:osc0=16MHz,wire=twi` und
`uc3bduino:avr32:uc3b0256:osc0=12MHz,wire=soft`. Im GPIO-Modus
erzeugt Software die Pegel durch Low-Treiben und Freigabe. Die API puffert
auch dort das Präfix bis zum Leseaufruf. Nur der GPIO-Modus erlaubt einen
leeren Schreibtransfer als Adressprobe. Bei TWI gibt es dafür keinen
eigenständigen Befehl. Es wird kein erfundenes Datenbyte gesendet.

## API und Fehler

`begin()` stellt 100 kHz und 25 ms Timeout ein. `beginTransmission()`, `write()` und `endTransmission()` übertragen 1 bis 32 Datenbytes an eine 7-Bit-Adresse von `0x08` bis `0x77`. `requestFrom()` liefert die Anzahl empfangener Bytes (maximal 32) oder bei einem Fehler null. `available()`, `peek()` und `read()` arbeiten auf dem Empfangspuffer. Fehlgeschlagene Transfers verwerfen Teildaten. Ein leerer Puffer liefert bei `read()` und `peek()` den Wert −1.

```cpp
Wire.beginTransmission(0x51);
Wire.write(0x04);                      // EEPROM-Wortadresse 0x104
uint8_t err = Wire.endTransmission(false);
if (err == 0 && Wire.requestFrom(0x51, 2) == 2) {
    int first = Wire.read();
    int second = Wire.read();
    // first und second auswerten
}
```

Der Controller erzeugt einen Repeated Start beim Lesen mit interner Adresse. `endTransmission(false)` puffert dafür ein bis drei Präfixbytes. Erst `requestFrom(adresse, anzahl, true)` an dieselbe Adresse führt die Busoperation aus. Ein Erfolg beim Puffern bestätigt daher noch kein ACK. Auf dem Bus ergibt sich START → Adresse/W → Präfix → Repeated START → Adresse/R → Daten → letztes NACK → STOP. Ein normaler Schreibtransfer endet durch automatisches STOP, sobald Schieberegister und THR leer sind. [UC3B-Datenblatt, Abschnitte 19.10.5–19.10.7](https://ww1.microchip.com/downloads/en/DeviceDoc/doc32059.pdf#page=223)

Leere Schreibtransfers, beliebige Verkettungen und Reads mit `sendStop=false` liefern Fehler 4. Für den Scan und das ACK-Polling dient ein expliziter Ein-Byte-Read. Er kann auf anderen Busteilnehmern einen FIFO oder ein Statusregister lesen. Beim AT24C16B bewegt er den flüchtigen Adresszeiger. Jeder folgende gezielte Zugriff setzt die Wortadresse explizit.

| Code | Bedeutung |
| ---: | --- |
| 0 | Erfolg |
| 1 | TX-Pufferüberlauf, Auftrag verworfen |
| 2 | NACK vor beobachtetem Adress-ACK, bei kombinierten Reads auch innerhalb der Präfixphase möglich |
| 3 | NACK nach beobachtetem TXRDY im Schreibtransfer |
| 4 | Ungültiger Aufruf, nicht unterstützte Sequenz, Arbitration verloren, Overrun oder vorzeitiges Transferende |
| 5 | Timeout beim Warten auf Takt, freie Leitungen oder Transferfortschritt |

`endTransmission()` liefert den Status direkt. `lastError()` liefert ihn auch nach Reads und Konfiguration. Der Controller meldet NACK über ein gemeinsames Statusbit. Die genaue Byteposition lässt sich bei zusammenfallenden Ereignissen nicht bestimmen. `setWireTimeout(us)` akzeptiert 1 bis 1.000.000 µs. Das CPU-COUNT-Limit gilt für den gesamten Transfer einschließlich Busfreigabe. Ein zusätzlicher Pollzähler begrenzt die Wartezeit bei stehendem COUNT. `getWireTimeoutFlag()` bleibt nach einem Timeout gesetzt, bis `clearWireTimeoutFlag()` oder eine Neuinitialisierung erfolgt.

Nach einem Transferfehler initialisiert die HAL den TWI-Controller mit den gewählten Taktteilern neu. Bleibt SDA vor START bis zum Timeout niedrig und SCL hoch, gibt der Hardwaretreiber bei einem einzelnen Master bis zu neun Open-Drain-Taktimpulse aus. Wird SDA frei, folgt STOP. Bei festgehaltenem SCL wird kein High erzwungen. Der fehlgeschlagene Aufruf liefert weiterhin 5, ohne Schreibdaten erneut zu senden. Nach Software-Reset liest die HAL RHR gemäß Erratum. Bei mehrbyteigen Reads muss die CPU RHR rechtzeitig leeren. Lange fremde Interrupt-Handler können einen Overrun verursachen. Die API ist für synchronen Aufruf im Vordergrund mit einem Master ausgelegt. [UC3B-Errata](https://ww1.microchip.com/downloads/en/DeviceDoc/doc32059.pdf#page=637)

Ab mehr als 100 kHz maskiert die HAL Interrupts ab START für höchstens
etwa 0,91 ms pro Frame bei laufendem CPU-Zähler. Anschließend bleiben nur
kurze kritische Abschnitte für Registerzugriffe. Der UC3B puffert eingehende
Bytes bei vollem RHR nicht unbegrenzt. Lange Interrupts können daher Fehler 4
verursachen. UART- und andere Latenzanforderungen vorab prüfen.
Der Treiber verwendet weder TWI-Interrupts noch DMA.

## Beispiele und Testgrenzen

- `HardwareI2CScanner` meldet die Implementierung, Sollfrequenz, ACK-Adressen
  sowie im Hardwaremodus CWGR, Taktfreigabe und GPIO-Zustand. Nur an
  Bussystemen einsetzen, auf denen ein Byte Lesen pro Adresse zulässig ist.
- `HardwareI2CEEPROMTest` ist für den bestätigten [AT24C16B](https://ww1.microchip.com/downloads/en/devicedoc/doc5175.pdf)
  vorgesehen. Er setzt nur die flüchtige Wortadresse, programmiert keine
  Daten und setzt voraus, dass 0x49 frei ist. Den seriellen Monitor mit DTR
  öffnen. Jede neue Verbindung startet den Test. Das Beispiel prüft NACK,
  einen absichtlichen 1-µs-Timeout, Neuinitialisierung, 2048 Byte mit CRC32
  und 1000 Lesevorgänge. Hardware testet 100 und 400 kHz und schaltet zurück.
  Für andere Bauteile zuerst Adressierung und zulässigen Takt prüfen.

[Messwerte und Grenzen](../PROJECT_STATUS.md). Ohne Oszilloskop bleiben
SCL-Frequenz und Anstiegszeiten unbestätigt. Bei 10 kΩ Pull-ups ist die
Buskapazität im Fast Mode besonders kritisch.
