"""Fetch the pinned official EasyX SDK locally, without executing its installer."""
import hashlib
import json
from pathlib import Path
import shutil
import struct
import subprocess
import tempfile
import urllib.request
import zlib

ROOT = Path(__file__).resolve().parents[1]
URL = 'https://easyx.cn/download/EasyX_26.9.25.exe'
SHA256 = '801b0495653dcca3a68eda3e70afaca7830308f523eef7839ff639799335adca'
SIZE = 548763
FILES = ['include/easyx.h', 'include/graphics.h',
         'lib_mingw_492/x86/libeasyx.a', 'lib_vc2015/x64/EasyXa.lib', 'lib_vc2015/x86/EasyXa.lib', 'readme.txt']


def main():
    destination = ROOT / 'third_party/easyx'
    manifest = destination / 'provenance.json'
    if manifest.exists():
        info = json.loads(manifest.read_text(encoding='utf8'))
        if info.get('archive_sha256') == SHA256 and all(
            (destination / name).is_file() and
            hashlib.sha256((destination / name).read_bytes()).hexdigest() == info['files'].get(name)
            for name in FILES
        ):
            print('Pinned EasyX 26.9.25 SDK already verified.')
            return
        if any((destination / name).exists() and hashlib.sha256((destination / name).read_bytes()).hexdigest() != digest for name,digest in info['files'].items()):
            raise SystemExit('Local EasyX SDK differs from its provenance. Preserve your changes before fetching again.')
    cache = ROOT / '.cache/easyx'
    cache.mkdir(parents=True, exist_ok=True)
    archive = cache / 'EasyX_26.9.25.exe'
    if not archive.exists():
        with urllib.request.urlopen(URL, timeout=60) as response:
            data = response.read(SIZE + 1)
        if len(data) != SIZE or hashlib.sha256(data).hexdigest() != SHA256:
            raise SystemExit('Official archive changed or download was incomplete; expected pinned SHA-256.')
        archive.write_bytes(data)
    data = archive.read_bytes()
    if len(data) != SIZE or hashlib.sha256(data).hexdigest() != SHA256:
        raise SystemExit('Cached EasyX archive does not match the pinned SDK.')
    position = -1
    while True:
        position = data.find(b'7z\xbc\xaf\x27\x1c', position + 1)
        if position < 0:
            raise SystemExit('Validated 7-Zip payload not found.')
        header = data[position:position+32]
        if len(header) != 32 or zlib.crc32(header[12:]) != struct.unpack_from('<I', header, 8)[0]:
            continue
        offset, size, crc = struct.unpack_from('<QQI', header, 12)
        start = position + 32 + offset
        if start + size <= len(data) and zlib.crc32(data[start:start+size]) == crc:
            break
    sevenzip = cache / 'sdk.7z'
    sevenzip.write_bytes(data[position:])
    # Only named SDK members are extracted. Setup.exe is never extracted or run.
    staging_parent = ROOT / 'third_party'
    staging_parent.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(prefix='easyx-', dir=staging_parent) as temporary:
        staging = Path(temporary)
        subprocess.run(['tar', '-xf', str(sevenzip), '-C', str(staging), *FILES], check=True)
        info = {'version': '26.9.25', 'url': URL, 'archive_sha256': SHA256,
                'copyright': 'https://easyx.cn/copyright', 'files': {}}
        for name in FILES:
            candidate = staging / name
            if not candidate.is_file() or candidate.is_symlink():
                raise SystemExit(f'SDK member is not a regular file: {name}')
            info['files'][name] = hashlib.sha256(candidate.read_bytes()).hexdigest()
        destination.mkdir(exist_ok=True)
        for name in FILES:
            target = destination / name
            if target.exists() and target.read_bytes() != (staging / name).read_bytes():
                raise SystemExit(f'Refusing to overwrite a modified SDK file: {target}')
            target.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(staging / name, target)
        manifest.write_text(json.dumps(info, indent=2), encoding='utf8')
    print('Verified official EasyX 26.9.25 (TDM-GCC 4.9.2 x86) SDK fetched locally.')


if __name__ == '__main__':
    main()
