"""仅验证上下文关键字修复、用户原始树解析程序及定位，不运行无关回归。"""
from pathlib import Path
import json,re,subprocess,sys,tempfile
ROOT=Path(__file__).resolve().parents[1]
exe=Path(sys.argv[1]).resolve() if len(sys.argv)>1 else ROOT/'.cache/linux-judge/bin/vwtcc'
records=[]
with tempfile.TemporaryDirectory(prefix='verysh-context-') as folder:
    path=Path(folder)/'main.verysh'
    def run(source,stdin='',check=False):
        path.write_text(source,encoding='utf8')
        return subprocess.run([str(exe),*(['--check'] if check else []),str(path)],input=stdin,capture_output=True,text=True,timeout=10,cwd=exe.parent)
    header='Prefix\nDo Call Load ( & "io" )\n'
    for name in ['Target','Output','Entry','Capture','Pair']:
        result=run(header+f'Var Int {name} 3\nIf == 3 {name} ( Do Call EchoLine ( & "ok" ) ) ()\n')
        assert result.returncode==0 and result.stdout=='ok\n',(name,result)
        records.append(name)
    tree=(ROOT/'tests/cases/tree_sum_target.verysh').read_text()
    stdin='22 (5(4(11(7()())(2()()))())(8(13()())(4()(1()()))))\n26 (5(4(11(7()())(2()()))())(8(13()())(4()(1()()))))\n18 (5(4(11(7()())(2()()))())(8(13()())(4()(1()()))))\n-3(-3()())\n0()\n-6(-2(-4()())())\n3(1(2()())())\n4(1(2()())())'
    result=run(tree,stdin)
    assert result.returncode==0 and result.stdout=='yes\nyes\nyes\nyes\nno\nyes\nyes\nno\n',result
    records.append('original-tree-8-inputs')
    result=run(header+'Var String Target & "key"\nVar Int Entry 4\nVar Map Data Map ( Pair Target Entry )\nDo Call EchoLine ( $ MapGet Data Target )')
    assert result.returncode==0 and result.stdout=='4\n',result
    records.append('map-context')
    result=run('Prefix\nVar Int Target 2\nDo Compile DLL Code ( Def Int Main () ( Return Target ) Export ( Main ) ) ( Output & "calc.dll" Target X64 Entry Main Capture ( Pair Target Target ) )',check=True)
    assert result.returncode==0,result
    records.append('compile-options-check')
    for label,source,position in [
        ('missing-operand','Prefix\nDo + 1',':2:4:'),
        ('missing-option-value','Prefix\nDo Compile DLL Code () (\n  Output\n)',':3:3:'),
        ('invalid-target','Prefix\nDo Compile DLL Code () ( Target ARM )',':2:'),
        ('unclosed-list','Prefix\nDo List (\n 1\n',':2:9:'),
        ('bad-declaration','Prefix\nVar Unknown X 1',':2:'),
    ]:
        result=run(source,check=True)
        assert result.returncode!=0 and position in result.stderr and '[node 'in result.stderr,(label,result)
        records.append(label)
print(json.dumps({'passed':records,'runtime':str(exe)},ensure_ascii=False))
