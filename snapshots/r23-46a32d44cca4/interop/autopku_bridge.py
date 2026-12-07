"""AutoPKU workflow assets and a typed adapter for pku3b 0.16.1.

Upstream workflow Markdown is returned as data; importing the package never
executes it, installs tools, authenticates, or submits anything.
"""
from pathlib import Path
import json,os,re,shutil,subprocess

ROOT=Path(__file__).resolve().parent/'autopku'
settings={'executable':'','config':'','timeout':60}
ANSI=re.compile(r'\x1b\[[0-?]*[ -/]*[@-~]')

def executable():
    selected=settings['executable'] or os.environ.get('PKU3B_BINARY','')
    if selected:return str(Path(selected).expanduser())
    bundled=ROOT/'bin'/('pku3b.exe' if os.name=='nt' else 'pku3b')
    return str(bundled) if bundled.is_file() else shutil.which('pku3b')

def run(arguments,as_json=False):
    binary=executable()
    if not binary:raise FileNotFoundError('pku3b 0.16.1 is not installed. Run tools/fetch_pku3b.py or AutoPKU Configure with an executable path; log in with pku3b init in a terminal.')
    cmd=[binary]
    if settings['config']:cmd+=['--config',settings['config']]
    cmd+=arguments
    try:
        result=subprocess.run(cmd,stdin=subprocess.DEVNULL,capture_output=True,text=True,encoding='utf8',errors='replace',timeout=settings['timeout'],env=dict(os.environ,NO_COLOR='1'),creationflags=subprocess.CREATE_NO_WINDOW if os.name=='nt' else 0)
    except subprocess.TimeoutExpired:raise TimeoutError('pku3b exceeded the configured timeout') from None
    stdout=ANSI.sub('',result.stdout).strip();stderr=ANSI.sub('',result.stderr).strip()
    if result.returncode:raise RuntimeError(f'pku3b exited {result.returncode}: {stderr or stdout}')
    return json.loads(stdout) if as_json else stdout

def identifier(value):
    if not isinstance(value,str) or not re.fullmatch('[A-Za-z0-9_-]+',value) or value.startswith('-'):raise ValueError('Invalid pku3b identifier')
    return value

def dispatch(operation,args):
    if operation=='info':return json.loads((ROOT/'package.json').read_text(encoding='utf8'))
    if operation=='configure':
        options=args[0]
        if not isinstance(options,dict) or set(options)-settings.keys():raise ValueError('Configure accepts executable, config and timeout')
        updated=dict(settings,**options)
        if not isinstance(updated['timeout'],(int,float)) or not 1<=updated['timeout']<=600:raise ValueError('timeout must be 1..600 seconds')
        for key in ['executable','config']:
            if not isinstance(updated[key],str) or '\0' in updated[key]:raise ValueError(key+' must be a path String')
            if updated[key]:updated[key]=str(Path(updated[key]).expanduser().resolve())
        settings.update(updated);return True
    if operation=='available':return executable() is not None and (Path(executable()).is_file() or shutil.which(executable()) is not None)
    if operation=='version':return run(['--version'])
    if operation=='workflows':return sorted(p.relative_to(ROOT/'upstream').as_posix() for p in (ROOT/'upstream').rglob('*.md'))
    if operation=='workflow':
        base=(ROOT/'upstream').resolve();path=(base/args[0]).resolve()
        if not path.is_relative_to(base) or path.suffix!='.md':raise ValueError('Choose a Markdown path returned by Workflows List')
        return path.read_text(encoding='utf8')
    if operation=='assignments':return run(['assignment','list']+(['--all-term'] if args[0] else []))
    if operation=='announcements':return run(['announcement','list']+(['--all-term'] if args[0] else []))
    if operation=='announcement':return run(['announcement','show',identifier(args[0])])
    if operation=='timetable':return run(['coursetable','--raw'],as_json=True)
    if operation=='courses':return run(['syllabus','show'])
    if operation=='download':return run(['assignment','download',identifier(args[0]),'--dir',str(Path(args[1]).resolve())])
    if operation=='submit':
        path=Path(args[1]).resolve()
        if not path.is_file():raise FileNotFoundError('Submission file does not exist')
        return run(['assignment','submit',identifier(args[0]),str(path)])
    raise ValueError('Unknown AutoPKU operation: '+operation)
