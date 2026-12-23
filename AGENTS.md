# UC3Bduino contributor guide

## Public 0.11 line

Start at the cumulative public-release-011 tip while PRs are stacked. Never
commit installed tools or change the live feed during testing. The assisted
path is Setup-UC3Bduino.ps1 plus scripts/tool-files.txt. See
[license review](docs/DISTRIBUTION_LICENSES.md). Test public builds with
`--assisted --local-assets` and tests/check_distribution.py. Keep legacy
`--staged` private. Do not silently restore USB identities on another board.

## Start here

Read [project status](PROJECT_STATUS.md), [roadmap](ROADMAP.md) and
[architecture](docs/ARCHITECTURE.md). Inspect `git status -sb`, the target
branch and open PRs before editing. The integration unifies the cumulative
rc4 ancestry and the SD branch. Avoid replaying the old stacked PRs.
Keep uncommitted board-owner work in place or use an isolated worktree.
Use a focused `codex/` branch and a reviewable PR.

## Contracts

- AT32UC3B0256, AVR32 GCC/G++ 4.3.2, C++98. Keep the stable FQBN
  `uc3bduino:avr32:uc3b0256`, 12 MHz default and `:osc0=16MHz` option.
- Edit hardware code under `src/`, the linker under `linker/`, and core,
  libraries and variant under `arduino/hardware/uc3bduino/avr32/`.
  The sketchbook installer and Boards Manager packager assemble these files.
  Edit canonical examples under `examples/` or the owning library.
- Preserve the factory bootloader below 0x80002000, the reserved SRAM word
  and all uploader identity, range, BOOTPROT and readback checks. Never
  weaken these checks to make a test pass. GP31 is persistent.
- Use only authorized local USB IDs. Never commit platform.local.txt,
  boards.local.txt, machine paths, card or EEPROM contents, or tool binaries.
- Keep physical tests separate from host tests. Confirm board details and
  authorization before interacting with hardware, including serial touch,
  DFU probes and uploads. Only run Test-AutoUpload.ps1 with -BuildOnly or
  test-upload.ps1 with -CheckOnly for offline checks.
- Do not infer electrical validation from compilation. Label the board,
  clock, test method and outstanding limitations. Preserve historical logs
  and note which results apply to older firmware.

## Before submitting

1. Keep VERSION, platform.txt, UC3BduinoVersion.h and the examples library
   metadata aligned. Independently versioned libraries retain their own versions.
   List any new source files in `packaging/source-files.txt`.
2. Run `python tests/check_package.py` and the checks in [TESTING](docs/TESTING.md).
   MSVC host tests require the x64 Native Tools prompt. The GitHub Actions
   host job runs without the target compiler. The private staging job downloads verified originals. Never publish or cache its outputs.
3. For platform changes, test a fresh source install and isolated package
   preview with both clock profiles. Check SPI TX PDCA and the manual and
   opt-in USB recipes. Use `tests/verify_firmware.py` on firmware outputs.
4. Record limitations and scope in the PR. Keep release publication separate
   from development. Do not edit historical ZIPs or change the public
   `boards-manager` index as a side effect of testing. No compiler redistribution
   until provenance, licensing and checksum review is complete.
