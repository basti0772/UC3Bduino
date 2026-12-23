# WireScanner

Scans 7-bit addresses 0x08–0x77 on hardware TWI (SCL PA09, SDA PA10).
Use external pull-ups and check that attached devices tolerate single-byte reads.
A successful probe consumes one byte, which can advance a device pointer or FIFO.
CDC prints addresses in decimal. Bus faults and timeouts stop the scan.
See [Wire](../../docs/WIRE.md) for hardware setup and validation.
