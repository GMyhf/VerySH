"""Package the already-built IDE; keep the light and Python portable variants distinct."""
from pathlib import Path
import hashlib,json,zipfile,argparse
ROOT=Path(__file__).resolve().parents[1]
version=json.loads((ROOT/'editor/package.json').read_text(encoding='utf8'))['version']
parser=argparse.ArgumentParser();parser.add_argument('--portable',default='portable');args=parser.parse_args()
portable=Path(args.portable)
if portable.parts!=('portable',):raise SystemExit('Use the current portable directory; versioned release copies are not retained')
archives=[]
for name,folder,python in [('VerySh-Studio-portable.zip',args.portable,False),('VerySh-Studio-portable-python.zip',args.portable,True),('VerySh-Studio-website.zip','website',True)]:
    base=ROOT/'dist'/folder
    if 'python.zip' in name and not (base/'runtime/python/python.exe').exists():
        raise SystemExit('The full portable package requires dist/runtime/python/python.exe')
    target=ROOT/'dist'/name
    with zipfile.ZipFile(target,'w',zipfile.ZIP_DEFLATED,compresslevel=6) as out:
        for path in sorted(base.rglob('*')):
            relative=path.relative_to(base)
            if path.is_file() and '__pycache__' not in relative.parts and not (not python and relative.as_posix().startswith('runtime/python/')):
                out.write(path,relative.as_posix())
    with zipfile.ZipFile(target) as check:
        assert check.testzip() is None
    archives.append({'file':name,'bytes':target.stat().st_size,'sha256':hashlib.sha256(target.read_bytes()).hexdigest()})
for target in (ROOT/'dist/installers').glob(f'*_{version}_*-setup.exe'):
    archives.append({'file':target.relative_to(ROOT/'dist').as_posix(),'bytes':target.stat().st_size,'sha256':hashlib.sha256(target.read_bytes()).hexdigest()})
package=ROOT/'dist/VerySh-AutoPKU.zip'
with zipfile.ZipFile(package,'w',zipfile.ZIP_DEFLATED,compresslevel=6) as out:
    for folder in ['modules/autopku','interop/autopku']:
        for path in sorted((ROOT/folder).rglob('*')):
            if path.is_file() and not {'bin','__pycache__'}&set(path.parts):out.write(path,path.relative_to(ROOT).as_posix())
    for filename in ['interop/autopku_bridge.py','tools/fetch_pku3b.py','docs/AUTOPKU.md','samples/autopku/main.verysh','samples/autopku/configure.verysh']:out.write(ROOT/filename,filename)
    out.writestr('README.txt','Requires VerySh 0.6+. Merge modules/ and interop/ into the runtime directory. Run python tools/fetch_pku3b.py for the current platform binary, or use Configure to select an existing pku3b. See docs/AUTOPKU.md.\n')
for target in [package,*sorted((ROOT/'dist').glob('VerySh-linux-*.tar.gz')),*sorted((ROOT/'dist').glob('VerySh-darwin-*.tar.gz'))]:
    archives.append({'file':target.name,'bytes':target.stat().st_size,'sha256':hashlib.sha256(target.read_bytes()).hexdigest()})
manifest={'version':version,'abi':2,'payload':7,'architectures':['x64','x86'],'artifacts':archives}
(ROOT/'dist/release-manifest.json').write_text(json.dumps(manifest,ensure_ascii=False,indent=2)+'\n',encoding='utf8')
print(json.dumps(manifest,ensure_ascii=False,indent=2))
