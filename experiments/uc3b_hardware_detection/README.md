# UC3B hardware detection experiment

Standalone bench firmware. **Verified on AT32UC3B0256 revision I at 12 and 16 MHz
after factory DFU and watchdog resets.** Other combinations and cold starts
remain experimental. See [test record](TEST_REPORT.md).
The Arduino core, device-specific uploader and production index are unchanged.
The firmware does not access the EEPROM.

## Boot and identity

The builder narrows the shared linker template to 56 KiB at 0x80002000 and
SRAM [4, 0x4000). The boot key word and first 8 KiB are reserved. SP starts
at 0x4000 before any identification, with the first push below that address.
It reserves 1 KiB for stack, no heap. EVBA stays 512-byte aligned with the
original exception and INT2 USB vectors. No TC interrupt is required here.
Build using the original AVR32 GCC 4.3.2 and UC3B0256 device header as a
common register ABI. No selected frequency or part macro supplies a result.

Read OCD DID with privileged `mfdr 0`. Match the low 28 bits against table
27-27 and decode the high nibble as revision A=0. This distinguishes B0
and B1 without guessing from package pins or USB descriptors. FLASHC.FSR
at 0xFFFE1408 bits 15:13 independently gives FSZ. Report unknown SRAM
if identity and capacity disagree. Read the 15-byte serial at
0x80800204–0x80800212 only for a consistent device, rejecting blank values.
This differs from the DFU configuration word at 0x808001FC. Do not publish
unit identifiers. An inaccessible or unrecognized DID cannot safely establish
the clock limits, so startup fails closed before USB.

| B0 / B1 | DID part fields | FSZ | Flash / SRAM KiB |
|---|---|---:|---:|
| 064 / 164 | 1EEA / 1EEB | 1 | 64 / 16 |
| 0128 / 1128 | 1EE6 / 1EE9 | 2 | 128 / 32 |
| 0256 / 1256 | 1EE4 / 1EE5 | 3 | 256 / 32 |
| 0512 / 1512 | 2050 / 2052 | 5 | 512 / 96 |

The eight non-ES headers agree on INTC, FLASHC, PM, RTC, USBB, WDT bases
and USB interrupt 544. The 512 KiB devices have architecture revision 2
and different peripheral revisions. The common image is a hypothesis.
Exclude engineering samples and revision B (PBA limit, RTC CLKEN,
FGPFRLO and COUNT errata). No generic fuse operations. Existing optional
1200-baud reset is restricted by the repository to 0256 I/J/K, BOOTPROT 3.
Revisions B/F/G have flash fuse errata. Never bypass these guards.

## Clock model

1. Switch MCSEL to RCSYS, clear clock dividers, stop PLL0, configure OSC0
   crystal mode G3 with 16384 slow-clock startup cycles. Switch only after
   OSC0RDY. Use undivided PBA to avoid the RTC prescaler write erratum.
2. Select RCSYS on RTC CTRL with PSEL=3 (/16) and CLKEN. Stop counting,
   set TOP to 0xFFFFFFFF, zero VAL and enable with PCLR. Respect BUSY.
   The factory loader left TOP at 40, too short for the measurement.
   This experiment owns the RTC and discards previous timekeeping state.
   Use transitions of VAL, avoid the lowest prescaler and measure COUNT
   over 140 ticks, five times. Compute Hz as delta × 50 for nominal 112 kHz.
   Require all windows inside a single ±10% band and span ≤2% of mean.
   A timeout or ambiguity stops startup before PLL selection.
3. Set FLASHC.FCR.FWS=1 and check readback. PLL0 DIV=0, OPT=3, COUNT=63.
   MUL is 5, 3 or 2 for 8, 12 or 16 MHz. VCO = 2 × (MUL+1) × OSC0 =
   96 MHz, divided by two for the nominal 48 MHz system and USB clock.
   Wait for LOCK0 before switching. GCLK3 selects PLL0 without division.
4. CDC uses the repository USB implementation. Foreground services COUNT
   at least once per wrap (89.48 s) and accumulates milliseconds since
   PLL start. Live measurement uses the same RTC window and divides by
   the active PLL ratio without switching clocks. It measures the oscillator
   indirectly. The PLL clock values are derived, not externally measured.

