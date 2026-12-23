#!/usr/bin/env python3
"""Build a private loopback-only Arduino feed from the owner's Disk1 media."""
import argparse
import hashlib
import importlib.util
import json
from pathlib import Path
import subprocess
import tempfile
import urllib.request
from zipfile import ZipFile, ZipInfo, ZIP_STORED

ROOT = Path(__file__).resolve().parents[1]
INDEX = "package_uc3bduino_index.json"
MEDIA = {
    "data1.cab": "f7ca08c20379cb91d6274f4af4214efc9627713bf55f9ff9065b284d161a3f9d",
    "data1.hdr": "a2971606f1ba9a622cee62eab43600678a4a3d9164e2162e8ed8b5bb6f5fdc2c",
    "data2.cab": "d9863072060e17c7837459cacc81b0762b3a8ccde5f5073d5cb0fbc9e2bd3a0b",
}
DFU = "dfu-programmer-x64-1.1.0.zip"
DFU_HASH = "0ab135fd9f7c54d142fdd9112f2183d82f5a362032dc3d52860a84756fe96e27"
GCC = "avr32-toolchain"
VER = "4.3.2-atmel1"
LIB = "gcc/avr32/4.3.2/"
DLLS = ("libgmp-3.dll", "libmpfr-1.dll", "libintl.dll", "libintl3.dll", "libiconv2.dll")


def sha(p):
    return hashlib.sha256(p.read_bytes()).hexdigest()


def compiler(root):
    files = {}

    def add(src, dst=None):
        files[dst or src] = (root / src).read_bytes()

    for name in ("gcc", "g++", "ar", "as", "ld", "objcopy", "size", "nm", "readelf", "objdump"):
        add("bin/avr32-" + name + ".exe")
    for name in ("as", "ld", "nm"):
        add("avr32/bin/" + name + ".exe")
    for name in ("cc1", "cc1plus", "collect2"):
        add("libexec/" + LIB + name + ".exe")
    for dll in DLLS:
        for folder in ("bin/", "avr32/bin/", "libexec/" + LIB):
            add("bin/" + dll, folder + dll)
    for folder in ("avr32/include", "lib_gcc/avr32/4.3.2/include", "lib_gcc/avr32/4.3.2/include-fixed"):
        for p in (root / folder).rglob("*"):
            if p.is_file():
                src = p.relative_to(root).as_posix()
                add(src, src.replace("lib_gcc/", "lib/gcc/"))
    for name in ("libc.a", "libm.a"):
        add("avr32/lib/ucr1/" + name)
    add("lib_gcc/avr32/4.3.2/ucr1/libgcc.a", "lib/" + LIB + "ucr1/libgcc.a")
    for header in ("avr32/include/avr32/uc3b0256.h", "lib/" + LIB + "include/stddef.h"):
        if header not in files:
            raise ValueError(header)
    files["PROVENANCE.txt"] = ("Private use only. Atmel AVR32 GNU Toolchain 2.4.2 Disk1\n"
                               + SETUP + "\nSHA256 " + SETUP_HASH + "\n" + json.dumps(MEDIA, indent=2) + "\n").encode()
    files["TOOLCHAIN.md"] = (ROOT / "docs/TOOLCHAIN.md").read_text(encoding="utf-8").encode()
    return files


def package(path, files):
    with ZipFile(path, "x") as z:
        for dest, data in sorted(files.items()):
            info = ZipInfo(path.stem + "/" + dest, (2000, 1, 1, 0, 0, 0))
            info.create_system = 3
            info.external_attr = 0o100644 << 16
            z.writestr(info, data, compress_type=ZIP_STORED)


SETUP = "https://ww1.microchip.com/downloads/archive/avr32-gnu-toolchain-2.4.2-setup.exe"
SETUP_HASH = "367ad80c64daaa3a5749d70eea56acac611c440eaf057214384dd59be74db13b"


