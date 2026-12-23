# Board coverage

| B0 / B1 | Flash / RAM KiB | OSC0 MHz | CPU MHz | USB | Interfaces and status |
|---|---|---|---|---|---|
| AT32UC3B0256 | 256 / 32 | 12, 16 | 12, 16 core / 48 diagnostic | 48 MHz CDC, DFU | GPIO, UART, ADC, SPI/PDCA, TWI. Only Arduino target |
| AT32UC3B1256 | 256 / 32 | 8, 12, 16 proposed | 48 diagnostic target | CDC unverified | Decoder tests only |
| AT32UC3B064 / 164 | 64 / 16 | same proposed | 48 target | unverified | Decoder tests only |
| AT32UC3B0128 / 1128 | 128 / 32 | same proposed | 48 target | unverified | Decoder tests only |
| AT32UC3B0512 / 1512 | 512 / 96 | same proposed | 48 target | unverified | Decoder tests only |

No pin or peripheral routing is qualified for the other parts. 8 MHz is experimental on all parts.
[Signal map](PINOUT.md) · [Limits and revisions](../experiments/uc3b_hardware_detection/README.md)
