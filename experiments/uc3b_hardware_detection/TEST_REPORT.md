# Bench record — first automatic image

**Blocked at CDC enumeration. No hardware detection result yet.**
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

The native tests use synthetic register values. Readback proves image transfer
only. A startup guard, measurement failure, clock switch or USB initialization
could all explain the failure. No stage has yet been isolated.

Hold BOOT, pulse RESET, release BOOT. Confirm the same DFU target and
protection before any further application upload. First log DID and raw
RTC samples under the fixture's known 16 MHz clock. Then retry the automatic
image and run the [serial checks](README.md#terminal). Repeat after a real
power cycle. Verify factory DFU entry again before signing off. Do not
reuse the 0256 upload profile on other parts.
