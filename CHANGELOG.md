# Changelog

## 0.11.0-rc3

- Add SPI route 2, idle route selection, clock and error queries and full-duplex buffers.
- Add SPI_AlternativePins and MLX90393_HardwareSPI with measurement and timing commands.
- Preserve the rc2 distribution entry and previous upload checks.

## Standalone diagnostics and documentation (0.11.0-rc2)

Added a runtime device and crystal probe, RTC handoff fix, dual-clock bench record, project site and installation guides. Arduino APIs and fixed profiles are unchanged.

## 0.11.0-rc2 — source-only candidate

- Add per-user PowerShell setup with verified original downloads, raw Deflate extraction and offline reuse.
- Preserve external compiler configuration and prior index entries.
- Verify archive contents, local tool fingerprints, upgrade recovery and both clock profiles.
- Document licensing, Windows 11 acceptance and release gates. Hardware APIs unchanged.

## 0.11.0-rc1 — private staging only

- Build the UC3B0256 compiler subset and dfu-programmer from hash-pinned originals.
- Resolve both Arduino dependencies at runtime and retain developer overrides.
- Exercise a damaged update, upgrade, removal, reinstall and both oscillator profiles.
- Leave the public rc4 feed and hardware protection logic intact.

## 0.11.0-dev — repository consolidation (unreleased)

- Integrate the existing experimental UC3Bduino_SD 0.1.0 read-only library and ReadFile example.
- Add bilingual setup, handover notes, release history checks and a local-only development package preview.
- Preserve the rc4 core, API, upload safeguards and published index.

## 0.10.0-rc4 — hardware I²C

- Default Wire to polling TWI on PA09/PA10. Keep GPIO via the board menu.
- Add bounded SDA recovery, 400 kHz target, combined reads, register diagnostics and read-only EEPROM benchmarks.
- After verified DFU flash, check CDC on the same USB path for a launch-only disconnect (exit -2). Other failures still abort.
- Empty TWI writes return 4. A combined read accepts 1–3 address bytes. See [migration notes](docs/WIRE.md).

## 0.10.0-dev — TFT_eSPI and optional SPI TX PDCA

- Add a one-buffer PDCA reload queue and source-release tickets for zero-copy
  ping-pong streams. The TFT_eSPI Plasma_DMA example uses integer LUT rendering,
  two small banks, one address window per frame and an integrated performance HUD.

- Add global constructor startup, bounded 4-KiB libc heap, virtual Print byte
  dispatch, owning String subset and flash helpers for AVR32-GCC 4.3.2/C++98.
- Integrate the matching basti0772/TFT_eSPI development fork with a confirmed
  ILI9341 setup and ordinary graphics/benchmark example. Owner visual acceptance
  passed for the normal hardware-SPI demo.
- Add optional foreground SPI TX PDCA, source bounds/ownership, complete-shifter
  checks, deadlines, cancellation and errata recovery. TFT_eSPI uses a static
  1-KiB staging buffer and supplies a polling/DMA comparison benchmark.
- Record per-checkpoint builds, software regressions and real-board timing in
  docs/SPI_DMA.md. Published 0.9.0-rc1 assets/index remain unchanged.

## 0.9.0-rc2 preparation

- Add the separate UC3Bduino_ILI9341 library, original bitmap font, clipped RGB565
  drawing and an editable ILI9341Test demo with optional CDC benchmarks.
- Keep the existing SPI HAL/API and add explicit alternate routing, divider and
  route tests. Preserve bounded polling and GPIO-controlled chip selects.
- Adapt GCC 4.3.2 missing-header diagnostics for Arduino library discovery.
- Prepare an isolated development package. A subsequent connected-display test
  passed two protected automatic uploads, CDC identification, real benchmarks
  and owner-confirmed image/animation/counter/LED output. Electrical timing,
  all-rotation hardware checks, touch and SD remain unverified.

## 0.9.0-rc1 — Arduino Boards Manager release candidate

- Windows x64 package for the 12 MHz reference board, external compiler setup and verified dfu-programmer download. The IDE offers explicit legacy DFU target confirmation.

