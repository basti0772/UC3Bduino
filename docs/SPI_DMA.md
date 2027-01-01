# TFT_eSPI and SPI PDCA development

[16 MHz validation](SPI_HARDWARE_VALIDATION.md) found TX-only DMA faster
than the new polling buffer at 8 bytes and above among tested sizes at 4 MHz.
Channel 0, SPI TX PID 12, reload ownership and TXEMPTY completion remain unchanged.
TX-only DMA tolerates discarded RX overruns and drains pending data at completion.
There is no RX channel or paired DMA. Use polling for sensor replies.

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
APIs. DMA uses static buffers and does not allocate from this heap.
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

## Hardware references

Hardware references are the [UC3B datasheet](https://ww1.microchip.com/downloads/en/DeviceDoc/doc32059.pdf)
chapters 16/18 and silicon errata, plus the installed official uc3b0256.h and
pdca module header. SPI RX PID=6, TX PID=12, seven channels, 16-bit counters.
Register/width/errata verification and implementation are described below.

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

Checkpoint 2 validation: all 21 existing Arduino examples and their protected layouts PASS; all 33 native Core regression executables PASS; TFT_eSPI processor port test PASS; real normal-SPI demo and owner visual acceptance PASS. The checkpoint 3 implementation and results follow below.


## Checkpoint 3: optional SPI TX PDCA

The core reserves PDCA channel 0 exclusively from beginDMA() through endDMA().
Channel-0 hardware state indicating use (enable/counters/IRQ mask), or any other
channel selecting SPI TX even when disabled, is rejected.
The implementation leaves other channels, USB interrupts and timer interrupts
alone. Applications must not reconfigure channel 0 or the SPI bus from another
driver/ISR while it is reserved. One foreground SPI/TFT DMA owner is supported.

Verified against the [official UC3B datasheet, 32059L](https://ww1.microchip.com/downloads/en/DeviceDoc/doc32059.pdf),
chapters 16/18 and chapter 31 errata, and installed Atmel uc3b0256.h/pdca_102.h:
seven channels at 0xFFFF0000, 0x40-byte channel stride, SPI TX PID=12, RX PID=6,
16-bit counters, BYTE/HALFWORD/WORD memory increments of 1/2/4. The selected
BYTE mode converts each source byte to the low bits of the peripheral word,
matching an 8-bit SPI frame. Compile-time checks verify the device ABI, including
ISR offset 0x2C. Both HSB/PBA clocks are enabled. IRQ sources are disabled and initial reload counters are zero. The optional
reload queue is documented below. There is no circular mode or RX DMA.

The driver checks both TCR==0 and a freshly sampled SPI TXEMPTY after the counter
read. This ordering avoids mistaking an old empty shifter for completion of a
very short transfer. TX-only reception is discarded; expected RX OVRES is
cleared by reading SR. Mode faults and PDCA TERR remain errors. The same PID is
never duplicated on another channel. Abort disables PDCA, observes the
disable acknowledgement and resets SPI; two NOPs precede stopping SPI as required
by SPI/PDCA errata. Reset/re-enable recovers a stalled TX handshake after TERR.
The channel keeps PID=12 between blocks and is unreserved only at end/abort.

### Core API and ownership

```cpp
SPI.begin();
SPI.beginTransaction(SPISettings(4000000, MSBFIRST, SPI_MODE0));
if (SPI.beginDMA() && SPI.transferDMA(bytes, byteCount)) {
  // bytes must remain valid and unchanged here; CS stays asserted.
  bool sent = SPI.waitDMA(1000);
  // Check sent AND SPI.lastError(). On a failed stop, retain the buffer
  // while SPI.isDMABusy() remains true.
}
SPI.endDMA();
SPI.endTransaction();
```

transferDMA length is **bytes**, not pixels: 0 is a no-op, maximum 65535 per
submission. MSBFIRST and SPI modes 0..3 are supported. Normal polling SPI still
supports LSBFIRST; raw DMA rejects it. SRAM 0x00000004..0x00007FFF and application
flash 0x80002000..0x8003FFFF are allowed, with overflow-safe range checks. Byte
sources may be unaligned. MMIO, null with nonzero length and bootloader flash are
rejected. dmaBufferValid(pointer,bytes) validates the same mapped source ranges;
it cannot establish the size/lifetime of a C++ allocation, which the caller owns.

beginDMA is idempotent for this bus. isDMABusy services completion/fault/deadline;
false means the source is no longer being read. It does not imply a successful
transfer: inspect lastError as well. waitDMA(0) is a non-cancelling poll. Positive
waits use wrap-safe CPU COUNT deadlines plus a stalled-counter guard. Each
submission additionally has its own calculated wire-time deadline plus 100 ms.
Deadlines are restricted to the safe 31-bit COUNT window. endDMA waits within
that transfer deadline; SPI.end cancels an outstanding transfer. A fault resets
SPI, so reinitialize the bus before reuse. Failure to acknowledge PDCA disable
keeps busy/ownership asserted and prevents reusing the source or starting SPI.
The C uc3b_spi_dma_last_fault API retains count/status/channel diagnostics.

Transactions do not manage CS. Wait for DMA before releasing CS or changing DC,
settings or source data. Polling transfers/settings/loopback are rejected while
DMA is active. Foreground-only APIs never globally mask IRQs across a transfer;
only the short clock-mask read/modify/write is protected.

### TFT_eSPI API and memory

```cpp
tft.init();
tft.setSwapBytes(true);              // native uint16_t RGB565 -> high byte first
if (tft.initDMA()) {
  tft.startWrite();
  tft.setAddrWindow(0, 0, 32, 16);
  tft.pushPixelsDMA(pixels, 512);     // length is PIXELS here
  // Application work can run while the final chunk is in flight.
  tft.dmaWait();
  tft.endWrite();
  // tft.lastDMAError() reports a library parameter error or core SPI error.
}
tft.deInitDMA();
```

initDMA(true) is unsupported: software CS is required. The processor port owns
one static 1024-byte staging buffer, no heap, full framebuffer or double buffer.
pushPixelsDMA copies/converts up to 512 RGB565 pixels per chunk, waits between
chunks and returns asynchronously for the last chunk. By return the input has
been copied, so the raw core buffer-lifetime restriction applies to the internal
staging buffer rather than the original image. The library waits before reusing
that staging buffer and before changing CS/DC, including endWrite(). Busy still
includes the SPI shifter. _swapBytes=false matches the ordinary port's pre-swapped
input convention; conversion does not mutate the source.

pushImageDMA(x,y,w,h,data,buffer=nullptr) clips to the viewport, honors datum and
retains the original row stride. Without buffer it preserves source pixels. An
optional buffer must provide space for the clipped RGB565 image in SRAM; no
partial source/destination overlap is accepted. buffer==data allows in-place
clipping. Even with this optional buffer, transmission uses the small internal
staging buffer. Call startWrite/endWrite around image/pixel DMA, as in upstream.

When DMA is enabled, fillScreen/fillRect's pushBlock uses the same PDCA staging
path. It completes before CS release. Ordinary graphics remain usable and use
polling when DMA is disabled. lastDMAError is sticky until DMA is reinitialized;
after hardware faults reset/reinitialize the SPI/TFT session before continuing.
The staging buffer costs 1 KiB even in a linked ordinary TFT build. The benchmark
adds a separate static 1-KiB caller image; there is no 153600-byte framebuffer.

### Programs and installation

Examples in the fork:

- UC3Bduino/CompileSmoke: constructor/API/compiler compatibility.
- UC3Bduino/ILI9341_Test: regular graphics, color sequence, baseline benchmarks,
  live counter and active-low red LED, with DMA disabled.
- UC3Bduino/ILI9341_DMA_Benchmark: polling versus DMA fills, five 200x200
  rectangles and 100 image blocks of 32x16 pixels at requested 1/4/8 MHz.
  At the confirmed 12-MHz PBA the calculated clocks are 1/4/6 MHz. Setup takes
  about 90 seconds; afterward the DMA pattern, counter and LED remain active.

Use the compatible UC3B TFT_eSPI fork with rc4 or the integration core. The original v0.9.0-rc1 lacks these APIs. In a normal
Arduino sketchbook install this fork as libraries/TFT_eSPI (or add the fork ZIP
through the IDE). Remove duplicate TFT_eSPI installations. The compile output
must identify the fork and selected core version. If an old Boards Manager core
shadows the local development core, remove that old UC3Bduino package first or
use the isolated CLI configuration below.

From a checkout of the core branch on this owner's Windows machine:

```powershell
$sketchbook = Join-Path $PWD '.scratch/tftespi/sketchbook'
./scripts/install-arduino-hardware.ps1 `
  -SketchbookPath $sketchbook `
  -ToolchainPath 'C:/Program Files (x86)/Atmel/AVR Tools/AVR32 Toolchain' `
  -DfuToolPath 'C:/Users/admin/AppData/Local/UC3Bduino/tools/dfu-programmer-1.1.0/dfu-programmer.exe' `
  -Osc0Hz 12000000 -LegacyDevice AT32UC3B0256 `
  -UsbVendorId 0x2341 -UsbProductId 0x003e -EnableLegacyAutoUpload
git clone --branch codex/uc3b-support https://github.com/basti0772/TFT_eSPI.git "$sketchbook/libraries/TFT_eSPI"
$config = Join-Path $PWD '.scratch/tftespi/arduino-cli.yaml'
@{ directories = @{
  user = $sketchbook
  data = (Join-Path $PWD '.scratch/tftespi/arduino-data')
  downloads = (Join-Path $PWD '.scratch/tftespi/downloads')
} } | ConvertTo-Json | Set-Content $config
arduino-cli --config-file $config core update-index
$example = "$sketchbook/libraries/TFT_eSPI/examples/UC3Bduino/ILI9341_Test"
$build = Join-Path $PWD '.scratch/tftespi/user-build'
arduino-cli --config-file $config compile --fqbn uc3bduino:avr32:uc3b0256 --build-path $build $example
python tests/verify_firmware.py $build --basename ILI9341_Test.ino
arduino-cli --config-file $config upload --fqbn uc3bduino:avr32:uc3b0256 --port COM8 --input-dir $build $example
```

The shown VID/PID and legacy auto-reset opt-in are this owner's previously
provided local test configuration for the verified AT32UC3B0256/12-MHz/factory
DFU 1.0.2 board. Public core USB defaults remain unconfigured. Other assemblies
must supply their own appropriate USB identity and confirmed clock/device
configuration. On first installation of an auto-reset capable application,
enter factory DFU once and use the protected manual uploader instead:

```powershell
./tools/upload-dfu.ps1 -Firmware "$build/ILI9341_Test.ino.hex" `
  -ToolPath 'C:/Users/admin/AppData/Local/UC3Bduino/tools/dfu-programmer-1.1.0/dfu-programmer.exe' `
  -LegacyDevice AT32UC3B0256
```

Subsequent uploads can use the existing protected automatic CDC-to-DFU path.
Close the serial monitor before uploading. Select the actual COM port (COM8 in
this session), then open the monitor at 115200 baud. No sketch waits for a COM
connection. Replace ILI9341_Test with ILI9341_DMA_Benchmark to build the DMA demo.
User_Setups/Setup_UC3B_ILI9341.h starts at 1 MHz and permits CS/DC/RST overrides;
MOSI/MISO/SCK must follow the core-selected hardware route. TFT_MISO=-1 supports
write-only assemblies. A custom setup can define confirmed TFT_BL/polarity and
UC3B_TFT_ROTATION, with no guessed backlight GPIO.

### Validation and limitations

Native tests exercise DMA length/address overflow and boundaries, unaligned
sources, modes 0..3, MSB/LSB rules, a stale-TXEMPTY race, multi-block ownership,
timeouts with wrapped/frozen COUNT, transfer faults, rejected concurrent bus
operations, stuck disable acknowledgement, cancellation and recovery. The fork
test compiles the actual UC3B processor functions and real SPI C++ wrappers with
a synthetic HAL, covering color bytes, chunk boundaries, asynchronous return,
clipping, source stride/datum and invalid inputs. These are software/MMIO-model
results, not electrical measurements.

The real board runs SPI mode 0, with normal/DMA switching, repeated blocks,
USB CDC, protected automatic DFU upload/readback and a live timer-driven demo.
GPIO/timing/ADC/UART/USB/SPI/Wire host regressions and all existing core example
builds cover the remaining software interfaces. Physical ADC/UART/I2C signals,
SPI modes 1..3, RX DMA, display readback, all rotations, touch/SD, other MCU/clock
profiles, electrical clock/CS timing and other TFT processor backends have not
been hardware-tested here. Foreground iteration counts during DMA are an
availability demonstration, **not CPU utilization percentages**. Payload rates
exclude command overhead in the byte count but include call/setup time in the
measured elapsed time.


## Checkpoint 3 results — 2026-12-03

Final unique hardware build: `cd0e847d-eed0-4b12-8609-eaae00ad376f`. Protected automatic CDC-to-DFU
upload, bootloader/protection checks, mandatory flash readback and application
CDC return PASS. The firmware completed all six benchmark cases and reported
SPI/DMA error 0 with a continuing millisecond counter. The ordinary TFT_eSPI
demo already has owner visual acceptance (checkpoint 2). Owner visual acceptance of
the DMA image/LED was subsequently confirmed in the repeat run below.

Real board micros() results (not simulated). Frequencies are calculated from
the confirmed 12-MHz PBA, not measured with an oscilloscope:

| Mode | Requested Hz | Calculated Hz | Full fill us | Fill payload B/s | 5 rectangles us | 100 image blocks us | Foreground iterations |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| polling | 1000000 | 1000000 | 6730966 | 22819 | 17547275 | 4700450 | 0 |
| DMA | 1000000 | 1000000 | 1242991 | 123572 | 3239381 | 1098794 | 49480 |
| polling | 4000000 | 4000000 | 5917510 | 25956 | 15411140 | 4151417 | 0 |
| DMA | 4000000 | 4000000 | 321495 | 477767 | 839697 | 477717 | 11596 |
| polling | 8000000 | 6000000 | 5508055 | 27886 | 14344897 | 3875286 | 0 |
| DMA | 8000000 | 6000000 | 219256 | 700550 | 573232 | 413029 | 8204 |

At calculated 6 MHz the full-fill comparison is about 25.1x faster with PDCA.
This speedup compares against this port's conservative polling implementation,
not an optimized upstream ESP/STM32 backend. CPU iteration counts are synthetic
foreground work completed during DMA image transfers, not CPU load percentages.
Local raw evidence is .scratch/tftespi/stage3-cdc.log and stage3-upload.log.

Final real AVR32-GCC/G++ 4.3.2 and protected ELF/HEX/BIN layout checks:

| Program | Flash bytes | Global/reserved SRAM bytes |
| --- | ---: | ---: |
| CompileSmoke | 20388 | 7748 |
| ILI9341_Test, DMA disabled | 24872 | 6804 |
| ILI9341_DMA_Benchmark | 26964 | 7832 |
| DMA hardware image with unique build identifier | 26996 | 7832 |

SRAM totals include the reserved 4096-byte heap and 1024-byte stack. The physical
image therefore leaves 24932 bytes outside global/reserved sections; this is
not an additional dynamically expandable heap. The DMA library staging buffer
is 1024 bytes; the DMA benchmark's caller image is another 1024 bytes.

- PASS: all 21 existing core examples rebuilt with the final code and passed
  ELF/HEX/BIN bounds, SRAM layout and undefined-symbol checks.
- PASS: all three TFT_eSPI examples built through normal Arduino discovery and
  passed the same layout checks.
- PASS: 33 native core regression executables, including DMA/MMIO cases, plus
  the fork's processor/SPI-wrapper test. Modes 0..3, RGB565 order, memory bounds,
  stale TXEMPTY, multi-block completion, wrap/frozen timeouts, faults and recovery
  are software-tested. Hardware SPI mode 0 is the physically exercised mode.
- PASS: 51 synthetic DFU host checks, 56 automatic-upload host checks and 48
  installation/package host checks. These counts do not represent physical
  hardware cases. Metadata/source-manifest check: 193 source files, 0.10.0-dev.
- PASS: final automatic hardware upload/readback/CDC and normal/DMA switching.
  Physical ADC/UART/I2C signals, other SPI modes, touch/SD and electrical timing
  remain NOT TESTED as described above. No release assets/index were changed.

Native core checks run from a Visual Studio Developer Command Prompt with
`tests\run-host-tests.cmd`. The fork test compiles tests/uc3b_spi_port_test.cpp
with the core's SPI.cpp and SPI_DMA.cpp, the core/variant/src include paths and
MSVC /W4 /WX /EHsc. Synthetic checks are tests/test_dfu_upload.ps1,
tests/test_auto_upload.ps1, tests/test_packaging.ps1 and tests/check_package.py.
Each checkpoint is committed in both repositories; final branch links:
[UC3Bduino](https://github.com/basti0772/UC3Bduino/tree/codex/spi-dma-tftespi),
[TFT_eSPI](https://github.com/basti0772/TFT_eSPI/tree/codex/uc3b-support).


## Hardware repeat and owner acceptance — 2026-12-03

A fresh uniquely identified build `3146eadf-3bb2-4808-9228-d4bb73943a57` was compiled from
core 3fd9f00 and TFT_eSPI 92ceb41, passed ELF/HEX/BIN bounds and SRAM checks,
and was automatically uploaded on COM8 with mandatory readback. The six
normal/DMA benchmark cases completed. Three successive CDC reports identified
the new build, showed an advancing millisecond counter and SPI/DMA error 0.

The owner selected the acceptance option confirming the TFT_eSPI PDCA DMA
text, red/green/blue rectangles, striped image block, running counter and
blinking red board LED. **DMA hardware output and owner visual acceptance PASS.**

| Calculated SPI Hz | Polling full fill us | DMA full fill us | DMA fill payload B/s |
| ---: | ---: | ---: | ---: |
| 1000000 | 6731771 | 1242859 | 123586 |
| 4000000 | 5917476 | 321450 | 477834 |
| 6000000 | 5508013 | 219169 | 700829 |

Frequencies are calculated from the confirmed 12-MHz board profile, not
electrically measured. Memory remains 26996 flash bytes and 7832 global/reserved
SRAM bytes for this uniquely identified image. No implementation or release
assets were changed by the repeat test. Local evidence is retained in
.scratch/tftespi/dma-retest-3146eadf/{build.log,upload.log,cdc.log,result.json}.


## PDCA reload queue and Plasma_DMA

The optional SPI_HAS_DMA_RELOAD extension adds queueDMA(source,byteCount) and
dmaReleasedBuffers(). There is one current source and one queued source in
PDCA MARR/TCRR. queueDMA starts the source if idle; otherwise it fills the
empty reload slot. A full slot is rejected with UC3B_SPI_BUSY and never
overwritten. Length/range/context checks match transferDMA; zero length is a
no-op. Byte data is sent unchanged, with the caller supplying wire order.

Every successful nonzero transferDMA/queueDMA submission gets the next ticket,
starting at 1 on a freshly claimed beginDMA session. Idempotent beginDMA does
not reset it. dmaReleasedBuffers services hardware progress and returns the
latest ticket whose source is no longer read. Compare tickets with signed
32-bit differences to handle wrap, and track whether each bank is in use
separately (ticket zero is valid after wrap). At most two sources are outstanding.
If sources alias, all tickets using that memory must be released before writes.
Other library DMA calls also consume tickets, so a custom producer must be
the sole stream owner. Normal CPU SPI command transfers do not consume tickets.

Reload state is sampled before the current counter. Once TCRR clears, the old
source is released and the reload source becomes the tracked active source.
Counter zero can release a source before the SPI shifter empties. isDMABusy and
waitDMA still include both queued/current transfers and the final TXEMPTY.
Successful TDIS acknowledgement also releases cancelled sources; a timeout or
error is not successful transmission. A stuck disable retains ownership.
Per-queue deadlines include the remaining current and new queued bytes plus
the existing margin. IRQs stay enabled across rendering and transfers.

The matching TFT_eSPI example is examples/UC3Bduino/Plasma_DMA/Plasma_DMA.ino.
It uses a 256-entry sine LUT, a RGB565 palette, row/column/diagonal caches and
two 5120-byte aligned banks, with no full framebuffer or runtime float math.
TFT_eSPI owns initialization/rotation/address-window/CS; the core streams raw
wire-order banks directly, avoiding the library staging/conversion copy.
MARR/TCRR can switch banks without a CPU stop, CS toggle or window command.
The next frame's first band is rendered while the current final band drains.
The HUD is integrated into the bands and displays measured FPS, render time,
foreground wait and stream throughput. See the example README for contracts,
exact measurement definitions, install/flash commands and limitations.

On the confirmed 12-MHz AT32UC3B0256/ILI9341 assembly, unique firmware
75925ecd-ce72-47b0-8b81-dc9611439c6c passed upload/readback, CDC return and
20 performance reports through frame 105 with error 0: 4.53–4.55 FPS, median
82.687-ms rendering, 220.336-ms complete frame time and 701 decimal kB/s stream
throughput at calculated 6-MHz SPI. Flash 27228 bytes; global/reserved SRAM
20044 bytes including 4-KiB heap and 1-KiB stack. The bank pair is 10240 bytes.
Physical SCK continuity has not been scope/logic-analyzer measured. Owner
visual acceptance of the plasma/HUD remains pending until explicitly recorded.


Plasma regression validation: all 21 existing core Arduino examples rebuilt and
passed protected ELF/HEX/BIN bounds/SRAM/undefined-symbol checks. CompileSmoke,
ILI9341_Test and ILI9341_DMA_Benchmark passed the same real AVR32-GCC 4.3.2
checks with the reload-capable core. All 33 native core regression executables,
the TFT processor port test and the exhaustive plasma kernel test PASS. The
final reload test additionally exercises 32-bit ticket wrap. Packaging metadata
PASS: 0.10.0-dev, 193 source files. Firmware source and the guarded DMA memory
contract were unchanged after the measured hardware run.
