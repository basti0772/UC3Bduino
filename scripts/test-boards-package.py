"""Validate an isolated Boards Manager install with real Windows executables."""
import argparse
import contextlib
import functools
import hashlib
import http.server
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import threading

ROOT = Path(__file__).resolve().parents[1]
FQBN = "uc3bduino:avr32:uc3b0256"
INDEX = "package_uc3bduino_index.json"
PUBLIC = f"https://raw.githubusercontent.com/basti0772/UC3Bduino/boards-manager/{INDEX}"
VERSION = (ROOT / "VERSION").read_text().strip()


@contextlib.contextmanager
def index_url(assets, work):
    if assets is None:
        yield PUBLIC
        return
    mirror = work / "mirror"
    mirror.mkdir()
    meta = json.loads((assets / INDEX).read_bytes())
    platform = meta["packages"][0]["platforms"][0]
    name = platform["archiveFileName"]
    shutil.copyfile(assets / name, mirror / name)
    handler = functools.partial(http.server.SimpleHTTPRequestHandler, directory=mirror)
    with http.server.ThreadingHTTPServer(("127.0.0.1", 0), handler) as server:
        address = f"http://127.0.0.1:{server.server_port}"
        platform["url"] = f"{address}/{name}"
        (mirror / INDEX).write_text(json.dumps(meta), encoding="utf-8")
        thread = threading.Thread(target=server.serve_forever, daemon=True)
        thread.start()
        try:
            yield f"{address}/{INDEX}"
        finally:
            server.shutdown()
            thread.join()


