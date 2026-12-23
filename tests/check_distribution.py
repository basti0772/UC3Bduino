# SPDX-License-Identifier: MIT
"""Check staged or release output without executing any vendor code."""
from hashlib import sha256
import json
from pathlib import Path
import re
import sys
from zipfile import ZipFile

root = Path(__file__).resolve().parents[1]
out = Path(sys.argv[1])
index = 'package_uc3bduino_index.json'
old = json.loads((root / index).read_bytes())
data = json.loads((out / index).read_bytes())
candidate = data["packages"][0]["platforms"].pop(0)
assert data == old, "Existing feed changed"
assert candidate['version'] == (root / 'VERSION').read_text().strip()
assert not candidate['toolsDependencies']
sums = dict()
for line in (out / 'SHA256SUMS.txt').read_text().splitlines():
    digest, name = line.split('  ')
    assert Path(name).name == name and name not in sums
    assert sha256((out / name).read_bytes()).hexdigest() == digest, name
    sums[name] = digest
assert set(sums) == {p.name for p in out.iterdir()} - {'SHA256SUMS.txt'}
archive = out / candidate['archiveFileName']
assert candidate['checksum'] == 'SHA-256:' + sums[archive.name]
assert int(candidate['size']) == archive.stat().st_size
assert candidate['url'].endswith('/' + archive.name)
with ZipFile(archive) as z:
    paths = {p.partition('/')[2]: p for p in z.namelist()}
    assert len(paths) == len(z.namelist())
    for name, path in paths.items():
        assert path.startswith(archive.stem + '/') and '..' not in Path(name).parts
        assert not name.lower().endswith(('.exe', '.dll', '.zip', '.sys', '.a', '.o', '.bin', '.local.txt'))
        z.read(path).decode('utf-8')
    for name in ['LICENSE', 'docs/DISTRIBUTION_LICENSES.md', 'docs/THIRD_PARTY_NOTICES.md',
                 'tools/Setup-UC3Bduino.ps1', 'tools/setup-boards-manager.ps1',
                 'libraries/UC3Bduino_SD/examples/ReadFile/ReadFile.ino']:
        assert name in paths, name
    seen = set()
    for line in z.read(paths['tools/tool-files.txt']).decode().splitlines():
        p, offset, packed, size, digest = line.split('|')
        assert re.fullmatch(r'(?:bin|avr32|lib|libexec|dfu)/[a-zA-Z0-9_+./-]+', p)
        assert p.lower() not in seen and '..' not in p
        seen.add(p.lower())
        assert 0 <= int(offset) <= int(offset) + int(packed) <= 51312781
        assert int(size) >= 0 and re.fullmatch('[a-f0-9]{64}', digest)
    assert len(seen) == 1123
print('PASS: source-only core, unchanged history, checksums and verified file inventory')
