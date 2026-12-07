"""Run the rebuilt interpreter against recorded original outputs (no old EXE needed)."""
from pathlib import Path
import subprocess
import json
root=Path(__file__).resolve().parents[1]
cases=json.loads((Path(__file__).parent/'expected.json').read_text(encoding='utf8'))
failed=[]
for case in cases:
    result=subprocess.run([str(root/'dist/runtime/vwtcc.exe'),str(Path(__file__).parent/'cases'/(case['case']+'.verysh'))],cwd=root,capture_output=True,timeout=10)
    expected=case['original']['out'].encode('gbk')
    ok=result.returncode==0 and result.stdout==expected
    print(case['case'], 'PASS' if ok else 'FAIL')
    if not ok:failed.append({'case':case['case'],'code':result.returncode,'stdout':result.stdout.decode('gbk',errors='replace'),'stderr':result.stderr.decode('gbk',errors='replace')})
if failed:raise SystemExit(json.dumps(failed,ensure_ascii=False,indent=2))
print('All',len(cases),'recorded-output tests passed.')