- Stage 10: foreground Wire master using GPIO software I2C, external pull-ups,
  address/data NACK reporting, real repeated START, 32-byte buffers and bounded
  stretching/timeouts. Adds SDA=PA10/SCL=PA09 without renumbering existing pins.
  Native TWI offload and external I2C device validation remain unimplemented/untested.
- Stage 9: original SPI master HAL and Arduino SPI API, PBA-derived clock,
  modes 0–3, software LSB-first, byte/word/buffer transfers and bounded waits.
  Adds MOSI/MISO/SCK/SS logical pins without renumbering existing pins.
  SPILoopback passed 25 internal hardware cases; external SPI devices untested.
- Stage 8.5 reference fixes: 12 MHz crystal default, PA23 active-low LED, native
  DFU location discovery, and advancing USB FIFO byte accesses. Physical Blink,
  protected DFU flash/readback, CDC enumeration and TX passed on AT32UC3B0256.
- Stage 8.9: optional 1200-baud/DTR touch, acknowledged close and bounded delay,
  watchdog reset, and separately gated legacy factory DFU GP31 entry. This backend
  is off by default and requires accepting nonvolatile ISP_FORCE recovery state.
- AutoUpload and unique-build Test-AutoUpload scripts reuse the protected DFU
  uploader, with physical USB location matching, bounded waits, firmware file
  locking and native error propagation. Opt-in Arduino upload recipe included.
- Portable touch/boot safety and host lifecycle tests added. Repeated automatic
  hardware cycles passed on the AT32UC3B0256 revision I / 12 MHz reference board.
  Repeated Windows 1200-baud settings preserve the acknowledged reset countdown.
  Cold-reconnect behavior remains unresolved.

## 0.8.0-dev — unreleased development snapshot

- Stage 8: lazy, blocking 10-bit ADC HAL and `analogRead(A0..A7)`, with
  PBA-derived clock, bounded waits and reset/retry on timeout. Failures return -1.
- Shared pin descriptions add ADC channel/mux metadata. D0 retains its configured
  pad and aliases an A-pin when appropriate; A-pins also support digital GPIO.
- AnalogRead and AnalogMultiChannel examples support SerialUSB or HardwareSerial.
- External ADVREF/electrical limits, channel switching, accuracy and pending board
  tests documented. No analogReference, DMA, background sampling or floating point.
- Installer/source package includes the new HAL/examples; ADC host tests join CI.
  No physical ADC/USB/UART pass is claimed.

## 0.7.0-dev — unreleased development snapshot

- Windows installer detects the Arduino sketchbook, validates the external AVR32
  toolchain and pins the local DFU tool path. Existing installations are preserved.
- Installed examples appear under the board's UC3BduinoExamples library.
- Compile-only smoke tests, PnP-only diagnostics and checksum-verified optional
  dfu-programmer download; no implicit upload or driver installation.
- Version macros, source archive/checksums, Windows installation instructions,
  troubleshooting and hardware test checklist.
- Static packaging and native host tests in CI. AVR32 builds remain local.
- Existing GPIO, timing, HardwareSerial, protected factory DFU upload and native
  USB CDC code retained. Physical board/USB tests remain pending.

Earlier platform milestones were development work, not published releases:

| Platform milestone | Implemented functionality |
| --- | --- |
| Stage 1–2.5 | AVR32 build/startup, GPIO, minimal Arduino core |
| Stage 3 | millis/micros/delay/delayMicroseconds |
| Stage 4 | HardwareSerial and decimal Print |
| 0.5.0 (Stage 5) | Protected application layout and factory DFU upload wrapper |
| 0.6.0 (Stage 6) | SerialUSB / USB CDC ACM |

Versioning follows Semantic Versioning: `0.x` is experimental development;
`-dev` denotes an unreleased snapshot. Changes during `0.x` may break APIs or
configuration; record them here. `1.0.0` is reserved for the first stable,
hardware-validated core. Keep `VERSION`, platform/library metadata and
`UC3BduinoVersion.h` synchronized (`tests/check_package.py` enforces this).
The board identifier remains **uc3bduino:avr32:uc3b0256**.