def validate(work, url):
    data = work / "data"
    config = work / "cli.yaml"
    settings = {"directories": {"data": str(data), "user": str(work / "sketchbook"),
                                 "downloads": str(work / "downloads")},
                "build_cache": {"path": str(work / "cache")}}
    config.write_text(json.dumps(settings), encoding="utf-8")
    env = {k: v for k, v in os.environ.items() if not k.startswith("ARDUINO_")}

    def run(args, name):
        with (work / (name + ".log")).open("w", encoding="utf-8") as log:
            result = subprocess.run(args, stdout=log, stderr=subprocess.STDOUT, env=env, timeout=450)
        output = (work / (name + ".log")).read_text(encoding="utf-8", errors="replace")
        if result.returncode:
            raise RuntimeError(output[-4500:])
        print(f"PASS {name}", flush=True)
        return output

    cli = ["arduino-cli", "--config-file", str(config)]
    extra = ["--additional-urls", url]
    run(cli + ["core", "update-index"] + extra, "index")
    run(cli + ["core", "install", f"uc3bduino:avr32@{VERSION}"] + extra, "install")
    if FQBN not in run(cli + ["board", "listall", "UC3Bduino"] + extra, "board-list"):
        raise RuntimeError("Installed board missing")
    meta = json.loads((data / INDEX).read_bytes())["packages"][0]
    platform = meta["platforms"][0]
    archive = work / "downloads/packages" / platform["archiveFileName"]
    if hashlib.sha256(archive.read_bytes()).hexdigest() != platform["checksum"].split(":")[1]:
        raise RuntimeError("Installed archive checksum mismatch")
    installed = data / "packages/uc3bduino/hardware/avr32" / VERSION
    powershell = ["powershell.exe", "-NoProfile", "-NonInteractive", "-ExecutionPolicy", "Bypass", "-File"]
    tool = work / "external-dfu/dfu-programmer.exe"
    env.pop("UC3B_DFU_TOOL_PATH", None)
    run(powershell + [str(installed / "tools/setup-boards-manager.ps1"),
                      "-DfuInstallDirectory", str(tool.parent)], "compiler-setup")
    if "dfu-programmer 1.1.0" not in run([str(tool), "--version"], "dfu-version"):
        raise RuntimeError("Unexpected installed DFU version")
    sketches = sorted(p.parent for p in (installed / "libraries").glob("*/examples/*/*.ino")
                      if p.stem == p.parent.name)
    required = {p.stem for p in ROOT.glob("examples/*/*.ino") if p.stem == p.parent.name}
    required.add("ReadFile")
    if not required.issubset({p.name for p in sketches}):
        raise RuntimeError("Missing installed examples: " + str(required - {p.name for p in sketches}))
    for sketch in sketches:
        name = sketch.name
        for mhz, board in ((12, FQBN), (16, FQBN + ":osc0=16MHz")):
            label = name if mhz == 12 else name + "-16MHz"
            build = work / "build" / label
            run(cli + ["compile", "--fqbn", board, "--build-path", str(build), str(sketch)] + extra, label)
            flags = (build / "compile_commands.json").read_text(encoding="utf-8")
            for macro in ("F_CPU", "UC3B_OSC0_HZ"):
                if f"-D{macro}={mhz}000000L" not in flags:
                    raise RuntimeError(f"{board}: incorrect {macro}")
            run([sys.executable, str(ROOT / "tests/verify_firmware.py"), str(build),
                 "--basename", name + ".ino"], label + "-layout")
    # Exercise the installed IDE upload recipe including its resolved tool path.
    # Invoke the installed entry point directly so no CLI override can drop CheckOnly.
    props = run(cli + ["compile", "--fqbn", FQBN + ":dfu=confirmed", "--show-properties=expanded",
                       str(installed / "libraries/UC3BduinoExamples/examples/Blink")] + extra, "properties")
    pattern = next(line.split("=", 1)[1] for line in props.splitlines()
                   if line.startswith("tools.uc3bdfu.upload.pattern="))
    if "AT32UC3B0256" not in pattern or str(tool.parent).replace("\\", "/").lower() not in pattern.replace("\\", "/").lower():
        raise RuntimeError("IDE recipe did not resolve confirmed target and installed DFU tool")
    uploader = installed / "tools/upload-dfu.ps1"
    if str(uploader).replace("\\", "/").lower() not in pattern.replace("\\", "/").lower():
        raise RuntimeError("IDE recipe did not resolve the installed uploader")
    args = powershell + [str(uploader), "-CheckOnly", "-Firmware", str(work / "build/Blink/Blink.ino.hex"),
                         "-ToolPath", str(tool), "-LegacyDevice", "AT32UC3B0256"]
    if "CHECK ONLY" not in run(args, "dfu-recipe-preflight"):
        raise RuntimeError("Expected DFU preflight result")
    setup = powershell + [str(installed / "tools/setup-boards-manager.ps1"), "-DfuToolPath", str(tool)]
    if not (installed / "tools/AutoUpload.ps1").is_file() or not (installed / "tools/auto-upload-common.ps1").is_file():
        raise RuntimeError("Missing automatic upload tools")
    run(setup + ["-EnableLegacyAutoUpload", "-LegacyDevice", "AT32UC3B0256",
                 "-UsbVendorId", "65535", "-UsbProductId", "65534"], "auto-setup")
    for mhz in (12, 16):
        sketch = installed / "libraries/UC3BduinoExamples/examples/AutoFlashTest"
        command = cli + ["compile", "--fqbn", FQBN + f":osc0={mhz}MHz", str(sketch)] + extra
        props = run(command + ["--show-properties=expanded"], f"auto-properties-{mhz}")
        for expected in ("tools/AutoUpload.ps1", "-DUC3BDUINO_USB_AUTO_UPLOAD=1",
                         "-DUC3BDUINO_FACTORY_DFU_GP31=1", f"-DUC3B_OSC0_HZ={mhz}000000L"):
            if expected not in props:
                raise RuntimeError(f"Missing {expected} for {mhz} MHz")
        run(command, f"auto-compile-{mhz}")
        # A sketch without SerialUSB calls must still accept the next upload.
        build = work / "build" / f"empty-auto-{mhz}"
        run(cli + ["compile", "--fqbn", FQBN + f":osc0={mhz}MHz", "--build-path", str(build),
                   str(sketch.parent / "ArduinoMinimal")] + extra, f"empty-auto-{mhz}")
        lines = (build / "ArduinoMinimal.ino.map").read_text(errors="replace").splitlines()
        symbols = {line.split()[-1] for line in lines if line.lstrip().startswith("0x8000")}
        for symbol in ("usb_cdc_begin", "usb_boot_touch_lines", "uc3b_bootloader_prepare"):
            if symbol not in symbols:
                raise RuntimeError(f"Empty sketch missing {symbol} at {mhz} MHz")
    for backend in ("twi", "soft"):
        for mhz in (12, 16):
            for example in ("HardwareI2CScanner", "HardwareI2CEEPROMTest"):
                fqbn = FQBN + f":osc0={mhz}MHz,wire={backend}"
                run(cli + ["compile", "--fqbn", fqbn, str(sketch.parent / example)] + extra,
                    f"{example}-{backend}-{mhz}")
    run(setup, "restore-manual")
    props = run(command + ["--show-properties=expanded"], "manual-properties")
    if "tools/AutoUpload.ps1" in props or "-DUC3BDUINO_FACTORY_DFU_GP31" in props:
        raise RuntimeError("Auto-upload still enabled after restoring default setup")
    print(f"Installed test completed: {url}", flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("work", type=Path, help="New isolated test directory")
    parser.add_argument("--local-assets", type=Path, help="Serve a local preview of the release archive")
    args = parser.parse_args()
    if VERSION.endswith("-dev") and not args.local_assets:
        parser.error("Use --local-assets with a development preview")
    work = args.work.resolve()
    work.mkdir(parents=True, exist_ok=False)
    with index_url(args.local_assets, work) as url:
        validate(work, url)
