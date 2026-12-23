# First upload

1. Confirm the AT32UC3B0256 marking, fitted OSC0 and [signal map](PINOUT.md).
2. [Install the platform and tools](INSTALLATION.md). Select UC3Bduino AT32UC3B0256 and Tools → Quarzfrequenz.
3. Open File → Examples → UC3BduinoExamples → Blink and click Verify. [Sketch source](../README.md#install-with-boards-manager).
4. Hold BOOT (PA13 low), pulse RESET, release BOOT. Confirm 03EB:2FF6 and WinUSB. Use [manual DFU](DFU_UPLOAD.md).
   For the legacy signature only, rerun setup with `-LegacyDevice AT32UC3B0256` after confirming the chip.
5. Upload and check readback success and PA23 blinking every half second. No CDC port is expected with zero USB IDs.
   [Recovery](TROUBLESHOOTING.md) · [Opt-in automatic upload](AUTO_UPLOAD.md)
