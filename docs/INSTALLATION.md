# Windows x64 installation

Add this URL under File → Preferences → Additional Boards Manager URLs in Arduino IDE 2.x.

```text
https://raw.githubusercontent.com/basti0772/UC3Bduino/boards-manager/package_uc3bduino_index.json
```

Search for UC3Bduino and choose 0.11.0-rc2. If absent, replace the URL temporarily
with [the release index](https://github.com/basti0772/UC3Bduino/releases/download/v0.11.0-rc2/package_uc3bduino_index.json).
Use only one index. Close the IDE. Review the [supplier terms](DISTRIBUTION_LICENSES.md)
and run the installed script as a normal user in Windows PowerShell.

```powershell
$platform = Join-Path $env:LOCALAPPDATA 'Arduino15/packages/uc3bduino/hardware/avr32/0.11.0-rc2'
powershell.exe -NoProfile -ExecutionPolicy RemoteSigned -File "$platform/tools/Setup-UC3Bduino.ps1"
```

The first run needs Internet access. The script verifies downloads, extracts the compiler and
dfu-programmer and configures local paths. Repeat after changing core versions.
WinUSB is a separate driver requirement. Restart the IDE and [verify Blink](GETTING_STARTED.md).
See [manual sketchbook setup](INSTALL_WINDOWS.md) or [Windows details](INSTALL_ARDUINO_WINDOWS.md).
