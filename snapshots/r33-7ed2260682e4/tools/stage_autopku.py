"""Update AutoPKU inside an existing Windows runtime without rebuilding it."""
import argparse,hashlib,json,shutil
from pathlib import Path
from package_autopku import ROOT,managed_payload

def stage(runtime):
    runtime=Path(runtime).resolve();lock,binary=managed_payload()
    for folder in ['modules/autopku','interop/autopku/upstream','samples/autopku']:
        shutil.copytree(ROOT/folder,runtime/folder,dirs_exist_ok=True,ignore=shutil.ignore_patterns('__pycache__'))
    for file in ['interop/autopku_bridge.py','interop/autopku/package.json','interop/autopku/pku3b-LICENSE','docs/AUTOPKU.md','docs/reference/modules/autopku/module.md']:
        target=runtime/file;target.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(ROOT/file,target)
    target=runtime/'interop/autopku/bin/pku3b.exe';target.parent.mkdir(parents=True,exist_ok=True)
    if not target.exists() or hashlib.sha256(target.read_bytes()).hexdigest()!=lock['assets']['windows-x64']['sha256']:shutil.copy2(binary,target)
    (runtime/'interop/autopku/runtime.json').write_text(json.dumps(lock,indent=2)+'\n',encoding='utf8')
    print('Updated managed AutoPKU:',runtime)

if __name__=='__main__':
    parser=argparse.ArgumentParser();parser.add_argument('runtime',type=Path);stage(parser.parse_args().runtime)
