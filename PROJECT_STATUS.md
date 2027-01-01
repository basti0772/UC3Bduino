# UC3Bduino project status

## 0.11.0-rc3 · Hardware SPI

Route 2 combines PA29/PA28 with PA15. The [direct MLX90393 example](docs/MLX90393.md)
passed two 100,000-read runs at a calculated 8 MHz on the 16 MHz board.
[Benchmarks and limits](docs/SPI_HARDWARE_VALIDATION.md) cover block transfers,
TX DMA and a one-second 500 Hz capture. Windows may require manual DFU recovery.

## 0.11.0-rc2 · Windows x64

PRs #14, #15 and #16 form one cumulative history. Use the source-only
core with verified [local setup](docs/INSTALL_ARDUINO_WINDOWS.md).
See the [license review](docs/DISTRIBUTION_LICENSES.md) and [test record](docs/TESTING.md).
The 16 MHz EEPROM fixture passed five uploads, CDC and hardware TWI at both speeds.
Physical rc2 display and SD regression and a fresh Windows GUI session remain open.
The separate [detector](https://github.com/basti0772/UC3Bduino/tree/main/experiments/uc3b_hardware_detection)
passed on 12 and 16 MHz revision I fixtures using identical firmware.
Arduino sketches still require the fitted crystal selection.

## Historical milestones

## Stage 2 · 0.11.0-rc1 private staging

Based on PR #14 (d3d77da). See [private installation](docs/INSTALL_ARDUINO_WINDOWS.md) and [tool review](docs/TOOLCHAIN.md). Windows x64 CLI testing covered isolated downloads, both crystals, corrupted core rejection, upgrade from rc4, removal and reinstall. No hardware commands. Production remains on rc4. Keep generated feeds private. Resolve exact source and license obligations, verify the IDE on a fresh VM and arrange separate board acceptance before promotion.

## Stage 1 baseline

**Integration 0.11.0-dev · Published 0.10.0-rc4 · Target AT32UC3B0256**

The integration combines the rc4 core and the existing experimental
UC3Bduino_SD 0.1.0 library. It does not publish a release or install a compiler.
The public index still points to rc4. See [the roadmap](ROADMAP.md) and
[agent handover](AGENTS.md). Use [Wire setup](docs/WIRE.md) for I²C.

## Integration baseline

- `main` (6224fff) contains only the initial README. PRs #1 through #9 target
  main and form the cumulative bootstrap → clock/GPIO → Arduino → timing →
  UART → DFU → USB → packaging → ADC sequence. Their heads are ancestors
  of boards-manager. Do not replay each patch.
- `boards-manager` (2afcce6) includes the ILI9341 branch, SPI TX PDCA
  (4c60fb5), both crystal profiles (6731627, PR #11 against SPI DMA), the
  rc1–rc3 upload work and hardware TWI (40e2806, merged PR #13).
- The rc3 package (cc15c64 index) uses software Wire. rc4 adds default hardware
  TWI, selectable GPIO fallback, two diagnostics, bounded recovery and a CDC
  return check for launch-only DFU disconnects after verified readback.
- PR #12 (bf3dac9) adds read-only SD on top of #11. Its independent changes
  are integrated here by ancestry. The only overlap requiring resolution
  was README.md. Older open PRs remain for the maintainers to reconcile.

## Evidence and limits

Historical board evidence covers 12 MHz Blink, protected DFU, USB CDC,
SPI loopback and display output. The [SPI DMA report](docs/SPI_DMA.md)
separates measurements and visual acceptance. [SD](arduino/hardware/uc3bduino/avr32/libraries/UC3Bduino_SD/README.md)
has one 12 MHz shared-SPI JPEG read. Other cards and 16 MHz SD remain experimental.
External UART, ADC accuracy, alternative routes and unsupported combinations
need bench verification. Use [the test log](docs/TESTING.md) to distinguish
integration builds from previous hardware sessions. No board access is needed
for the consolidation tests.

## Historical hardware TWI results

### AT32UC3B0256, 16 MHz, factory DFU 1.0.2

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

## Historical rc4 regression scope

- Both crystal profiles compiled all 23 rc4 sketches and the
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
