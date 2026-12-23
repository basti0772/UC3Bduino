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
    for tool in meta["packages"][0]["tools"]:
        for system in tool["systems"]:
            if system["url"].startswith("http://127.0.0.1:"):
                shutil.copyfile(assets / system["archiveFileName"], mirror / system["archiveFileName"])
    name = platform["archiveFileName"]
    shutil.copyfile(assets / name, mirror / name)
    handler = functools.partial(http.server.SimpleHTTPRequestHandler, directory=mirror)
    with http.server.ThreadingHTTPServer(("127.0.0.1", 0), handler) as server:
        address = f"http://127.0.0.1:{server.server_port}"
        for tool in meta["packages"][0]["tools"]:
            for system in tool["systems"]:
                if (mirror / system["archiveFileName"]).exists():
                    system["url"] = address + "/" + system["archiveFileName"]
        platform["url"] = f"{address}/{name}"
        (mirror / INDEX).write_text(json.dumps(meta), encoding="utf-8")
        thread = threading.Thread(target=server.serve_forever, daemon=True)
        thread.start()
        try:
            yield f"{address}/{INDEX}"
        finally:
            server.shutdown()
            thread.join()


def validate(work, url, staged, assisted):
    data = work / "data"
    config = work / "cli.yaml"
    settings = {"directories": {"data": str(data), "user": str(work / "sketchbook"),
                                 "downloads": str(work / "downloads")},
                "build_cache": {"path": str(work / "cache")}}
    config.write_text(json.dumps(settings), encoding="utf-8")
    env = {k: v for k, v in os.environ.items() if not k.startswith("ARDUINO_")}

    executable = shutil.which("arduino-cli")
    if not executable:
        raise RuntimeError("Arduino CLI required")
    if staged or assisted:
        win = Path(env["SYSTEMROOT"])
        env["PATH"] = os.pathsep.join(map(str, (win, win / "System32", win / "System32/WindowsPowerShell/v1.0")))
        for key in list(env):
            if key.startswith(("AVR32", "UC3B", "GCC_", "COMPILER_", "LIBRARY_", "CPATH", "C_INCLUDE", "CPLUS_INCLUDE")):
                del env[key]

    def run(args, name):
        with (work / (name + ".log")).open("w", encoding="utf-8") as log:
            result = subprocess.run(args, stdout=log, stderr=subprocess.STDOUT, env=env, timeout=450)
        output = (work / (name + ".log")).read_text(encoding="utf-8", errors="replace")
        if result.returncode:
            raise RuntimeError(output[-4500:])
        print(f"PASS {name}", flush=True)
        return output

    cli = [executable, "--config-file", str(config)]
    extra = ["--additional-urls", url]
    run(cli + ["core", "update-index"] + extra, "index")
    powershell = ["powershell.exe", "-NoProfile", "-NonInteractive", "-ExecutionPolicy", "RemoteSigned", "-File"]
    local = work / "user tools"
    if staged or assisted:
        # Only mutate the disposable loopback mirror. Keep the candidate intact.
        mirror = work / "mirror"
        run(cli + ["core", "install", "uc3bduino:avr32@0.10.0-rc4"] + extra, "baseline")
        platform = json.loads((mirror / INDEX).read_bytes())["packages"][0]["platforms"][0]
        damaged = mirror / platform["archiveFileName"]
        original = damaged.read_bytes()
        damaged.write_bytes(original[:-1] + bytes([original[-1] ^ 1]))
        try:
            bad = subprocess.run(cli + ["core", "install", f"uc3bduino:avr32@{VERSION}"] + extra,
                                 env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=450)
            (work / "corrupt.log").write_bytes(bad.stdout)
            if not bad.returncode or b"checksum" not in bad.stdout.lower():
                raise RuntimeError(bad.stdout[-800:])
            print("PASS checksum rejection", flush=True)
        finally:
            damaged.write_bytes(original)
        if not (data / "packages/uc3bduino/hardware/avr32/0.10.0-rc4").is_dir():
            raise RuntimeError("Failed update removed prior installation")
        run(cli + ["core", "upgrade", "uc3bduino:avr32"] + extra, "upgrade")
        candidate = data / "packages/uc3bduino/hardware/avr32" / VERSION
        if not candidate.is_dir():
            raise RuntimeError("Missing updated platform")
        if assisted:
            run(powershell + [str(candidate / "tools/Setup-UC3Bduino.ps1"),
                              "-ToolRoot", str(local)], "online-setup")
        run(cli + ["core", "uninstall", "uc3bduino:avr32"] + extra, "uninstall")
        if candidate.exists():
            raise RuntimeError("Uninstall failed")
    run(cli + ["core", "install", f"uc3bduino:avr32@{VERSION}"] + extra, "install")
    if FQBN not in run(cli + ["board", "listall", "UC3Bduino"] + extra, "board-list"):
        raise RuntimeError("Installed board missing")
    meta = json.loads((data / INDEX).read_bytes())["packages"][0]
    platform = meta["platforms"][0]
    archive = work / "downloads/packages" / platform["archiveFileName"]
    if hashlib.sha256(archive.read_bytes()).hexdigest() != platform["checksum"].split(":")[1]:
        raise RuntimeError("Installed archive checksum mismatch")
    installed = data / "packages/uc3bduino/hardware/avr32" / VERSION
    if assisted:
        if platform["toolsDependencies"]:
            raise RuntimeError("Public core must use local tools")
        gcc = local / "bin/avr32-gcc.exe"
        tool = local / "dfu/dfu-programmer.exe"
        configure = powershell + [str(installed / "tools/Setup-UC3Bduino.ps1"),
                                  "-ToolRoot", str(local), "-Offline"]
        run(configure, "offline-reuse")
        if "4.3.2" not in run([str(gcc), "--version"], "cached-compiler"):
            raise RuntimeError("Incorrect external compiler")
        for library in ("UC3Bduino_ILI9341", "UC3Bduino_SD", "UC3BduinoExamples"):
            if not (installed / "libraries" / library / "library.properties").is_file():
                raise RuntimeError("Missing library " + library)
        for src in (ROOT / "arduino/hardware/uc3bduino/avr32/libraries").rglob("*"):
            if src.is_file() and not (installed / "libraries" / src.relative_to(
                    ROOT / "arduino/hardware/uc3bduino/avr32/libraries")).is_file():
                raise RuntimeError("Missing library file " + str(src))
    elif staged:
        tools = data / "packages/uc3bduino/tools"
        gcc = tools / "avr32-toolchain/4.3.2-atmel1/bin/avr32-gcc.exe"
        tool = tools / "dfu-programmer/1.1.0/dfu-programmer.exe"
        if "4.3.2" not in run([str(gcc), "--version"], "runtime-gcc"):
            raise RuntimeError("Incorrect runtime compiler")
        for dep in meta["tools"]:
            system = dep["systems"][0]
            cached = work / "downloads/packages" / system["archiveFileName"]
            if hashlib.sha256(cached.read_bytes()).hexdigest() != system["checksum"].split(":")[1]:
                raise RuntimeError("Incorrect tool archive")
    else:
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
            if (staged or assisted) and gcc.parent.as_posix().lower() not in flags.replace("\\", "/").replace("//", "/").lower():
                raise RuntimeError("Compiler not resolved from installed tools")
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
    if assisted:
        setup += ["-ToolchainPath", str(local)]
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
        auto = work / "build" / f"auto-{mhz}"
        run(command + ["--build-path", str(auto)], f"auto-compile-{mhz}")
        run([sys.executable, str(ROOT / "tests/verify_firmware.py"), str(auto),
             "--basename", "AutoFlashTest.ino"], f"auto-{mhz}-layout")
        # A sketch without SerialUSB calls must still accept the next upload.
        build = work / "build" / f"empty-auto-{mhz}"
        run(cli + ["compile", "--fqbn", FQBN + f":osc0={mhz}MHz", "--build-path", str(build),
                   str(sketch.parent / "ArduinoMinimal")] + extra, f"empty-auto-{mhz}")
        run([sys.executable, str(ROOT / "tests/verify_firmware.py"), str(build),
             "--basename", "ArduinoMinimal.ino"], f"empty-{mhz}-layout")
        lines = (build / "ArduinoMinimal.ino.map").read_text(errors="replace").splitlines()
        symbols = {line.split()[-1] for line in lines if line.lstrip().startswith("0x8000")}
        for symbol in ("usb_cdc_begin", "usb_boot_touch_lines", "uc3b_bootloader_prepare"):
            if symbol not in symbols:
                raise RuntimeError(f"Empty sketch missing {symbol} at {mhz} MHz")
    for backend in ("twi", "soft"):
        for mhz in (12, 16):
            for example in ("HardwareI2CScanner", "HardwareI2CEEPROMTest"):
                fqbn = FQBN + f":osc0={mhz}MHz,wire={backend}"
                label = f"{example}-{backend}-{mhz}"
                build = work / "build" / label
                run(cli + ["compile", "--fqbn", fqbn, "--build-path", str(build),
                           str(sketch.parent / example)] + extra, label)
                run([sys.executable, str(ROOT / "tests/verify_firmware.py"), str(build),
                     "--basename", example + ".ino"], label + "-layout")
    run(setup, "restore-manual")
    props = run(command + ["--show-properties=expanded"], "manual-properties")
    if "tools/AutoUpload.ps1" in props or "-DUC3BDUINO_FACTORY_DFU_GP31" in props:
        raise RuntimeError("Auto-upload still enabled after restoring default setup")
    print(f"Installed test completed: {url}", flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    modes = parser.add_mutually_exclusive_group()
    modes.add_argument("--assisted", action="store_true")
    modes.add_argument("--staged", action="store_true")
    parser.add_argument("work", type=Path, help="New isolated test directory")
    parser.add_argument("--local-assets", type=Path, help="Serve a local preview of the release archive")
    args = parser.parse_args()
    if (args.assisted or args.staged) and not args.local_assets:
        parser.error("--assisted or --staged requires --local-assets")
    if VERSION.endswith("-dev") and not args.local_assets:
        parser.error("Use --local-assets with a development preview")
    work = args.work.resolve()
    work.mkdir(parents=True, exist_ok=False)
    with index_url(args.local_assets, work) as url:
        validate(work, url, args.staged, args.assisted)
