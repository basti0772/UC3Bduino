# UC3Bduino

[![Release](https://img.shields.io/github/v/release/basti0772/UC3Bduino?include_prereleases)](https://github.com/basti0772/UC3Bduino/releases)
[![CI](https://github.com/basti0772/UC3Bduino/actions/workflows/build.yml/badge.svg?branch=main)](https://github.com/basti0772/UC3Bduino/actions/workflows/build.yml)
[![License](https://img.shields.io/badge/license-MIT-176960)](LICENSE)

[Project site](https://basti0772.github.io/UC3Bduino/) · [Quick start](docs/GETTING_STARTED.md) · [Downloads](https://github.com/basti0772/UC3Bduino/releases) · [Report an issue](https://github.com/basti0772/UC3Bduino/issues/new/choose)

[Deutsch](README_DE.md) · [Board and pins](docs/BOARD_REFERENCE.md) · [Test evidence](PROJECT_STATUS.md) · [Roadmap](ROADMAP.md)

UC3Bduino lets you build Arduino sketches for the **AT32UC3B0256** with the
AVR32 GCC toolchain and upload them through the factory USB DFU bootloader.
The core targets Arduino IDE 2.x and Arduino CLI on Windows x64. It supports
**12 MHz** (default) and **16 MHz** crystals on OSC0. Other UC3 devices are
outside the supported target set.

## 0.11.0-rc3 · Hardware SPI

Route 2 combines PA29/PA28 with PA15. The [direct MLX90393 example](docs/MLX90393.md)
passed two 100,000-read runs at a calculated 8 MHz on the 16 MHz board.
[Benchmarks and limits](docs/SPI_HARDWARE_VALIDATION.md) cover block transfers,
TX DMA and a one-second 500 Hz capture. Windows may require manual DFU recovery.

## Install with Boards Manager

Use **0.11.0-rc3** for assisted Windows setup. Keep **0.10.0-rc4** as a fallback.
If rc3 is missing, refresh the index or use the [release index](docs/INSTALLATION.md).

```text
https://raw.githubusercontent.com/basti0772/UC3Bduino/boards-manager/package_uc3bduino_index.json
```

1. Install [Arduino IDE 2.x](https://www.arduino.cc/en/software/). In **File → Preferences**, add the URL above to Additional Boards Manager URLs.
2. Install **UC3Bduino** in Boards Manager. For rc4 follow the [external AVR32 setup](docs/INSTALL_ARDUINO_WINDOWS.md).
3. After installing rc3 close the IDE and run the following in PowerShell. Setup verifies the original downloads and reuses local tools across upgrades. No Python required.

```powershell
$platform = Join-Path $env:LOCALAPPDATA 'Arduino15/packages/uc3bduino/hardware/avr32/0.11.0-rc3'
powershell.exe -NoProfile -ExecutionPolicy RemoteSigned -File "$platform/tools/Setup-UC3Bduino.ps1"
```

4. Restart the IDE, select **UC3Bduino AT32UC3B0256** and set **Tools → Quarzfrequenz** to the fitted crystal. Avoid duplicate cores under sketchbook hardware.
5. Open **File → Examples → UC3BduinoExamples → Blink** and verify. Reference LED D1 on PA23 is active low. See upload instructions below.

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

Includes UC3BduinoExamples, UC3Bduino_ILI9341 and experimental read-only
UC3Bduino_SD. SPI and Wire are part of the core. See [distribution terms](docs/DISTRIBUTION_LICENSES.md).

### Manual upload

Check the chip marking and [board wiring](docs/BOARD_REFERENCE.md) first.
For the original B0/B1 boot configuration, hold PA13 low during external reset,
release reset and wait for USB DFU before releasing PA13. Windows should show
`03EB:2FF6` with WinUSB. Use **Upload**. Factory DFU needs no COM port.
Use the legacy target confirmation only when you have verified the chip.
The uploader checks the application range, target, boot protection and readback.
Keep the first 8 KiB intact. Follow the [DFU guide](docs/DFU_UPLOAD.md) if a check fails.

### Automatic USB upload (opt-in)

For a confirmed compatible revision with factory DFU **1.0.2**, configure
authorized USB IDs and `-LegacyDevice AT32UC3B0256 -EnableLegacyAutoUpload`.
Bootstrap once by manual DFU with the new firmware, then select the CDC port.
The 1200-baud DTR transition sets nonvolatile GP31 until successful DFU launch.
An interrupted upload can leave the board in DFU. See the [setup commands](docs/INSTALL_ARDUINO_WINDOWS.md)
and [automatic upload and recovery](docs/AUTO_UPLOAD.md). Default USB IDs are zero.
The application will only enumerate as CDC with configured IDs.

## Hardware detection

The [standalone diagnostic](docs/HARDWARE_DETECTION.md) identifies the chip and OSC0
before starting USB. The same image passed on 12 and 16 MHz hardware.
The IDE selection still controls the sketch clock, memory map and upload target.

![Logical signal map for both OSC0 configurations](site/pins.svg)

| Status | Coverage |
|---|---|
| Hardware Tested | AT32UC3B0256, Blink, USB CDC, DFU, SPI/PDCA display path, hardware Wire, standalone 12/16 MHz detection on reference fixtures |
| Build Tested | Bundled examples at both clocks, UART and ADC APIs |
| Experimental | Read-only SD, TFT_eSPI compatibility, detector on other parts and 8 MHz |
| Planned | Runtime clock selection across the Arduino core |
| Not Supported | Other IDE targets, SD writes, bootloader replacement |

See [hardware scope](docs/SUPPORTED_BOARDS.md), [test history](docs/TESTING.md)
and [contribution guide](CONTRIBUTING.md) for precise limits.

## What the core provides

| Area | API and examples | Evidence and limitations |
|---|---|---|
| [GPIO](docs/GPIO.md) and [time](docs/TIMING.md) | Digital I/O, pull-ups, millis, micros, delays, Blink | Reference LED tested. Verify custom wiring and timing independently. |
| [UART](docs/SERIAL.md) and [ADC](docs/ADC.md) | HardwareSerial, Print, 10-bit analogRead | Experimental external UART and analog measurements. Configure the UART route first. |
| [Native USB](docs/USB_CDC.md) | SerialUSB, USBSerialEcho, automatic reset | Board tests on both crystal profiles. Reconnect behavior depends on the USB host. |
| [SPI](docs/SPI.md) and [TX DMA](docs/SPI_DMA.md) | SPI master, PDCA transfers, ILI9341Test | Internal loopback and reference display tests. Alternative routes and other devices are experimental. |
| [Wire](docs/WIRE.md) | Hardware TWI at 100/400 kHz targets, optional GPIO backend | AT24C16B tested at 16 MHz. 12 MHz hardware and physical SCL timing remain unverified. |
| [SD](arduino/hardware/uc3bduino/avr32/libraries/UC3Bduino_SD/README.md) | UC3Bduino_SD, ReadFile | Experimental, source only. FAT16/32, root 8.3 names, read-only. One 12 MHz card and display setup tested. |

Wire uses PA09/SCL and PA10/SDA with external pull-ups. These pins overlap SPI chip selects NPCS2/3.
Select **Tools → Wire (I2C)** to switch backends. Hardware probes using a byte read
may consume data. The core implements an Arduino API subset with C++98 and
limited SRAM. Check [compatibility and testing](docs/TESTING.md) before relying on
third-party libraries. The [ILI9341 driver](docs/ILI9341.md) is bundled. TFT_eSPI
requires a separate compatible port.

## Develop from source

Use [the sketchbook installer](docs/INSTALL_WINDOWS.md) in a fresh sketchbook
to test the development version. The board identifier is `uc3bduino:avr32:uc3b0256`.
Append `:osc0=16MHz` for a 16 MHz board. A raw checkout alone lacks the
assembled HAL and linker layout. Try the [minimal USB SCPI sketch](experiments/USBSerialSCPI/USBSerialSCPI.ino) with configured USB IDs. Browse [examples](examples/), [bundled libraries](arduino/hardware/uc3bduino/avr32/libraries/),
[architecture](docs/ARCHITECTURE.md), [packaging](docs/PACKAGING.md) and
[troubleshooting](docs/TROUBLESHOOTING.md).

## License

UC3Bduino is distributed under the [MIT license](LICENSE). External compiler,
device headers, tools and libraries have separate terms. Review [third-party
components](docs/THIRD_PARTY.md) and retain the [required notices](docs/THIRD_PARTY_NOTICES.md).
