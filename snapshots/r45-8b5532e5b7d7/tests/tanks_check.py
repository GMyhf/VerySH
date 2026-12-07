"""Actual two-client tank battles, portable EXEs, and owned-window input/rendering."""
from pathlib import Path
import ctypes as C
from ctypes import wintypes as W
import json, shutil, socket, subprocess, tempfile, time
from PIL import Image
ROOT=Path(__file__).resolve().parents[1]
HOST=ROOT/'.cache/cmake-x64/bin/vwtcc.exe'
def port():
 with socket.socket() as s:s.bind(('127.0.0.1',0));return s.getsockname()[1]
def own_window(process,timeout=6):
 user=C.WinDLL('user32',use_last_error=True);user.GetWindowThreadProcessId.argtypes=[W.HWND,C.POINTER(W.DWORD)];user.GetClassNameW.argtypes=[W.HWND,W.LPWSTR,C.c_int]
 user.PostMessageW.argtypes=[W.HWND,W.UINT,W.WPARAM,W.LPARAM];user.IsWindowVisible.argtypes=[W.HWND]
 callback=C.WINFUNCTYPE(W.BOOL,W.HWND,W.LPARAM);user.EnumWindows.argtypes=[callback,W.LPARAM]
 until=time.monotonic()+timeout
 while time.monotonic()<until:
  found=[]
  @callback
  def visit(hwnd,lparam):
   pid=W.DWORD();user.GetWindowThreadProcessId(hwnd,C.byref(pid));name=C.create_unicode_buffer(128);user.GetClassNameW(hwnd,name,128)
   if pid.value==process.pid and name.value=='VerySh.OpenGL3D.v1':found.append(hwnd)
   return True
  user.EnumWindows(visit,0)
  if found and user.IsWindowVisible(found[0]):return user,found[0]
  if process.poll() is not None:raise AssertionError(process.communicate())
  time.sleep(.04)
 raise AssertionError('Owned game window did not appear')
def parse_client(output):
 lines=output.decode('gbk').splitlines();connected=next(x for x in lines if x.startswith('CONNECTED '));line=next(x for x in lines if x.startswith('RECEIVED|'))
 parts=line.split('|');assert int(parts[1])>60,line;assert parts[2]=='state',line
 state=parts[2:];assert 0<=int(state[12])<=32 and len(state)==13+2*int(state[12]),state
 assert all(1<=int(state[i])<=3 for i in (5,10)),state
 return int(connected.split()[1]),state,int(parts[1])
