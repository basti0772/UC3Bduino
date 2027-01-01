## 0.11.0-rc3 · Hardware SPI

Route 2 combines PA29/PA28 with PA15. The [direct MLX90393 example](MLX90393.md)
passed two 100,000-read runs at a calculated 8 MHz on the 16 MHz board.
[Benchmarks and limits](SPI_HARDWARE_VALIDATION.md) cover block transfers,
TX DMA and a one-second 500 Hz capture. Windows may require manual DFU recovery.

Windows x64 assisted setup is unchanged. The package now includes 26 examples.

# UC3Bduino 0.11.0-rc2 · release candidate

Windows x64, Arduino IDE 2.x and AT32UC3B0256 with 12 or 16 MHz OSC0.
Install the source core and run [PowerShell setup](INSTALL_ARDUINO_WINDOWS.md).
The first run obtains verified originals. Subsequent installs reuse checked local
tools. No Python, unshield, compiler installation or PATH changes are required.
Select 0.10.0-rc4 for rollback and follow its external tool instructions.
The 24 examples include hardware and software Wire options, SPI DMA and experimental
read-only SD. No hardware API or upload protection changed. WinUSB, authorized USB
IDs and automatic reset remain separate board-specific steps. Review the
[distribution limits](DISTRIBUTION_LICENSES.md) and [notices](THIRD_PARTY_NOTICES.md).
A fresh Windows 11 IDE graphical session remains unverified.

## Changes since 0.10.0-rc4

The Windows setup verifies original downloads and extracted files, reports missing
tools before compiling and supports offline reuse. The source core adds the
experimental read-only FAT16/32 library. Select the fitted crystal before compiling.
The standalone [hardware detector](https://github.com/basti0772/UC3Bduino/tree/v0.11.0-rc2/experiments/uc3b_hardware_detection)
fixes a short RTC period inherited from DFU. One image passed USB, 17 SCPI
commands, three resets and repeat upload on both 12 and 16 MHz revision I boards.
Build locally with authorized USB identifiers. No preconfigured firmware,
compiler, driver or third-party binary is redistributed. 8 MHz hardware,
other variants and cold starts remain unverified. These results do not
enable automatic clock selection in Arduino.

## First use

Follow the [English quick start](https://github.com/basti0772/UC3Bduino/blob/v0.11.0-rc2/README.md)
or Windows guide above. Run Setup from the installed platform so the matching
tool manifest is present. Start with Blink and manual factory DFU. Do not
change boot protection to bypass a failed upload check.

## Historical 0.10.0-rc4

Wire now defaults to hardware TWI (PA09 SCL, PA10 SDA). The board menu also offers Software GPIO.
Hardware supports 100 and 400 kHz targets. Empty hardware writes return error 4.
Use a one-to-three-byte prefix for combined reads. Read probes may consume a byte.
See [Wire](WIRE.md) and [hardware results](../PROJECT_STATUS.md).
Re-run the setup script for the new version and select the correct crystal.

## Previous automatic upload support

With auto-upload enabled, USB CDC starts before setup() even for empty sketches.
Explicit SerialUSB.begin() keeps an existing connection. An empty 16 MHz
sketch passed manual DFU followed by automatic upload and CDC reconnection.
Manual-only installations retain their previous startup behavior.

Select the fitted crystal in Tools → Quarzfrequenz. The default remains 12 MHz. For 16 MHz use `uc3bduino:avr32:uc3b0256:osc0=16MHz` and bootstrap via manual factory DFU. Optional automatic upload now supports both crystals with confirmed factory DFU 1.0.2. A 16 MHz USBSerialSCPI upload via the Arduino CLI passed automatic reset, readback and SCPI queries. CPU and OSC0 settings now follow the same selection. UART uses fractional divisors when needed. The development build of USBSerialSCPI passed DFU readback and USB queries on a 16 MHz AT32UC3B0256.

## Earlier display support

- Separate UC3Bduino_ILI9341 0.1.0 library with RGB565 geometry, original 5x7
  font, 64-byte block writes, bounded errors and no heap/framebuffer.
- ILI9341Test demo with editable BoardConfig.h, inactive touch/SD/external chip
  selects, color sequence, shapes, text, animation and optional CDC benchmarks.
- Existing hardware SPI APIs retained, with an explicit alternate route and
  tests for both variants, all modes and PBA-derived divider rounding.
- Arduino library discovery adapter for GCC 4.3.2 diagnostics and native Windows
  argument preservation. No external graphics dependency.

Index URL for Arduino IDE 2.x

`https://raw.githubusercontent.com/basti0772/UC3Bduino/boards-manager/package_uc3bduino_index.json`

Board **UC3Bduino AT32UC3B0256**, FQBN `uc3bduino:avr32:uc3b0256`. Includes GPIO, timing, UART, ADC, native USB CDC, SPI and hardware Wire with a GPIO fallback. The red D1 is active-low on PA23. Configure authorized USB application IDs locally to enable CDC. The default upload uses manual factory DFU with image, target, boot-protection and readback checks.

Validation for this change includes 21 real AVR32-GCC 4.3.2 example builds with
ELF/HEX/BIN and protected memory-layout checks, plus native protocol/regression
tests. Hardware follow-up on 2026-12-03 passed two protected automatic uploads,
current-build CDC identification and the real four-rate benchmark. The owner
confirmed the displayed image, movement, counter and blinking LED. Measured
fill times were 5.732 / 4.913 / 4.504 s at calculated 1 / 4 / 6 MHz SPI.
Full measurements and remaining checks are in ILI9341.md. Physical SPI clock
measurement and rc2 IDE GUI remain NOT TESTED. Verify signal assignments and
backlight requirements for each assembly.
Historical internal loopback/USB/DFU evidence is documented separately in SPI.md.
The earlier intermittent Windows CDC reopening/descriptor failure remains open.

The project distributes its original sources and retained notices under their respective licenses. AVR32 GCC/G++ 4.3.2 and compatible Binutils are separate prerequisites. The setup helper verifies the original dfu-programmer 1.1.0 upstream Windows x64 archive by size and SHA-256.
