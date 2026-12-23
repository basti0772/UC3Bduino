# UC3Bduino_SD

**Experimental** · Read-only in 0.11.0-rc2. The published rc4 package does not include this library.

Read an SD card over the built-in SPI master. This library has no display or
JPEG dependencies. It uses one 512-byte sector buffer per instance and no heap.
The platform installer copies it with the other bundled Arduino libraries.

## Wiring and use

On the 12 MHz reference assembly the card uses A5 (PA08) for CS, MOSI (PA14),
MISO (PA25) and SCK (PA15). Raise the other chip selects before calling
begin(). The ILI9341 uses SS and the touch controller uses A3. Each card
operation releases the SPI bus before returning. Finish any display DMA
transfer or active transaction before reading the card.

See [ReadFile](examples/ReadFile/ReadFile.ino) for a complete sketch.
With USB CDC enabled, open the serial monitor to see the byte count and error
code. Use a known file named bild.jpg in the root directory for this test.

- Create a UC3Bduino_SD object globally. Call begin(cs, clockHz) to mount.
  Initialization runs at 300 kHz. The requested read clock defaults to 3 MHz.
- open("bild.jpg") and open("/BILD.JPG") select the same file. Each open
  closes the previous file, even when the new lookup fails.
- size() returns the file length. available() returns the number of bytes left.
- read() returns one byte or -1. read(buffer, count) returns the number of
  bytes copied. read(NULL, count) skips bytes for streaming decoders.
- Check lastError() after a short read. OK indicates normal end of file.
  A read error stops the stream. Reopen the file to start again.
- close() releases the stream. Call begin() again after replacing the card.

## Scope

Read-only FAT16 and FAT32, 512-byte sectors, volume at sector zero or first
MBR partition. One sequential file at a time. ASCII 8.3 names in the root
directory, with a scan limit of 4096 directory sectors. Fragmented files are
supported by following the first FAT. No long-name lookup, subdirectories,
FAT12, exFAT, writes or data CRC verification. This is a separate API from
Arduino SD.h.

## Reference check

On an AT32UC3B0256 with a 12 MHz crystal, the application read bild.jpg
through this API while sharing SPI with TFT_eSPI. The JPEG decoder delivered
76,800 pixels (320 by 240) with SPI error zero. This single-card test does
not verify every supported partition layout or card type.
