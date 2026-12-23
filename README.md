# UC3Bduino

[Deutsch](README_DE.md) · [Board and pins](docs/BOARD_REFERENCE.md) · [Test evidence](PROJECT_STATUS.md) · [Roadmap](ROADMAP.md)

UC3Bduino lets you build Arduino sketches for the **AT32UC3B0256** with the
AVR32 GCC toolchain and upload them through the factory USB DFU bootloader.
The core targets Arduino IDE 2.x and Arduino CLI on Windows x64. It supports
**12 MHz** (default) and **16 MHz** crystals on OSC0. Other UC3 devices are
outside the supported target set.

| Distribution | Contents |
|---|---|
| Boards Manager **0.10.0-rc4** | Published release candidate with hardware Wire, display support and optional automatic upload |
| Source **0.11.0-rc1** | Unreleased integration with the experimental read-only SD library and packaging checks |

## Private Boards Manager test · 0.11.0-rc1

[Prepare a local feed](docs/INSTALL_ARDUINO_WINDOWS.md) from verified Microchip
and dfu-programmer downloads. No prior AVR32 installation is required.
The feed builder needs Python and unshield. Once prepared, add the loopback
URL in IDE 2.x, install UC3Bduino, choose the board and crystal, then verify
Blink. WinUSB and optional USB identity configuration remain local.
Keep the feed private pending [distribution review](docs/TOOLCHAIN.md).
The following public instructions still apply to rc4.

## Get Blink running

1. Install [Arduino IDE 2.x](https://www.arduino.cc/en/software/). Open **File → Preferences → Additional Boards Manager URLs** and add the following URL.

   `https://raw.githubusercontent.com/basti0772/UC3Bduino/boards-manager/package_uc3bduino_index.json`

2. In **Boards Manager**, install **UC3Bduino 0.10.0-rc4**. Select **UC3Bduino AT32UC3B0256** and set **Tools → Quarzfrequenz** to the fitted crystal. Avoid a second copy of this core under sketchbook hardware.
3. Separately install the **AVR32 GNU Toolchain for Windows** with the device headers and Binutils. Use the [Microchip archive](https://www.microchip.com/en-us/tools-resources/archives/avr-sam-mcus) and check the [toolchain requirements](docs/TOOLCHAIN.md). The tested compiler is AVR32 GCC/G++ 4.3.2. The 8-bit AVR compiler cannot target this chip.
4. Close the IDE. Run the following in PowerShell, replacing the example toolchain directory with your own. The setup checks the compiler and uses an existing dfu-programmer 1.1.0 or downloads the verified upstream Windows package. Use `-DfuToolPath` for a local copy. Repeat setup for each newly installed platform version.

```powershell
$platform = Join-Path $env:LOCALAPPDATA 'Arduino15/packages/uc3bduino/hardware/avr32/0.10.0-rc4'
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "$platform/tools/setup-boards-manager.ps1" -ToolchainPath 'C:\Tools\avr32'
```

5. Restart the IDE. Open **File → Examples → UC3BduinoExamples → Blink** and click **Verify**. The reference board uses active-low LED D1 on PA23. A successful upload should toggle it every 500 ms.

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
assembled HAL and linker layout. Browse [examples](examples/), [bundled libraries](arduino/hardware/uc3bduino/avr32/libraries/),
[architecture](docs/ARCHITECTURE.md), [packaging](docs/PACKAGING.md) and
[troubleshooting](docs/TROUBLESHOOTING.md).

## License

UC3Bduino is distributed under the [MIT license](LICENSE). External compiler,
device headers, tools and libraries have separate terms. Review [third-party
components](docs/THIRD_PARTY.md) and retain the [required notices](docs/THIRD_PARTY_NOTICES.md).