def main():
 results=[];cache=ROOT/'.cache';cache.mkdir(exist_ok=True)
 # Compile from canonical Prefix / Compile True headers and resolve relative Imports.
 compiled=subprocess.run(['powershell','-NoProfile','-ExecutionPolicy','Bypass','-File',str(ROOT/'tools/build_tanks.ps1')],cwd=ROOT,capture_output=True,timeout=30)
 assert compiled.returncode==0,(compiled.stdout,compiled.stderr)
 with tempfile.TemporaryDirectory(prefix='tank-check-',dir=cache) as td:
  clean=Path(td)
  for name in ('server','client'):shutil.copy2(cache/'tanks-release'/(name+'.exe'),clean/(name+'.exe'))
  rules=clean/'rules_check.verysh'
  rules.write_text('Prefix\nDo Call Load ( & "io" )\nImport Rules & "'+str(ROOT/'samples/tanks/rules.verysh').replace('\\','/')+'"\n'+'''Do Call From Rules InitWorld ()
Assign From Rules P [ 0 , 0 ] 352
Assign From Rules P [ 0 , 1 ] 160
Assign From Rules P [ 0 , 6 ] 2
Do Call From Rules MoveTank ( 0 )
Do Call Require ( == From Rules P [ 0 , 0 ] 352 & "tank crossed central wall" )
Assign From Rules P [ 0 , 0 ] 100
Assign From Rules P [ 0 , 1 ] 300
Assign From Rules P [ 1 , 0 ] 134
Do Call From Rules MoveTank ( 0 )
Do Call Require ( == From Rules P [ 0 , 0 ] 100 & "tanks overlapped" )
Assign From Rules P [ 0 , 0 ] 340
Assign From Rules P [ 0 , 1 ] 160
Assign From Rules P [ 0 , 2 ] 1
Assign From Rules P [ 0 , 6 ] 0
Do Call From Rules Fire ( 0 )
Do Call From Rules StepWorld ()
Do Call From Rules StepWorld ()
Do Call Require ( == From Rules B [ 0 , 0 ] 0 & "bullet crossed wall" )
Do Call EchoLine ( & "rules-ok" )
''',encoding='gbk')
  checked=subprocess.run([str(HOST),str(rules)],cwd=ROOT,capture_output=True,timeout=10)
  assert checked.returncode==0 and checked.stdout.strip()==b'rules-ok',(checked.stdout,checked.stderr)
  for mode in ('script','standalone','graphical'):
   p=port();url=f'ws://127.0.0.1:{p}/tanks';image=cache/'tanks-verified.bmp'
   server_command=[HOST,ROOT/'samples/tanks/server.verysh'] if mode=='script' else [clean/'server.exe']
   client_command=[HOST,ROOT/'samples/tanks/client.verysh'] if mode=='script' else [clean/'client.exe']
   cwd=ROOT if mode=='script' else clean
   server=subprocess.Popen(list(map(str,server_command+[p,150])),cwd=cwd,stdout=subprocess.PIPE,stderr=subprocess.PIPE)
   players=[]
   try:
    time.sleep(.4);assert server.poll() is None,server.communicate()
    args=[url,'window' if mode=='graphical' else 'headless','110']
    if mode=='graphical':args.append(str(image))
    startup=None
    if mode=='graphical':
     startup=subprocess.STARTUPINFO();startup.dwFlags|=subprocess.STARTF_USESHOWWINDOW;startup.wShowWindow=subprocess.SW_HIDE
    players.append(subprocess.Popen(list(map(str,client_command+args)),cwd=cwd,stdout=subprocess.PIPE,stderr=subprocess.PIPE,startupinfo=startup))
    time.sleep(.15)
    players.append(subprocess.Popen(list(map(str,client_command+[url,'headless','110'])),cwd=cwd,stdout=subprocess.PIPE,stderr=subprocess.PIPE))
    if mode=='graphical':
     user,hwnd=own_window(players[0]);pid=W.DWORD();user.GetWindowThreadProcessId(hwnd,C.byref(pid));assert pid.value==players[0].pid
     # Messages target only the HWND whose PID and class have just been checked.
     assert user.PostMessageW(hwnd,0x100,87,0);assert user.PostMessageW(hwnd,0x100,68,0);assert user.PostMessageW(hwnd,0x100,32,0)
     time.sleep(.45)
     assert user.PostMessageW(hwnd,0x101,87,0);assert user.PostMessageW(hwnd,0x101,68,0);assert user.PostMessageW(hwnd,0x101,32,0)
    states=[]
    for player in players:
     out,err=player.communicate(timeout=18);assert player.returncode==0,(mode,player.returncode,out,err);states.append(parse_client(out))
    out,err=server.communicate(timeout=8);assert server.returncode==0,(mode,server.returncode,out,err)
    final=next(x for x in out.decode('gbk').splitlines() if x.startswith('FINAL|')).split('|');assert int(final[1])>60,final
    assert {s[0] for s in states}=={0,1}
    if mode!='graphical':assert all(int(s[1][6])>=1 and int(s[1][11])>=1 for s in states),states
    else:
     own=states[0];x=int(own[1][2 if own[0]==0 else 7]);assert x>(100 if own[0]==0 else 700),own
     pic=Image.open(image);assert pic.size==(960,720);colors=pic.convert('RGB').getcolors(960*720);assert colors and len(colors)>8,(len(colors or []),image)
     assert sum(n for n,c in colors if c[2]>c[0]*1.2 and c[2]>90)>100,'blue tank missing'
     assert sum(n for n,c in colors if c[0]>c[2]*1.4 and c[0]>100)>100,'orange tank missing'
     pic.save(cache/'tanks-verified.png')
    results.append({'mode':mode,'ticks':int(final[1]),'scores':list(map(int,final[2:4])),'snapshots':[s[2] for s in states]})
   finally:
    for process in players+[server]:
     if process.poll() is None:process.kill();process.wait()
 (cache/'tanks-check.json').write_text(json.dumps({'passed':len(results)+1,'rules':'collision and bullet walls passed','battles':results},indent=2))
 print('PASS rules and',len(results),'tank battles: scripts, standalone EXEs, graphical input/pixels')
if __name__=='__main__':main()