def fetch(url, path, digest):
    with urllib.request.urlopen(url, timeout=120) as response:
        payload = response.read(64 * 1024 * 1024)
    if hashlib.sha256(payload).hexdigest() != digest:
        raise ValueError(f"Unexpected download checksum for {url}")
    path.write_bytes(payload)


def media(directory):
    # Only for this exact historical InstallShield build. Never run the installer.
    setup = directory / "setup.exe"
    fetch(SETUP, setup, SETUP_HASH)
    data = setup.read_bytes()
    for name, start, length in (("data1.cab", 458793, 850485), ("data1.hdr", 1309319, 214064),
                                ("data2.cab", 1523426, 48437548)):
        (directory / name).write_bytes(data[start:start + length])
    return directory


def main(args):
    out = args.output.resolve()
    out.mkdir(parents=True, exist_ok=False)
    with tempfile.TemporaryDirectory() as tmp, tempfile.TemporaryDirectory() as raw:
        disk = args.disk or media(Path(raw))
        for name, digest in MEDIA.items():
            if sha(disk / name) != digest:
                raise ValueError("Unexpected Atmel media " + name)
        subprocess.run([str(args.unshield.resolve()), "x", (disk / "data1.cab").resolve().as_posix()],
                       cwd=tmp, check=True, stdout=subprocess.DEVNULL)
        tool = out / f"uc3bduino-{GCC}-{VER}-windows-x64.zip"
        package(tool, compiler(Path(tmp)))
    spec = importlib.util.spec_from_file_location("builder", ROOT / "scripts/build-boards-package.py")
    builder = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(builder)
    version = (ROOT / "VERSION").read_text().strip()
    files = builder.assemble(version)
    files["platform.txt"] = files["platform.txt"].replace(
        b"compiler.path=\n", b"compiler.path={runtime.tools.avr32-toolchain.path}/bin/\n").replace(
        b"tools.uc3bdfu.path=auto", b"tools.uc3bdfu.path={runtime.tools.dfu-programmer.path}/dfu-programmer.exe")
    core = out / f"uc3bduino-avr32-{version}.zip"
    package(core, files)
    data = json.loads((ROOT / INDEX).read_bytes())
    pkg = data["packages"][0]
    base = f"http://127.0.0.1:{args.port}/"

    def asset(path):
        return dict(url=base + path.name, archiveFileName=path.name, size=str(path.stat().st_size),
                    checksum="SHA-256:" + sha(path))

    platform = dict(pkg["platforms"][0], version=version, toolsDependencies=[])
    platform.update(asset(core))
    pkg["platforms"].insert(0, platform)
    source = "https://github.com/dfu-programmer/dfu-programmer/releases/download/v1.1.0/" + DFU
    with tempfile.TemporaryDirectory() as tmp:
        upstream = Path(tmp) / DFU
        fetch(source, upstream, DFU_HASH)
        wrapped = out / "uc3bduino-dfu-programmer-1.1.0-windows-x64.zip"
        with ZipFile(upstream) as z:
            contents = {p: z.read(p) for p in z.namelist() if not p.endswith("/")}
        contents["PROVENANCE.txt"] = (source + "\nSHA256 " + DFU_HASH + "\n").encode()
        package(wrapped, contents)
    dfu = asset(wrapped)
    for name, ver, system in [(GCC, VER, asset(tool)), ("dfu-programmer", "1.1.0", dfu)]:
        platform["toolsDependencies"].append(dict(packager="uc3bduino", name=name, version=ver))
        pkg["tools"].append(dict(name=name, version=ver, systems=[dict(system, host="x86_64-mingw32")]))
    index = out / INDEX
    index.write_bytes((json.dumps(data, indent=2) + "\n").encode())
    (out / "SHA256SUMS.txt").write_bytes("".join(f"{sha(p)}  {p.name}\n" for p in (tool, wrapped, core, index)).encode())
    print(base + INDEX)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    parser.add_argument("--disk", type=Path, help="Local verified Disk1 instead of a fresh vendor download")
    parser.add_argument("--unshield", type=Path, required=True)
    parser.add_argument("--port", type=int, default=8765)
    main(parser.parse_args())
