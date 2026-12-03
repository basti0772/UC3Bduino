# TFT_eSPI and SPI PDCA development

This work is split into three committed checkpoints on `codex/spi-dma-tftespi`
and the matching `codex/uc3b-support` branch of basti0772/TFT_eSPI. The starting
core is the tested SPI/ILI9341 development state at 4cd6f54. The TFT fork starts
at 16e3759 (upstream TFT_eSPI 2.5.44).

## Checkpoint 1: Arduino compatibility and compilation

The core defines ARDUINO_ARCH_UC3B centrally in Arduino.h. TFT_eSPI selects a
dedicated processor implementation and the ILI9341 reference setup only for
that macro. Existing processor selections remain available.

Core additions include virtual Print byte dispatch, the owning String subset,
memory-mapped PROGMEM access (including unaligned word reads), yield, native
Arduino types and conversion helpers. Global constructors run after clock/timer
initialization and before setup. Legacy .ctors are called in reverse order and
.init_array in forward order. Firmware does not exit, so destructors registered
through atexit are not run. Exceptions, RTTI, TLS and dynamic linking remain
unsupported. C++98 is retained. The TFT fork conditionally adapts its handful
of C++11 member initializers and constexpr constants for this compiler.

The linker reserves a 4096-byte heap separately from the fixed 1024-byte stack.
Newlib allocation cannot extend beyond this reservation. String allocation
failure produces an empty string. String, malloc and libc calls are foreground
APIs. DMA will use static buffers and will not allocate from this heap.
The link includes only referenced sections of the existing toolchain's libc,
libm and libgcc. No libstdc++ is required. Arduino's size report includes the
reserved heap and stack. Linker assertions and verify_firmware.py check bounds.

CompileSmoke in the TFT fork uses a global TFT_eSPI instance and regular init,
fillScreen, drawPixel, drawLine and text APIs. Native tests cover virtual Print
dispatch, String ownership/copying and unaligned program-memory reads, alongside
the existing GPIO/timing/USB/UART/ADC/SPI/Wire regression suite. Build results
are recorded at the checkpoint commit.

## Board setup

The already tested reference assembly has a 12-MHz crystal and active-low PA23
LED. SPI route 0 is MOSI=PA14, MISO=PA25, SCK=PA15. Display CS=PA16/SS,
DC=PA03/A0, reset=PA04/A1. The setup starts at 1 MHz. BL circuitry was not
specified by the owner and is left unmanaged. The display worked with its
existing backlight wiring in the preceding UC3Bduino_ILI9341 test.

The display's MISO is optional for write-only operation. Touch/SD were reported
disconnected. Those earlier results do not establish TFT_eSPI or PDCA output.

## Next checkpoints

Checkpoint 2 will add the regular TFT_eSPI ILI9341 demo and measured benchmark.
Checkpoint 3 will add optional PDCA transmission, ownership/completion/timeout
tests and a DMA comparison benchmark. Their status is pending until committed
and tested. No TFT_eSPI or PDCA hardware pass is claimed at checkpoint 1.

Hardware references are the [UC3B datasheet](https://ww1.microchip.com/downloads/en/DeviceDoc/doc32059.pdf)
chapters 16/18 and silicon errata, plus the installed official uc3b0256.h and
pdca module header. SPI RX PID=6, TX PID=12, seven channels, 16-bit counters.
The remaining PDCA register, transfer-width and errata details must be verified
before checkpoint 3 implementation.

Checkpoint 1 validation: CompileSmoke PASS with AVR32-GCC/G++ 4.3.2, 16652 bytes flash and 6680 bytes reserved/global SRAM including the 4-KiB heap and 1-KiB stack. ELF/HEX/BIN bounds PASS. All 21 existing Arduino examples compiled and passed layout checks. All 33 native regression test executables PASS. Physical TFT_eSPI output is not yet tested.

## Checkpoint 2: ordinary TFT_eSPI hardware SPI

The regular ILI9341_Test example uses TFT_eSPI init, fillScreen, drawPixel,
drawLine, drawCircle, rectangles, scaled GLCD text and a running counter. It
keeps the existing native SPI implementation. The UC3B-only setSPIFrequency(hz)
method changes the next write transaction when idle. Core divider rounding is
still authoritative. Invalid mid-transaction clock changes are rejected.

The host port test compiles the real processor pushBlock/pushPixels functions
with the real Arduino SPI wrapper and a fake HAL, checking RGB565, byte swapping,
unaligned source data, clock selection and stopping after an injected fault.

Hardware on 2026-12-03: protected automatic upload, readback and CDC return PASS.
Build c12f1f81-be74-4ea6-93f6-79a3023ca08b was independently read over CDC with
SPI error 0. The owner selected the visual acceptance option confirming text,
rectangles, lines/circle, counter and blinking LED. Touch and SD were absent.
The hardware image used 21180 flash bytes and 5740 reserved/global SRAM bytes,
including the 4-KiB heap and 1-KiB stack. No framebuffer was allocated.

| Requested Hz | Calculated Hz | Fill us | 1000 pixels us | 100 rectangles us | Text us |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 1000000 | 1000000 | 6599986 | 402652 | 3491156 | 64321 |
| 4000000 | 4000000 | 5784744 | 360107 | 3061144 | 55804 |
| 8000000 | 6000000 | 5375420 | 338716 | 2845026 | 51540 |
| 12000000 | 6000000 | 5375349 | 338575 | 2845015 | 51506 |

Times are real micros() measurements. Frequencies are calculated from the
confirmed 12-MHz board profile, without physical clock measurement. Polling
and per-byte overhead dominate these baseline results. This is the non-DMA
comparison baseline. All-rotation visual inspection, readback from the TFT,
touch/SD and electrical timing remain unverified. Local evidence is retained
under .scratch/tftespi/stage2-*. No DMA hardware pass is claimed here.

Checkpoint 2 validation: all 21 existing Arduino examples and their protected layouts PASS; all 33 native Core regression executables PASS; TFT_eSPI processor port test PASS; real normal-SPI demo and owner visual acceptance PASS. Checkpoint 3 implementation begins after this commit.
