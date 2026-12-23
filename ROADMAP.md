# UC3Bduino roadmap

1. Repeat the [Windows setup](docs/INSTALLATION.md) in a clean IDE GUI, verify Blink visually and test recovery.
2. Test cold starts and 8 MHz detection. Record revisions and compare clock measurements to an external reference.
3. Replace compile-time clock dependencies before considering an Auto menu. Retain the fixed profiles.
4. Qualify new memory maps, pin routes and protected upload profiles per device. Keep SD read-only until write safety is tested.

## Historical planning notes

## 1. Consolidation — in review

Bring the cumulative rc4 core and the experimental read-only SD library into
one integration line. Keep prior commits, tags, archives and the live package
index intact. Require a reviewed PR to main, source and package tests at both
crystal settings, and documentation that distinguishes builds from bench tests.
After acceptance, reconcile the superseded open PRs with maintainers.
Use the integrated main commit as the next development base.

## 2. Reproducible Boards Manager tool installation — private rc1

The private loopback feed works in isolated CLI testing. See [installation](docs/INSTALL_ARDUINO_WINDOWS.md). Remaining gates include source compliance, a fresh Windows IDE test and separate hardware acceptance.

1. Establish provenance and redistribution terms for AVR32 GCC, Binutils,
   device headers, runtime components and dfu-programmer with its dependencies.
   Record sources, notices, host support, byte sizes and SHA-256 digests.
   If a component cannot be redistributed, retain an external setup path.
2. Design separate versioned host tool packages. Resolve tools through Arduino
   runtime properties, support explicit local development overrides and avoid
   dependencies on user-specific paths. Keep USB identities and board-specific
   decisions local.
3. Test an isolated staging index on clean Windows x64 systems, including
   paths with spaces, offline cache reuse, damaged downloads, upgrade, rollback
   and uninstall. Use the existing two-clock matrix and bootloader checks.
4. Validate IDE and CLI behavior and obtain separate hardware approval for
   DFU/CDC tests. Only promote reviewed artifacts after release approval.

## Subsequent hardware work

- Check UART routing and ADC accuracy on instrumented boards.
- Verify SDA recovery, clock stretching and Fast-mode waveforms on both clocks.
- Exercise SD card variants, shared SPI chip selects and display transfers
  under load. Keep unsupported card layouts documented.
- Track USB cold reconnects, GP31 recovery and interrupt latency.
- Consider PWM, external interrupts and additional UARTs after compatibility review.
