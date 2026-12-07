"""AutoPKU workflow assets and a typed adapter for pku3b 0.16.1.

Upstream workflow Markdown is returned as data; importing the package never
executes it, installs tools, authenticates, or submits anything.
"""
from pathlib import Path
import atexit,hashlib,json,math,os,platform,re,subprocess,tempfile,threading

ROOT=Path(__file__).resolve().parent/'autopku'
settings={'timeout':60}
_lock=threading.RLock()
_verified=None
_session=None
_external_config=True
_otp=''
ANSI=re.compile(r'\x1b\[[0-?]*[ -/]*[@-~]')

def executable():
    """Resolve only the library-owned payload, independently of cwd/PATH."""
    global _verified
    key={('Windows','AMD64'):'windows-x64',('Linux','x86_64'):'linux-x64',('Darwin','arm64'):'macos-arm64'}.get((platform.system(),platform.machine()))
    try:
        manifest=json.loads((ROOT/'runtime.json').read_text(encoding='utf8'))
        if manifest['format']!=1 or manifest['version']!='0.16.1':return None
        asset=manifest['assets'][key]
        name='pku3b.exe' if os.name=='nt' else 'pku3b'
        if asset['file']!=name:return None
        bundled=ROOT/'bin'/name;stat=bundled.stat()
        stamp=(str(bundled),stat.st_mtime_ns,stat.st_size,asset['sha256'])
        if stat.st_size!=asset['bytes']:return None
        if _verified!=stamp:
            if hashlib.sha256(bundled.read_bytes()).hexdigest()!=asset['sha256']:return None
            _verified=stamp
        return str(bundled)
    except (OSError,ValueError,KeyError,TypeError):return None

def _clear_session():
    global _session
    if _session is not None:
        current=_session;_session=None
        current['file'].close();current['folder'].cleanup()

atexit.register(_clear_session)

def run(arguments,as_json=False):
    with _lock:
        binary=executable()
        if not binary:raise FileNotFoundError('AutoPKU 内置运行组件缺失或损坏，请修复 VerySh/AutoPKU 包；代码无需填写 exe 路径。')
        cmd=[binary]
        if arguments!=['--version']:
            if _session:cmd+=['--config',str(_session['config']),'--cache-dir',str(_session['cache'])]
            elif not _external_config:raise RuntimeError('AutoPKU 当前会话已退出，请调用 Login 重新登录。')
        arguments=list(arguments)
        if _otp and arguments[0] in ('announcement','assignment','coursetable'):arguments[1:1]=['--otp-code',_otp]
        cmd+=arguments
        try:
            result=subprocess.run(cmd,stdin=subprocess.DEVNULL,capture_output=True,text=True,encoding='utf8',errors='replace',timeout=settings['timeout'],env=dict(os.environ,NO_COLOR='1'),creationflags=subprocess.CREATE_NO_WINDOW if os.name=='nt' else 0)
        except subprocess.TimeoutExpired:raise TimeoutError('AutoPKU 调用超时，可用 Configure 调整 timeout。') from None
        stdout=ANSI.sub('',result.stdout).strip();stderr=ANSI.sub('',result.stderr).strip()
        if result.returncode:
            message=stderr or stdout
            for secret in ((_session or {}).get('password',''),_otp):
                if secret:message=message.replace(secret,'[已隐藏]')
            if 'read config' in message.lower() or 'pku3b init' in message:raise RuntimeError('AutoPKU 尚未配置账户，请调用 Login ( 用户名 密码 验证码 )；无需运行外部初始化命令。')
            if 'OTP' in message or '手机令牌' in message:raise RuntimeError('AutoPKU 需要有效的手机令牌，请通过 SetOTP 或 Login 传入验证码。')
            raise RuntimeError(f'AutoPKU 调用失败 ({result.returncode}): {message}')
        return json.loads(stdout) if as_json else stdout

def otp(value):
    if not isinstance(value,str) or value and not re.fullmatch('[0-9]{6,10}',value):raise ValueError('验证码必须为空字符串或 6—10 位数字。')
    return value

def login(username,password,code):
    global _session,_external_config,_otp
    if not isinstance(username,str) or not username.strip() or '\0' in username:raise ValueError('用户名必须是非空 String。')
    if not isinstance(password,str) or not password or '\0' in password:raise ValueError('密码必须是非空 String。')
    code=otp(code)
    with _lock:
        # Passwords are never put in command arguments or saved projects. On
        # Windows the kernel also deletes this file if the worker is killed.
        previous,external,previous_otp=_session,_external_config,_otp
        folder=tempfile.TemporaryDirectory(prefix='verysh-autopku-')
        config_file=None
        try:
            config_file=tempfile.NamedTemporaryFile(mode='w+',encoding='utf8',prefix='session-',suffix='.toml',dir=folder.name,delete=True)
            config=Path(config_file.name);config_file.write('username = '+json.dumps(username.strip(),ensure_ascii=False)+'\npassword = '+json.dumps(password,ensure_ascii=False)+'\n');config_file.flush();config.chmod(0o600)
            _session={'folder':folder,'file':config_file,'config':config,'cache':Path(folder.name)/'cache','password':password};_external_config=False;_otp=code
            run(['announcement','--force','list'])
        except Exception:
            _session,_external_config,_otp=previous,external,previous_otp
            if config_file is not None:config_file.close()
            folder.cleanup();raise
        if previous:previous['file'].close();previous['folder'].cleanup()
        return True

def identifier(value):
    if not isinstance(value,str) or not re.fullmatch('[A-Za-z0-9_-]+',value) or value.startswith('-'):raise ValueError('Invalid pku3b identifier')
    return value

def dispatch(operation,args):
    if operation=='info':return json.loads((ROOT/'package.json').read_text(encoding='utf8'))
    if operation=='configure':
        options=args[0]
        if not isinstance(options,dict) or set(options)-settings.keys():raise ValueError('Configure 只接受 timeout；exe 和登录配置路径由库管理，请删除 executable/config 项并使用 Login。')
        updated=dict(settings,**options)
        if type(updated['timeout']) not in (int,float) or not math.isfinite(updated['timeout']) or not 1<=updated['timeout']<=600:raise ValueError('timeout must be 1..600 seconds')
        with _lock:settings.update(updated)
        return True
    if operation=='available':return executable() is not None
    if operation=='version':return run(['--version'])
    if operation=='login':return login(*args)
    if operation=='set_otp':
        global _otp
        with _lock:_otp=otp(args[0])
        return True
    if operation=='logout':
        global _external_config
        with _lock:_external_config=False;_otp='';_clear_session()
        return True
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
