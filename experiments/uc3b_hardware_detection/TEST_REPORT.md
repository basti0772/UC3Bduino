# Bench record — AT32UC3B0256 revision I, 12 and 16 MHz

## 12 MHz — PASS with the same HEX

Verified the SHA-256 below before both automatic uploads. No rebuild.
Run `./experiments/uc3b_hardware_detection/tests/serial.ps1 -Port COM9 -MHz 12 -Resets 3`.
All 17 commands passed. Each start reported AUTO 12 MHz, 0x81EE403F,
256 KiB flash, 32 KiB inferred SRAM, stable UID, PLL locked and nominal
48 MHz CPU and USB. Each reset disconnected and restored CDC.

| Resets | Startup estimate Hz | Live Hz | Board ms | PC ms |
|---:|---:|---:|---:|---:|
| 0 | 11946200 | 11945962 | 5014 | 5009 |
| 1 | 11936000 | 11943925 | 5001 | 5001 |
| 2 | 11935100 | 11942287 | 5014 | 5014 |
| 3 | 11934500 | 11941437 | 5002 | 5002 |

1200 baud DFU re-entry, readback and COM9 return passed. Repeating with
`-Resets 0` gave AUTO 12 MHz, 11937200 Hz estimate and 4994 vs 4995 ms.

## 16 MHz — PASS with corrected automatic image

Windows, AVR32 GCC 4.3.2, authorized fixture USB IDs, `--legacy-auto`.
Rebuilt HEX SHA-256 `4B70C122FA59ECE0AD64256652F67FD978B347394F5B6DB93C9ED0C9D606AF59`.
ELF, BIN, HEX, symbol and layout checks passed for both builds.
Text 10992 bytes (10796 without legacy touch), data 0, BSS 1488 including
1024 stack reservation. Bench flash end exclusive 0x80004C98.

After BOOT/RESET a fixed-clock diagnostic measured RTC.TOP=40. A 140-tick
window could never complete. Setting TOP to maximum and clearing VAL gave
15.7913–15.7929 MHz. The automatic image now initializes both registers.
Run the host checks below and follow the README upload procedure. Then run

```powershell
./experiments/uc3b_hardware_detection/tests/serial.ps1 -Port COM9 -MHz 16 -Resets 3
```

All 17 commands passed. Windows initially reported an I/O error closing
the disconnected port. The harness tolerates that only after RESET acknowledgment
and still checks disappearance and return. Four consecutive sessions reported
0x81EE403F, AT32UC3B0256 I, 256 KiB flash, 32 KiB inferred SRAM, stable
15-byte UID, AUTO 16 MHz, PLL locked, nominal CPU and USB 48 MHz.

| Resets | Startup estimate Hz | Live Hz | Board ms | PC ms |
|---:|---:|---:|---:|---:|
| 0 | 15781700 | 15789150 | 5007 | 5006 |
| 1 | 15780500 | 15790833 | 5008 | 5009 |
| 2 | 15780500 | 15790816 | 5004 | 5003 |
| 3 | 15779300 | 15788566 | 5004 | 5004 |

Post-test 1200 baud touch reached DFU 1.0.2. Identical application reflash,
readback, COM9 return and another serial run with `-Resets 0` passed
(5007 vs 5003 ms). Timing includes host and USB latency.
Cold power cycle, independent frequency measurement, default build on silicon,
other parts, 8 MHz hardware, EEPROM and stack high-water are NOT TESTED.

## Historical baseline — 2307d72, superseded

The first attempt stopped at CDC enumeration.
Base 979cef1, Windows, AVR32 GCC 4.3.2. Follow [build instructions](README.md)
with the fixture's authorized USB identity. Add `--legacy-auto` to reproduce
the bench build. No crystal frequency flag. SHA-256 of tested HEX after rebuild
`4D8DA1D8FC7759023D13A43379C76FF6070CB5E6EA5C03D729200646053B851E`.

| Check | Result |
|---|---|
| Default / legacy-auto cross build | PASS, text 10704 / 10900 bytes, data 0, BSS 1488 including 1024 stack reservation. Stack high-water NOT TESTED |
| ELF, HEX, BIN, symbols and minimum memory layout | PASS for both. Bench application starts 0x80002000, exclusive end 0x80004C3C |
| Native tests below | PASS, eight device codes, capacity consistency, 36 simulated oscillator/reference combinations and rejection cases |
| Original SCPI application | PASS, COM9 answered identification before touch |
| 1200 baud touch and DFU | PASS, 1.0.2, signature 58/20/02/03, BOOTPROT 3. Exact 0256 relies on fixture confirmation |
| Application erase, program and readback | PASS, DFU offsets 0x2000–0x3FFFF, padded 0x2E00 bytes, read 0x3E000, validation successful. Launch requested |
| Automatic image on AT32UC3B0256, 16 MHz | FAIL, no CDC within 30 s. No DFU or CDC device visible on follow-up |
| Runtime DID, revision, UID, FLASHC, SRAM inference, crystal, PLL and clock accuracy | NOT TESTED, no telemetry |
| New SCPI interface, reconnect, three resets, PC timing, power cycle, post-test DFU | NOT TESTED |
| All other devices, 8 and 12 MHz, optional EEPROM | NOT TESTED |

## Reproduction and isolation

From repository root after a build, with Clang on PATH in PowerShell

```powershell
$exp = 'experiments/uc3b_hardware_detection'
clang -DDETECT_HOST -Wall -Wextra -Werror "-I$exp/src" "$exp/tests/logic.c" "$exp/src/uc3b_device_detect.c" "$exp/src/uc3b_clock_detect.c" -o "$exp/build/logic.exe"
if ($LASTEXITCODE) { throw 'Compile failed' }
& "$exp/build/logic.exe"
```

The native tests use synthetic register values. Do not reuse the 0256
upload profile on other parts.
