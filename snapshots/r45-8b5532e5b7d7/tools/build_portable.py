"""Build Studio with the shared C++/Rust runtime for the current POSIX host.
Build dependencies: CMake, C++17, OpenSSL, Rust, Python, Node/npm.
Python and Node are NOT language runtime dependencies. --desktop needs Tauri.
"""
from pathlib import Path
import argparse,json,os,platform,shutil,subprocess,sys,tarfile
ROOT=Path(__file__).resolve().parents[1]
def run(*args,**kw):subprocess.run(args,cwd=ROOT,check=True,**kw)
def main():
    ap=argparse.ArgumentParser(description=__doc__);ap.add_argument('--desktop',action='store_true');ap.add_argument('--skip-frontend',action='store_true');ap.add_argument('--runtime-only',action='store_true');ap.add_argument('--skip-runtime',action='store_true');ap.add_argument('--output',type=Path);args=ap.parse_args()
    osname=platform.system().lower();arch=platform.machine().lower();out=(args.output or ROOT/'dist'/f'VerySh-{osname}-{arch}').resolve();runtime=out if args.runtime_only else out/'runtime';runtime.mkdir(parents=True,exist_ok=True)
    build=ROOT/'.cache'/('cmake-linux' if osname=='linux' else 'cmake-macos')
    if not args.skip_runtime:
        cmake=os.environ.get('VERYSH_CMAKE','cmake')
        run(cmake,'-S',str(ROOT),'-B',str(build),'-DCMAKE_BUILD_TYPE=Release')
        run(cmake,'--build',str(build),'--parallel','4')
    if not (build/'bin/vwtcc').is_file():raise RuntimeError('Build the shared native runtime first')
    shutil.copytree(build/'bin',runtime,dirs_exist_ok=True)
    for old in ['portable/verysh.py','portable/syntax.mjs']:
        (runtime/old).unlink(missing_ok=True)
    for folder in ['modules','interop','docs']:
        shutil.copytree(ROOT/folder,runtime/folder,dirs_exist_ok=True,ignore=shutil.ignore_patterns('__pycache__','*.pyc','bin'))
    shutil.copytree(ROOT/'samples',runtime/'samples',dirs_exist_ok=True,ignore=shutil.ignore_patterns('*.exe','*.dll','*.bindings.json','*.h','*.hpp'))
    (runtime/'generated/sample_cpp').mkdir(parents=True,exist_ok=True)
    shutil.copyfile(ROOT/'generated/sample_cpp/module.verysh',runtime/'generated/sample_cpp/module.verysh')
    shutil.copyfile(ROOT/'generated/python_math.verysh',runtime/'generated/python_math.verysh')
    for file in ['README.md','THIRD_PARTY.md']:shutil.copyfile(ROOT/file,runtime/file)
    # Only include a binary built for this OS; never accidentally ship the host's .exe.
    if not args.runtime_only:
        run(sys.executable,str(ROOT/'tools/fetch_pku3b.py'),'--output',str(runtime/'interop/autopku/bin'))
    if args.runtime_only:return
    npm='npm.cmd' if os.name=='nt' else 'npm'
    if not args.skip_frontend:run(npm,'--prefix','editor','ci','--no-audit','--no-fund');run(npm,'--prefix','editor','run','build')
    website=out/'website'
    if not (ROOT/'editor/dist/index.html').is_file():raise RuntimeError('Build the frontend before publishing')
    # The website is generated staging, so replace it rather than retaining
    # obsolete hashed assets from each prior release.
    if website.exists():
        if website.is_symlink() or website.resolve().parent!=out:raise RuntimeError('Invalid website staging path')
        shutil.rmtree(website)
    shutil.copytree(ROOT/'editor/dist',website)
    target=ROOT/'.cache'/('studio-'+osname);env=dict(os.environ,CARGO_TARGET_DIR=str(target))
    if args.desktop:env['TAURI_CONFIG']=json.dumps({'bundle':{'resources':{str(runtime)+'/':'runtime/',str(out/'website')+'/':'website/'}}})
    manifest='editor/src-tauri/Cargo.toml' if args.desktop else 'editor/server/Cargo.toml'
    run('cargo','build','--release','--manifest-path',manifest,env=env)
    binary=('verysh-studio' if args.desktop else 'verysh-studio-server')+('.exe' if os.name=='nt' else '')
    shutil.copy2(target/'release'/binary,out/binary)
    (out/'README.txt').write_text('VerySh Studio · shared C++ IR runtime\nPython 3.10+ is only needed for Python/OpenAI/AutoPKU libraries. Node is not needed to run VerySh.\n'+('Launch ./verysh-studio\n' if args.desktop else 'Launch ./verysh-studio-server --serve; open http://127.0.0.1:32123\n')+'Run files: ./runtime/vwtcc runtime/samples/python/basics.verysh\nSee runtime/docs/CROSS_PLATFORM.md for supported features.\n',encoding='utf8')
    archive=out.with_suffix('.tar.gz')
    with tarfile.open(archive,'w:gz') as tar:tar.add(out,arcname=out.name)
    print(archive)
if __name__=='__main__':main()