Table 28-16 lists 112 kHz at 25 °C and 105–116 kHz across the listed
temperature points. The resulting ideal estimate bias is about −3.45% to
+6.67%. These values do not guarantee accuracy under every voltage,
temperature or calibration condition. Detection assumes one of the three
specified crystals. Other sources can alias a band. Nominal startup plus
measurement budget is about 246 ms (16384/112000 + 5 × 20 ms), excluding
software, edge alignment, lock and enumeration. Actual duration NOT TESTED.
Register polls and measurement windows are bounded. Failure returns to the
startup halt path. Hardware watchdog reset uses the existing reset backend.
Only an external reference can validate USB frequency accuracy.

## Build and verification on Windows

Run from the repository root. Supply authorized decimal or hexadecimal USB
IDs and an AVR32 toolchain bin directory. Build output is ignored by Git.

```powershell
$exp = 'experiments/uc3b_hardware_detection'
$bin = "$env:LOCALAPPDATA/UC3Bduino/tools/atmel-2.4.2-dfu-1.1.0/bin"
$vid = Read-Host 'Authorized USB VID'
$product = Read-Host 'Authorized USB PID'
python "$exp/build.py" --bin "$bin" --vid $vid --pid $product
```

The optional `--legacy-auto` enables the existing guarded GP31 path for
a verified 0256 revision I/J/K and factory 1.0.2 only. The default has no
automatic touch. Never use a 0256 uploader for other parts. Inspect the
ELF, map and HEX. The builder runs the project verifier with tighter limits.
On a confirmed 0256 fixture with BOOTPROT=3 only, enter factory DFU using
BOOT/RESET and run the checked wrapper after reviewing the test record.

```powershell
$tool = Join-Path (Split-Path $bin) 'dfu/dfu-programmer.exe'
$hex = "$exp/build/firmware.hex"
./scripts/upload-dfu.ps1 -Firmware $hex -ToolPath $tool -LegacyDevice AT32UC3B0256 -CheckOnly
# Physical test only, stop on any identity or protection mismatch
./scripts/upload-dfu.ps1 -Firmware $hex -ToolPath $tool -LegacyDevice AT32UC3B0256
```

Factory DFU erase covers the unprotected application region, including
previous application data beyond the new image. Never issue JTAG chip erase,
user-page or bootloader writes. ISP_FORCE is temporarily set by the factory
protocol until launch. A failed operation can require BOOT/RESET recovery.
Use only when this temporary state is acceptable.

## Terminal

115200 baud metadata, DTR asserted, one command per CR/LF line. Each new
connection receives a report ending in `=== END ===`. The two multiline
queries use the same terminator. Run `tests/serial.ps1 -Port COM9 -MHz 16 -Resets 3`
only after confirming the COM port, clock and physical reset authorization.
Adjust the expected clock for other fixtures. No rebuild per crystal.

- `*IDN?`, `SYST:INFO?`, `SYST:MCU?`, `SYST:FLASH?`, `SYST:RAM?`
- `SYST:CHIPID?`, `SYST:REVISION?`, `SYST:SERIAL?`
- `SYST:CLOCK?`, `SYST:CLOCK:XTAL?`, `SYST:CLOCK:CPU?`, `SYST:CLOCK:USB?`
- `SYST:CLOCK:MEASURE?`, `SYST:CLOCK:PLL?`, `SYST:UPTIME?` (ms)
- `TEST:ALL?` checks identity consistency, serial validity, classification
  and clock state. `SYST:RESET` acknowledges, detaches and requests WDT reset.

## References and integration

[AT32UC3B 32059L](https://ww1.microchip.com/downloads/en/DeviceDoc/doc32059.pdf)
§§6–11, 14.8, 14.11, 27.3, 27.6, 28.7, 28.12 and 31.
[AVR32784](https://ww1.microchip.com/downloads/en/DeviceDoc/doc7745.pdf)
§§6–8 describes USB SOF autobaud and improved 1.0.3 detection for B0/B1
rev F and later. No callable ABI guaranteed. §8.3 requires retained notices,
non-endorsement and Atmel product use. No bootloader or ASF code is copied.
See [third-party notices](../../docs/THIRD_PARTY_NOTICES.md).

Before core integration validate every physical target and startup path,
retain a known-clock option and add runtime frequencies to timer, UART,
SPI and Wire configuration. Keep device-specific DFU verification separate
from application identification and preserve each board's linker constraints.
