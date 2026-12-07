"""Fetch pinned pku3b for this platform, verify SHA-256, extract only the executable."""
from pathlib import Path
import argparse,hashlib,io,json,platform,tarfile,urllib.request,zipfile
VERSION='0.16.1'
ASSETS={
 'windows-x64':('x86_64-pc-windows-msvc.zip','ae0e596bfca6e54e53297541e3e43b17fedca7defe002ba20d3c5013ddea60b0'),
 'linux-x64':('x86_64-unknown-linux-gnu.tar.gz','d5c04182109c48080bd58465db36ac94f5cf4a152af43df5b853566b4ccb60de'),
 'macos-arm64':('aarch64-apple-darwin.tar.gz','bd7a4329c5ac688d8392e21728473b43f6ac40b72907f613de5618ab15919ac7'),
}
def main():
    default={'Windows':'windows-x64','Linux':'linux-x64','Darwin':'macos-arm64'}.get(platform.system(),'unsupported')
    parser=argparse.ArgumentParser();parser.add_argument('--platform',default=default,choices=ASSETS);parser.add_argument('--output',type=Path,default=Path(__file__).resolve().parents[1]/'interop/autopku/bin');args=parser.parse_args()
    if args.platform not in ASSETS:parser.error('Unsupported platform; build pku3b from upstream source')
    suffix,digest=ASSETS[args.platform];filename=f'pku3b-{VERSION}-{suffix}'
    data=urllib.request.urlopen('https://github.com/sshwy/pku3b/releases/download/'+VERSION+'/'+filename,timeout=60).read()
    if hashlib.sha256(data).hexdigest()!=digest:raise RuntimeError('pku3b archive checksum mismatch')
    name='pku3b.exe' if suffix.endswith('.zip') else 'pku3b'
    if suffix.endswith('.zip'):
        with zipfile.ZipFile(io.BytesIO(data)) as archive:content=archive.read(next(n for n in archive.namelist() if n.endswith('/'+name)))
    else:
        with tarfile.open(fileobj=io.BytesIO(data),mode='r:gz') as archive:content=archive.extractfile(next(m for m in archive.getmembers() if m.isfile() and m.name.endswith('/'+name))).read()
    args.output.mkdir(parents=True,exist_ok=True);target=args.output/name;target.write_bytes(content);target.chmod(0o755)
    lock_path=args.output.parent/'runtime.json'
    lock=json.loads(lock_path.read_text(encoding='utf8')) if lock_path.exists() else {'format':1,'version':VERSION,'assets':{}}
    if lock.get('format')!=1 or lock.get('version')!=VERSION:raise RuntimeError('Incompatible AutoPKU payload manifest')
    lock['assets'][args.platform]={'file':name,'bytes':len(content),'sha256':hashlib.sha256(content).hexdigest()}
    lock_path.write_text(json.dumps(lock,indent=2)+'\n',encoding='utf8');print(target)
if __name__=='__main__':main()
