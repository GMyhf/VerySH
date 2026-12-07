"""Targeted io runtime contract, error catching, docs and exported EXE checks."""
import json,subprocess,sys,tempfile
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
exe=Path(sys.argv[1]).resolve() if len(sys.argv)>1 else ROOT/'.cache/cmake-x64/bin/vwtcc.exe'
temporary=tempfile.TemporaryDirectory(prefix='io-format-',dir=ROOT/'.cache')
work=Path(temporary.name)
assert work.resolve().is_relative_to((ROOT/'.cache').resolve())
def run(source,name='case',options=()):
 p=work/(name+'.verysh');p.write_text(source,encoding='utf8')
 result=subprocess.run([str(exe),*options,str(p)],cwd=work,capture_output=True,encoding='utf8',timeout=30)
 assert result.returncode==0,(name,result.stdout,result.stderr)
 return result.stdout.replace('\r\n','\n')
header='Prefix\nDo Call Load ( & "io" )\n'
cases=json.loads((ROOT/'tests/io_format_cases.json').read_text(encoding='utf8'))
for i,case in enumerate(cases):
 expression=case['expression']
 if 'error' in case:
  source=header+'Try ( Do Call EchoLine ( '+expression+' ) ) Catch Error E ( Do Call EchoLine ( Member Message E ) )\n'
  output=run(source)
  assert 'Format' in output and case['error'] in output,(i,output)
 else:assert run(header+'Do Call EchoLine ( '+expression+' )\n')==case['expected']+'\n',i
extra=header+'''Var List Ring List ()
Do ListPush Ring Ring
Do Call EchoLine ( Call Format ( & "{}" List ( Ring ) ) )
Var Long Big + * Long 2147483647 Long 4294967296 Long 4294967295
Do Call EchoLine ( Call Format ( & "{:d}/{:X}/{:.2f}" List ( Big Big Big ) ) )
'''
out=run(extra)
assert '<cycle>' in out and '9223372036854775807/7FFFFFFFFFFFFFFF/9223372036854775807.00' in out,out
example=(ROOT/'samples/io_format.verysh').read_text(encoding='utf8')
expected=run(example,'example')
run(example.replace('Prefix\n','Prefix\nCompile True\n',1),'example',('--compile-only',))
artifact=work/'example.exe';assert artifact.exists()
actual=subprocess.run([str(artifact)],cwd=work,capture_output=True,encoding='utf8',timeout=30)
assert actual.returncode==0 and actual.stdout.replace('\r\n','\n')==expected,(actual.stdout,actual.stderr)
print(f'{len(cases)} format cases, catchable errors, cyclic graph, exact Long, complete example and exported EXE passed.')
