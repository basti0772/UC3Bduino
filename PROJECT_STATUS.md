# Hardware TWI development status

This branch builds on the Boards Manager rc3 source. It changes no index or
published archive. Use the source installer and select the fitted crystal.
[Wire setup and limitations](docs/WIRE.md) cover the menu, pin conflicts
and the differences from the old API.

## AT32UC3B0256, 16 MHz, factory DFU 1.0.2

The board owner confirmed an AT24C16B, 2048 bytes with 16-byte pages.
The scan alone cannot identify the part. On this single-device bus the
eight ACKs at 0x50–0x57 select the high three address bits. The other
104 addresses returned NACK. The scanner read one byte per address.
PBA mask bit 6 was set and PA09/10 GPIO ownership was zero.
CWGR read back as 0x4C4C at 100 kHz and 0x0F11 at 400 kHz.

The USB CDC test compared the complete EEPROM to a RAM reference and
checked 1000 16-byte reads at changing offsets per configuration. USB progress
was active. Software and hardware returned the same full-image CRC32.
A deliberately absent address returned 2. A 1 µs deadline returned 5 and
set the sticky flag. Reinitialization succeeded. The switch back from
400 to 100 kHz passed a fresh read and comparison.

| Final benchmark (AVR32 GCC 4.3.2) | GPIO | TWI | TWI |
|---|---:|---:|---:|
| Configured SCL (kHz) | 100 | 100 | 400 |
| 16 bytes (µs) | 4324 | 1898 | 606 |
| 256 bytes (µs) | 62565 | 27349 | 8398 |
| Payload (B/s, 256 bytes) | 4092 | 9360 | 30483 |
| Sketch flash (bytes) | 11716 | 12596 | 12596 |
| Static RAM (bytes) | 7932 | 7940 | 7940 |
| Stress reads passed | 1000 | 1000 | 1000 |
| Unexpected I/O errors / mismatches | 0 / 0 | 0 / 0 | 0 / 0 |

Elapsed times use micros() averaged over 12 successful reads per size,
including Wire overhead, address prefixes and 32-byte chunking. Comparison
and logging are outside the timed interval. Sizes include the application,
diagnostics and CDC. The TWI binary tests both speeds. The SCL waveform,
rise time and repeated START edges were not measured with instruments.
The repeated START path was checked by IADR/START register tests and real
random reads. Early Fast-mode tests produced error 4. Guarding the frame
from START instead of after the first received byte fixed the observed
failure. Three further 1000-read runs at each TWI setting also passed.

## Controlled write test

A separate local fixture saved and verified all 2048 bytes on the PC
before programming. At 100 kHz it XORed byte i of the authorized range
0x00E0–0x011F with 0x81+i, four aligned pages across 0x00FF/0x0100.
Each page used bounded ACK polling. The 64-byte pattern matched. After
restoration the MCU and host compared all 2048 bytes successfully. Neither
published example programs EEPROM data. No user memory dumps are included.

## Regression scope

- Both crystal profiles compiled all 23 sketches in this branch and the
  SD ReadFile example from codex/sd-card (bf3dac9). Both new examples also
  compiled with the software backend on both profiles.
- Including additional local sketches, 65 of 66 builds passed ELF/HEX/BIN
  validation. The separate XPT2046IndependentDiagnostic explicitly rejects
  16 MHz. Its source guard was preserved. The local TFT_eSPI port and the
  ILI9488 setup flag were used for display-specific builds.
- 32 local LLVM/MinGW host test configurations covered timing, ADC, serial,
  SPI/PDCA, display, USB, Wire and register fixtures. Synthetic checks passed
  for DFU, automatic upload and installation. Host simulations do not verify
  the physical peripherals.
- Auto-upload was exercised repeatedly. An early dfu-programmer launch
  returned -2 after successful readback even though the new firmware
  enumerated. The automatic wrapper now checks the same physical path and
  USB IDs for that specific launch result. Failed flashing still aborts.
- Pending physical verification: 12 MHz board, external clock stretching,
  forced stuck lines, latency under concurrent UART traffic, logic-analyzer
  traces, and physical regression of non-I²C peripherals.
