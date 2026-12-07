"""Targeted IDE backend lifecycle check; expects our local test service."""
import json,time,urllib.request,sys
from pathlib import Path
root=Path(__file__).resolve().parents[1];base=sys.argv[1] if len(sys.argv)>1 else 'http://127.0.0.1:32138'
project=root/'.cache/debugger-ui/project';source=project/'input.verysh';source.write_text('Prefix\nDo Call Load ( & "io" )\nDo Call ReadLine ()\n',encoding='utf8')
def call(action,**args):
 request=urllib.request.Request(base+'/api',json.dumps({'action':action,**args}).encode(),headers={'Content-Type':'application/json','Origin':base,'X-VerySh-Request':'studio'})
 reply=json.load(urllib.request.urlopen(request,timeout=8));assert reply['ok'],reply;return reply['value']
assert call('ready')['version']=='0.7.14'
call('project',path=str(project));job=call('run',path='input.verysh',debug=True,breakpoints=[])['id']
deadline=time.monotonic()+10
while True:
 result=call('poll',id=job)
 if any(e['event']=='paused' for e in result['debug']):break
 assert time.monotonic()<deadline and not result['done'],result
 time.sleep(.03)
call('debugCommand',id=job,command={'op':'continue'});time.sleep(.08)
call('stop',id=job)
assert call('poll',id=job)['done']
# Verify a fresh session works after stopping a program blocked in input.
job=call('run',path='input.verysh',debug=True,breakpoints=[])['id'];deadline=time.monotonic()+10
while True:
 result=call('poll',id=job)
 if any(e['event']=='paused' for e in result['debug']):break
 assert time.monotonic()<deadline and not result['done'],result
 time.sleep(.03)
call('stop',id=job);assert call('poll',id=job)['done']
print('IDE backend: debug events, continue, stop during blocking stdin, completion and fresh-session restart passed.')
