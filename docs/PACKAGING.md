# Platform and release packaging

## Release checklist for 0.11.0

Review the stacked changes #14 → #15 → public-release-011. Preserve merge
ancestry or merge only the cumulative tip after review. Do not replay old PRs.
The preview uses an ephemeral server in the test harness. For GUI acceptance
run `python -m http.server 8765 --bind 127.0.0.1 --directory .scratch/preview`
and add `http://127.0.0.1:8765/package_uc3bduino_index.json` in the test profile. Keep the approved artifacts intact.

Generate the candidate assets into an empty directory with
`python scripts/build-boards-package.py .scratch/candidate` and check them
with `python tests/check_distribution.py .scratch/candidate`. The GitHub
asset URL is reserved and unavailable before publication. Verify all hashes,
licenses and the clean IDE test before requesting approval. Do not upload
tool caches or publish the index without explicit approval. Preserve rc4.
A stable version needs a separate reviewed version bump, updated RC-only
version guards, fresh builds, fresh acceptance and its own authorization.

The source tree keeps the working platform at `arduino/hardware/uc3bduino/avr32`.
`scripts/install.ps1` assembles it into the sketchbook's
`hardware/uc3bduino/avr32`, preserving the stable FQBN
**uc3bduino:avr32:uc3b0256**. The installed layout is:

```text
platform.txt, boards.txt, platform.local.txt, boards.local.txt, VERSION
cores/uc3bduino/          Arduino API + copied HAL/USB/startup
variants/uc3b0256/        explicit D0/UART selections
system/at32uc3b0256.ld    shared protected memory layout
tools/                   PowerShell DFU wrapper (no native binaries)
libraries/UC3BduinoExamples/examples/   canonical Arduino sketches
libraries/UC3Bduino_ILI9341/            display driver
libraries/UC3Bduino_SD/                 experimental library and ReadFile
docs/, LICENSE, CHANGELOG.md, shared-sources.json
```

This follows the current Arduino [platform specification](https://docs.arduino.cc/arduino-cli/platform-specification/):
vendor/architecture/board define the FQBN; `platform.local.txt` overrides compiler
and uploader paths; bundled libraries provide examples for the selected platform.
Existing compiler/archive/link/size and normal upload recipes are retained.
No unnecessary menus, external programmer or dummy `programmers.txt` is added:
normal factory DFU upload does not use Upload Using Programmer/Burn Bootloader.

Canonical shared files stay under `src`, `linker`, `scripts`, `docs` and `examples`.
The installer copies them and records source/installed names and SHA-256 in
`shared-sources.json`. Edit the canonical source and reinstall into a fresh
destination; do not maintain a second independent copy in the template.
Local path and hardware configurations are installation outputs, never release inputs.

## Tool integration

`build.ps1`, both installers and diagnosis share `installation-common.ps1`.
Selection is explicit `-ToolchainPath`, then `AVR32_TOOLCHAIN_PATH`, then PATH;
invalid explicit/environment settings fail. The installer records an absolute
`compiler.path` for Arduino, which does not depend on the IDE inheriting a shell's
environment. Diagnosis checks that recorded path. Direct GNU Make users can set
`TOOLCHAIN_BIN=<same-bin>`; the PowerShell build wrapper sets it automatically.
There is no CMake build to configure.

DFU selection uses explicit path, `UC3B_DFU_TOOL_PATH`, then PATH; the installer
validates 1.1.0 and records the executable. Compile-only installation is allowed
without DFU. The optional `get-dfu-tool.ps1` fetches and verifies the original
upstream asset without executing it. [THIRD_PARTY](THIRD_PARTY.md) records the
licenses and redistribution decision. Neither compiler nor DFU binaries are
included in UC3Bduino archives.

## Prepare an archive

```powershell
python tests/check_package.py
.\scripts\package-release.ps1
```

Output: `dist/0.11.0-dev/UC3Bduino-0.11.0-dev.zip`, `INSTALL_WINDOWS.md` and
`SHA256SUMS.txt`. The ZIP contains one `UC3Bduino-0.11.0-dev/` source root, all
installation documentation and an internal `SOURCE_SHA256SUMS.txt`. It works
without Git after extraction. `packaging/source-files.txt` is the reviewed source
allowlist; update it when adding files. The script reads current listed source
contents, including uncommitted edits, so use a reviewed clean commit for a
published artifact. Unlisted files and build/temp/tool outputs are never collected.
Do not put secrets in listed source files.

The packager refuses missing/duplicate/unsafe/reparse-point entries and existing
output directories. Repeating unchanged inputs under the same .NET runtime gives
identical archives (sorted entries, fixed timestamps); no cross-runtime compression
identity is promised. `-OutputDirectory` selects a new location. Packaging creates
no Git tag or GitHub release. The development archive is not a directly installable
Boards Manager platform archive; run `scripts/install.ps1` after extraction.

## Boards Manager preview

The public index on the boards-manager branch is a distribution record.
The development version is independent. A local preview uses a loopback URL
and a test-only mirror. Run these commands from the repository root with
Python 3, Arduino CLI on PATH and AVR32_TOOLCHAIN_PATH pointing to a complete
external compiler. Use fresh output directories for each run.

```powershell
python scripts/build-boards-package.py --preview .scratch/preview
python tests/check_distribution.py .scratch/preview
python scripts/test-boards-package.py ".scratch/clean install" --assisted --local-assets .scratch/preview
```

The test downloads Arduino prerequisites and the pinned upstream DFU tool
into isolated directories. It checks installation, every packaged Arduino
example at 12 and 16 MHz, layout, both Wire backends, automatic reset flags
and the manual upload recipe without sending device commands.
The preview ZIP is assembled from the allowlist. It differs from the source
ZIP. The assisted test installs local tools. No publication takes place.

For a future release, review the [Arduino index specification](https://docs.arduino.cc/arduino-cli/package_index_json-specification/),
verify the actual artifact URL, byte length, version, SHA-256 and licensing,
and stage an independent installation before changing a public index.
Never publish the preview index. The standard RC builder emits a candidate
GitHub Releases URL. It retains existing entries and does not publish an asset.
See the [roadmap](../ROADMAP.md) for the next tool-packaging stage.
