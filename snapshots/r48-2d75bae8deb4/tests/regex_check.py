"""Bundled PCRE2 API: UTF-8, empty matches, replacement and catchable errors."""
import os,subprocess,tempfile,argparse
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
SOURCE='''Prefix
Do Call Load ( & "io" )
Do Call Require ( == Call RegexCount ( & "[0-9]+" & "a12b34" ) 2 & "nonoverlapping" )
Do Call Require ( == Call RegexCount ( & "" & "你好" ) 3 & "UTF8 empty matches" )
Do Call Require ( == Call RegexCount ( & "(?:|a)" & "a" ) 3 & "empty then nonempty" )
Do Call Require ( Call TextEqual ( Call RegexReplace ( & "([0-9]+)" & "<$$1>" & "a12b34" ) & "a<12>b<34>" ) & "capture replacement" )
Do Call Require ( Call TextEqual ( Call RegexReplace ( & "[0-9]+" & "#" & "a12b34" ) & "a#b#" ) & "global replace" )
Var Int Caught 0
Try ( Do Call RegexCount ( & "[" & "x" ) ) Catch Error E ( Assign Caught + Caught 1 )
Try ( Do Call RegexReplace ( & "x" & "$$3" & "x" ) ) Catch Error E ( Assign Caught + Caught 1 )
Do Call Require ( == Caught 2 & "catchable errors" )
Do Call Require ( > Call TextLength ( Call Doc ( & "RegexReplace" ) ) 100 & "complete docs" )
Do Call EchoLine ( & "regex passed" )
'''
def main():
 ap=argparse.ArgumentParser();ap.add_argument('--host',type=Path,default=ROOT/'.cache/cmake-x64/bin/vwtcc.exe');args=ap.parse_args();host=args.host.resolve()
 with tempfile.TemporaryDirectory(dir=ROOT/'.cache',prefix='regex-check-')as folder:
  work=Path(folder);file=work/'main.verysh';file.write_text(SOURCE,encoding='utf8')
  env=dict(os.environ,VERYSH_LIBRARY_DIR=str(host.parent/'lib'))
  r=subprocess.run([host,file],env=env,capture_output=True,encoding='utf8',timeout=20);assert r.returncode==0 and r.stdout=='regex passed\n'and not r.stderr,(r.returncode,r.stdout,r.stderr)
 print('PCRE2 UTF-8, empty matches, replacements, errors and documentation passed')
if __name__=='__main__':main()
