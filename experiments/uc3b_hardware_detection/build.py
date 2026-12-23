# SPDX-License-Identifier: MIT
"""Compile one conservative UC3B application using the repository's startup and USB sources."""
from pathlib import Path
import argparse
import importlib.util
import subprocess
import sys

here = Path(__file__).resolve().parent
repo = here.parents[1]
out = here / 'build'
out.mkdir(exist_ok=True)
parser = argparse.ArgumentParser()
parser.add_argument('--bin', type=Path, required=True)
parser.add_argument('--vid', type=lambda s: int(s, 0), required=True)
parser.add_argument('--pid', type=lambda s: int(s, 0), required=True)
parser.add_argument('--legacy-auto', action='store_true', help='Only confirmed 0256 I/J/K factory DFU 1.0.2')
args = parser.parse_args()
if not (0 < args.vid <= 65535 and 0 < args.pid <= 65535):
    parser.error("Supply authorized nonzero USB IDs")

def tool(name, *opts):
    subprocess.run([args.bin.resolve() / ('avr32-' + name + '.exe'), *opts], cwd=out, check=True)

# Narrow the shared memory map without relaxing any of the vector/link assertions.
ld = (repo / 'linker/at32uc3b0256.ld').read_text(encoding='utf-8')
ld = ld.replace('248K', '56K').replace('32K - 4', '16K - 4')
if 'LENGTH = 56K' not in ld or 'LENGTH = 16K - 4' not in ld:
    sys.exit('Linker template changed')
(out / 'detect.ld').write_bytes(ld.encode())
src = repo / 'src'
sources = [src / 'startup/uc3_startup.S', src / 'hal/uc3b_bootloader.c']
sources += sorted((src / 'usb').glob('*.c')) + sorted((here / 'src').glob('*.c'))
flags = ['-mpart=uc3b0256', '-Os', '-ffunction-sections', '-fdata-sections', '-fno-common',
         '-Wall', '-Wextra', '-Werror', '-I'+str(src/'hal'), '-I'+str(src/'usb'),
         f'-DUC3BDUINO_USB_VENDOR_ID={args.vid}', f'-DUC3BDUINO_USB_PRODUCT_ID={args.pid}']
if args.legacy_auto:
    flags += ['-DUC3BDUINO_USB_AUTO_UPLOAD=1', '-DUC3BDUINO_FACTORY_DFU_GP31=1']
objects = []
for path in sources:
    obj = path.stem + '.o'
    tool('gcc', *flags, *(['-std=gnu99'] if path.suffix=='.c' else []), '-c', path, '-o', obj)
    objects.append(obj)
tool('gcc',flags[0],'-nostartfiles','-nostdlib','-Wl,--gc-sections,--no-undefined,-Map,firmware.map',
     '-Tdetect.ld',*objects,'-lc','-lgcc','-o','firmware.elf')
for fmt, suffix in [('ihex','hex'),('binary','bin')]:
    tool('objcopy','-O',fmt,'firmware.elf','firmware.'+suffix)
tool('size','firmware.elf')
spec = importlib.util.spec_from_file_location('layout',repo/'tests/verify_firmware.py')
layout = importlib.util.module_from_spec(spec)
spec.loader.exec_module(layout)
layout.FLASH_END = 0x80010000
layout.SRAM_END = 16*1024
layout.verify(out, False, 'firmware')
