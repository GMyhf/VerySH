"""Focused debugger protocol check against the real shared Windows runtime."""
import json,os,subprocess,time,tempfile
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
EXE=ROOT/'.cache/cmake-x64/bin/vwtcc.exe'
SOURCE='''Prefix
Do Call Load ( & "io" )
Var List Items List ( 1 2 )
Struct Point ( Field Int X Field Int Y )
Var Point Position New Point ( 3 4 )
Def Int Work ( Int Value ) (
    Var Int Local + Value 1
    Do ListPush Items Local
    Return Local
)
Var Int Result Call Work ( 4 )
Do Call EchoLine ( $ Result )
Do / 1 0
'''
class Session:
 def __init__(self,source,extras=None):
  self.temp=tempfile.TemporaryDirectory(prefix='verysh-debug-test-');self.root=Path(self.temp.name);self.path=self.root/'main.verysh';self.path.write_text(source,encoding='utf8');self.command=0;self.offset=0;self.queue=[]
  for name,content in (extras or {}).items():(self.root/name).write_text(content,encoding='utf8')
  self.child=subprocess.Popen([str(EXE),str(self.path)],env={**os.environ,'VERYSH_DEBUG_DIR':str(self.root)},stdin=subprocess.PIPE,stdout=subprocess.PIPE,stderr=subprocess.PIPE)
 def send(self,op,**args):
  self.command+=1;temporary=self.root/'pending';temporary.write_text(json.dumps({'op':op,**args}),encoding='utf8');temporary.replace(self.root/f'{self.command}.json')
 def event(self,kind='paused'):
  deadline=time.monotonic()+12
  while time.monotonic()<deadline:
   while self.queue:
    event=self.queue.pop(0)
    if event['event']==kind:return event
   path=self.root/'events.jsonl'
   if path.exists():
    with path.open('rb') as f:f.seek(self.offset);content=f.read()
    if b'\n' in content:
     complete=content[:content.rfind(b'\n')+1];self.offset+=len(complete);self.queue.extend(json.loads(line) for line in complete.splitlines())
   if self.child.poll() is not None:raise AssertionError(self.child.communicate())
   time.sleep(.015)
  raise AssertionError('debug timeout')
 def close(self):
  if self.child.poll() is None:self.child.kill()
  self.child.communicate(timeout=5);self.temp.cleanup()
def variables(event):return {row['name']:row['value'] for row in event['frames'][0]['variables']}
s=Session(SOURCE)
try:
 first=s.event();assert first['reason']=='entry' and first['location']['line']==2,first
 s.send('breakpoints',points=[{'file':str(s.path),'line':7}]);s.send('continue');paused=s.event()
 assert paused['reason']=='breakpoint' and paused['frames'][0]['name']=='Work' and len(paused['frames'])==2,paused
 assert variables(paused)['Value']['preview']=='4'
 globals={v['name']:v['value'] for v in paused['globals']};s.send('inspect',epoch=paused['epoch'],handle=globals['Position']['handle'],request=1)
 fields=s.event('inspect');assert [(v['name'],v['value']['preview']) for v in fields['items']]==[('X','3'),('Y','4')],fields
 s.send('step');paused=s.event();assert paused['location']['line']==8 and variables(paused)['Local']['preview']=='5',paused
 s.send('step');paused=s.event();assert paused['location']['line']==9
 values={v['name']:v['value'] for v in paused['globals']};s.send('inspect',epoch=paused['epoch'],handle=values['Items']['handle'],request=2)
 assert [v['value']['preview'] for v in s.event('inspect')['items']]==['1','2','5']
 s.send('continue');error=s.event();assert error['reason']=='error',error
 location=error['location'];assert location['source'].encode()[location['start']:location['end']].decode()=='/ 1 0',location
 s.send('continue');out,err=s.child.communicate(timeout=5);assert s.child.returncode==1 and out.strip()==b'5',(out,err)
finally:s.close()
# Independent program stdin stays usable while debug control uses its own channel.
s=Session('Prefix\nDo Call Load ( & "io" )\nVar String Input Call ReadLine ()\nDo Call EchoLine ( @ Input )\n')
try:
 s.event();s.send('continue');s.child.stdin.write('输入😀\n'.encode());s.child.stdin.flush();out,err=s.child.communicate(timeout=5);assert out.decode().strip()=='输入😀',(out,err)
finally:s.close()
s=Session('Prefix\nWhile True ( Nop )\n')
try:
 s.event();s.send('continue');time.sleep(.06);s.send('pause');assert s.event()['reason']=='step';s.send('stop');s.child.wait(timeout=5);assert s.child.returncode==130
finally:s.close()
s=Session('Prefix\nImport Math & "math.verysh"\nVar Int Result Call From Math Increment ( 9 )\n',{'math.verysh':'Prefix\nDef Int Increment ( Int Value ) (\n Return + Value 1\n)\nExport ( Increment )\n'})
try:
 s.event();s.send('breakpoints',points=[{'file':str(s.root/'math.verysh'),'line':3}]);s.send('continue');paused=s.event()
 assert paused['location']['file'].endswith('math.verysh') and len(paused['frames'])==2,paused
 assert variables(paused)['Value']['preview']=='9';s.send('continue');s.child.communicate(timeout=5);assert s.child.returncode==0
finally:s.close()
s=Session('Prefix\nCompile True\nVar Int Value 1\n')
try:
 paused=s.event();assert variables(paused)['Compile']['preview']=='True';s.send('stop');s.child.wait(timeout=5)
finally:s.close()
print('Entry/breakpoint/step/continue/stop, function and cross-file frames, List/struct inspection, exact error node, independent stdin, pause and Compile True source debugging passed.')
