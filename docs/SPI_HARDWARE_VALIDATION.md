# Direct MLX90393 validation · 0.11.0-rc3

AT32UC3B0256, 16 MHz crystal, factory DFU 1.0.2, AVR32 GCC 4.3.2 and Arduino CLI 1.6.0.
Direct PA24 CS, route 2, no channel selector. The previous working SCPI firmware
used private controller access at 500 kHz. Its good counter increased by 118
without errors at 100 ms intervals. For the controlled baseline we adapted only
the pad map of the rc2 SPI driver. Its 1,000 reads took 227..254 us (234.190 us mean)
with zero mismatches. The new block path checks context and bus ownership once,
reads every RDR, waits for TDRE and RDRF per byte and checks TXEMPTY at the end.
The scalar, word and DMA paths retain their existing timing policy.

## External mode 3, five-byte RR of register zero

The firmware reported CPU/HSB/PBA/PBB at 16 MHz each and USB at 48 MHz.
OSC0 drives the main clock, CKSEL dividers are off, PLL1 serves USB at 3x
(4x on 12 MHz). Rates below derive from PBA and CSR0.SCBR. No scope or independent
frequency reference was available. Times include GPIO CS and software, using
unsigned micros() deltas. There was no terminal output in the timed loop.

Requested Hz | Configured Hz | SCBR | Reads | Errors | Min / mean / max us
---:|---:|---:|---:|---:|---
50000 | rejected | 320 required | 0 | – | –
100000 | 100000 | 160 | 1000 | 0 | 500 / 504.711 / 526
250000 | 250000 | 64 | 1000 | 0 | 247 / 250.133 / 273
500000 | 500000 | 32 | 1000 | 0 | 162 / 167.025 / 188
1000000 | 1000000 | 16 | 1000 | 0 | 116 / 119.285 / 142
2000000 | 2000000 | 8 | 1000 | 0 | 97 / 97.825 / 122
4000000 | 4000000 | 4 | 1000 | 0 | 88 / 90.491 / 115
6000000 | 5333333 | 3 | 1000 | 0 | 88 / 90.436 / 114
8000000 | 8000000 | 2 | 1000 | 0 | 78 / 80.827 / 104
10000000 | 8000000 | 2 | 1000 | 0 | 78 / 80.847 / 104
8000000 | 8000000 | 2 | 100000 | 0 | 78 / 80.815 / 106

All nine accepted settings returned plausible raw TXYZ after the read test.
Each RR checked the masked idle status and 0x007C. Two separate 100,000-read
runs at 8 MHz completed with zero detected errors (first mean 80.812 us).
The one cumulative configuration error came from the deliberate 50 kHz rejection.
No additional timeouts, overruns, unexpected reset, USB loss or memory symptoms
were observed during the runs. No heap instrumentation or external watchdog.
Static RAM in the final diagnostic build was 14,940 bytes.

## Internal loopback, 4 MHz

16 repetitions per size and path. Byte and buffer results checked against the
input pattern. DMA checks controller completion only. All error counts zero.
All four modes and both bit orders passed the word check. No electrical claim
for alternate modes or individual edges. No independent software SPI driver
was needed for this working hardware reference. CPU occupancy was not measured.
Overhead includes bus gaps, interrupts and timer calls beyond 2 us per byte.

Bytes | Scalar mean us | Old buffer mean us | New buffer min / mean / max us | New kB/s | Excess us | TX DMA mean us
---:|---:|---:|---:|---:|---:|---:
1 | 34.94 | 37.12 | 35 / 37.00 / 60 | 27.0 | 35.00 | 81.31
2 | 52.94 | 63.69 | 43 / 43.00 / 43 | 46.5 | 39.00 | 82.81
4 | 98.75 | 109.12 | 58 / 59.50 / 82 | 67.2 | 51.50 | 83.12
8 | 186.19 | 206.25 | 88 / 91.31 / 113 | 87.6 | 75.31 | 81.38
16 | 362.56 | 397.38 | 148 / 151.00 / 173 | 106.0 | 119.00 | 102.00
32 | 713.12 | 784.00 | 268 / 274.06 / 293 | 116.8 | 210.06 | 128.06
64 | 1416.44 | 1556.25 | 508 / 519.94 / 533 | 123.1 | 391.94 | 193.38
128 | 2823.44 | 3098.94 | 1010 / 1011.69 / 1016 | 126.5 | 755.69 | 317.94
256 | 5638.50 | 6183.12 | 1995 / 1996.81 / 1999 | 128.2 | 1484.81 | 579.94
512 | 11266.00 | 12349.69 | 3939 / 3964.19 / 3970 | 129.2 | 2940.19 | 1084.38
1024 | 22515.88 | 24690.06 | 7881 / 7902.12 / 7908 | 129.6 | 5854.12 | 2114.31

## One-second single-measurement acquisition

The first 1,650 us read offset failed at sample zero. The 1,820 us offset
at 8 MHz returned 500 consecutive TXYZ records. Start-to-start command periods
were 1991..2007 us, mean 1999.996 us, population SD 4.10 us, 500.0010 Hz. Read completion was 1932..1946 us after
the start timestamp. No deadlines skipped, no buffer overflow, no missing USB
sequence numbers and no SPI error. A fixed array holds one second and drains
after capture. This does not establish continuous streaming or exact internal
conversion times. Registers 0..3 read 124, 0, 0, 22084 before and after the
test. A subsequent normal single measurement succeeded.

## Regression scope

Both fixed profiles built with the UC3B core. AnalogRead at 12 MHz needed a
separate retry after a parallel build exited with no compiler diagnostic.
The external TFT_eSPI DMA benchmark built at both clocks with the non-touch
port. Another external checkout enables a touch header with C++11 in-class
initializers rejected by GCC 4.3.2. No MiniMesa example was present in the
distribution. No physical 12 MHz, SD, I2C, TFT or other peripheral validation
in this session. Automatic DFU worked for the baseline. Later Windows descriptor
failures required manual BOOT/RESET and relaunch despite successful readback.
No upload protections changed. See [example instructions](MLX90393.md).
