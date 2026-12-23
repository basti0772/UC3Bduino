# Standalone hardware detection

[Source, build, flash and SCPI reference](../experiments/uc3b_hardware_detection/README.md) ·
[Hardware results and HEX digest](../experiments/uc3b_hardware_detection/TEST_REPORT.md)

Build with your own authorized VID/PID. The tested image uses local IDs and a fixture-specific
GP31 option. It is not a distributable default. SHA-256 of that local BIN
`c69d7a362e7ce412fd0d848d742cbaa813f1b7b7e30b463e351ad1d4b7ac1b38`.
Other USB identifiers change both digests. Use `Get-FileHash` on your own outputs.

The experiment replaces the application and owns RTC, COUNT and PLL0. It runs the CPU
at 48 MHz while Arduino uses OSC0 directly and PLL1 for USB. A menu flag alone would
leave compile-time timing, baud rates, SPI and TWI divisors incorrect. Keep 12/16 MHz
fixed profiles until those consumers accept measured clocks and 8 MHz has a fixture.
Runtime identification cannot resize a linked stack, select a pin map or authorize a DFU erase.
