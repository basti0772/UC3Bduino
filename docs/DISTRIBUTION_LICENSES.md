# Distribution review for 0.11.0-rc2

## Release boundary

Publish only the UC3Bduino source core, MIT license, notices, documentation
and setup metadata after acceptance. No tool archive, prebuilt library,
device header or installer is included. Each owner obtains the originals
directly under the supplier's terms. Read those terms before using setup.
Use an existing authorized installation if local extraction is unsuitable.
No permission to mirror either download is inferred from public availability.

## Evidence and outstanding requirements

The [Microchip archive](https://www.microchip.com/en-us/tools-resources/microcontroller-microprocessor-tools/archives/avr-sam-mcus)
and [2.4.2 release notes](https://ww1.microchip.com/downloads/aemDocuments/documents/OTH/ProductDocuments/UserGuides/Release-Notes-AVR32-GNU-Toolchain-2.4.2.pdf)
identify the Windows toolset. The archive's 2.4.2 Linux source and Windows
entries resolved to the same setup EXE in this review. A source label alone
does not establish the corresponding MinGW source. The upstream packages,
the [community patch collection](https://github.com/jsnyder/avr32-toolchain)
and the installer were considered. None established a complete, matching
build tree for the observed Windows compiler and DLL combination.

| Component | Evidence and distribution decision |
|---|---|
| GCC/G++ 4.3.2, cc1, cc1plus, collect2 | [Upstream sources](https://gcc.gnu.org/ftp/gcc/releases/gcc-4.3.2/) exist. The executable identifies atmel-1.2.0-(mingw32_special). For the GPLv3 family preserve notices, license and complete corresponding source including patches and build/install scripts. Atmel modifications and exact MinGW recipe remain unverified. No binary distribution. |
| Binutils 2.19.20081016 | [GNU archive](https://ftp.gnu.org/gnu/binutils/) provides upstream releases. No matching Atmel snapshot plus patches verified. Review tool-specific GPL and library exceptions and supply corresponding source before mirroring. |
| Device headers | 22 inspected Atmel headers at revision 62595 have three-clause terms. Retain copyright, conditions and disclaimer for source and accompanying binary documentation. Observe non-endorsement. See [file hashes](DEVICE_HEADERS.md) and [notices](THIRD_PARTY_NOTICES.md). No blanket clearance for other headers. |
| libgcc.a, GCC headers and C++ includes | Treat exceptions as file- and version-specific. Check the original runtime terms and actual objects used in each firmware map. A [runtime exception](https://www.gnu.org/licenses/gcc-exception-3.1-faq.html) does not authorize an unqualified compiler mirror. No matching vendor source set verified. |
| libc.a, libm.a and system headers | [Newlib](https://sourceware.org/newlib/info.html) has multiple licenses. Retain applicable notices for the specific objects and headers used. Exact vendor sources and per-object review remain open. No vendor CRT is installed. |
| libgmp-3.dll, libmpfr-1.dll | [GMP](https://gmplib.org/) and [MPFR](https://www.mpfr.org/) upstream sources exist. Check the exact release, LGPL version, source, modification and replacement rights for the actual DLLs. Filename suffixes are ABI identifiers. No exact source match established. |
| libiconv2.dll, libintl.dll, libintl3.dll | Local version resources include 1.9.2.1519 and 0.14.4.1952 for libiconv2 and libintl3. Review [iconv](https://www.gnu.org/software/libiconv/) and [gettext](https://www.gnu.org/software/gettext/) library terms separately from utility GPL terms. Matching build inputs remain unverified. |
| dfu-programmer 1.1.0 | [Release](https://github.com/dfu-programmer/dfu-programmer/releases/tag/v1.1.0), [tagged source](https://github.com/dfu-programmer/dfu-programmer/tree/v1.1.0) and [GPL-2.0-or-later notice](https://github.com/dfu-programmer/dfu-programmer/blob/v1.1.0/src/dfu.c) available. Source tree f23d6dfd6671b46cbf1279a61291f6fa18d7559e. A mirror would need the license, notices and corresponding source delivery including the build recipe. Dependency source matching remains open. |
| libusb-1.0.dll and Windows runtime | Preserve the complete upstream licenses directory. Review libusb LGPL-2.1-or-later, MinGW CRT, pthreads, GCC runtime exceptions and compression library notices against the actual build. Preserve replacement and relinking rights where applicable. No project-hosted repack. |

Review [GPLv2 §3](https://www.gnu.org/licenses/old-licenses/gpl-2.0.html#section3),
[GPLv3 §6](https://www.gnu.org/licenses/gpl-3.0.html#section6) and
[LGPLv2.1 §§4–6](https://www.gnu.org/licenses/old-licenses/lgpl-2.1.html)
as applicable. A generic upstream link cannot substitute for matching source.
Reassess each component before changing the distribution model.

## Reproducibility

[Toolchain provenance](TOOLCHAIN.md) lists the original sizes and SHA-256
values. Setup verifies both downloads before extraction. It never launches
the unsigned vendor setup. The file inventory contains relative path,
absolute byte offset in that exact EXE, compressed size, output size and
SHA-256 separated by pipes. DFU entries come from the verified ZIP.
Only the pinned unencrypted Deflate blocks are supported. Any update requires
a new reviewed inventory and independent comparison with the supplier files.
Check firmware-specific notices before distributing compiled sketches.
