"""Build the ready-to-use Windows AutoPKU package with its managed payload."""
import hashlib,json,zipfile
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]

def managed_payload():
    lock=json.loads((ROOT/'interop/autopku/runtime.json').read_text(encoding='utf8'))
    asset=lock['assets']['windows-x64'];binary=ROOT/'interop/autopku/bin/pku3b.exe'
    if asset['file']!='pku3b.exe' or binary.stat().st_size!=asset['bytes'] or hashlib.sha256(binary.read_bytes()).hexdigest()!=asset['sha256']:raise RuntimeError('Invalid managed AutoPKU Windows payload')
    return dict(lock,assets={'windows-x64':asset}),binary

def package_autopku(target=None):
    target=Path(target or ROOT/'dist/VerySh-AutoPKU.zip')
    lock,binary=managed_payload()
    target.parent.mkdir(parents=True,exist_ok=True)
    with zipfile.ZipFile(target,'w',zipfile.ZIP_DEFLATED,compresslevel=6) as out:
        for folder in ['modules/autopku','interop/autopku']:
            for path in sorted((ROOT/folder).rglob('*')):
                if path.is_file() and not {'bin','__pycache__'}&set(path.parts) and path.name!='runtime.json':out.write(path,path.relative_to(ROOT).as_posix())
        out.write(binary,'interop/autopku/bin/pku3b.exe')
        out.writestr('interop/autopku/runtime.json',json.dumps(lock,indent=2)+'\n')
        for filename in ['interop/autopku_bridge.py','docs/AUTOPKU.md','samples/autopku/main.verysh','samples/autopku/configure.verysh','samples/autopku/login.verysh']:out.write(ROOT/filename,filename)
        out.writestr('README.txt','AutoPKU for VerySh Windows (full runtime with Python). Merge modules/ and interop/ into runtime/. Import PKU & "autopku" and call functions directly. The managed backend is included; no executable path, PATH setup, download or external init command is required. Login accepts username, password and an optional OTP string (use "" if not needed). See docs/AUTOPKU.md.\n')
    return target

if __name__=='__main__':print(package_autopku())
