"""Export readable Markdown from the library-local VerySh Document sources."""
from pathlib import Path
from library_docs import LINE,decode
ROOT=Path(__file__).resolve().parents[1]
def main():
 destination=ROOT/'docs/reference';destination.mkdir(parents=True,exist_ok=True);index=['# VerySh 完整用法参考','','每个条目的参数、必填项、默认值、返回值和完整示例来自对应源码中的 Document；本目录由 tools/export_docs.py 导出。','','示例运行条件写在条目内；输入示例需要交互，图形示例需要桌面图形环境，OpenAI 需要本地密钥及模型，教学网操作需要先登录。','']
 sources=[('基础语法','core.md',ROOT/'syntax/documentation.verysh'),('运行时函数','runtime.md',ROOT/'syntax/runtime.documentation.verysh')]
 sources += [(p.parent.name,'native/'+p.parent.name+'.md',p) for p in sorted((ROOT/'lib').glob('*/documentation.verysh'))]
 sources += [(p.relative_to(ROOT/'modules').as_posix(),'modules/'+p.relative_to(ROOT/'modules').with_suffix('.md').as_posix(),p) for p in sorted((ROOT/'modules').rglob('*.verysh'))]
 sources += [(p.relative_to(ROOT).as_posix(),'generated/'+p.parent.name+'-'+p.stem+'.md',p) for p in [ROOT/'generated/sample_cpp/module.verysh',ROOT/'generated/python_math.verysh']]
 count=0
 for title,target,source in sources:
  sections=[]
  for line in source.read_text(encoding='utf-8').splitlines():
   match=LINE.fullmatch(line.strip())
   if match:
    topic,body=match.groups();sections.append('## '+topic+'\n\n'+decode(body));count+=1
  if not sections:continue
  path=destination/target;path.parent.mkdir(parents=True,exist_ok=True);path.write_text('# '+title+'\n\n来源：`'+source.relative_to(ROOT).as_posix()+'`。\n\n'+'\n\n'.join(sections)+'\n',encoding='utf-8');index.append('- ['+title+']('+target+')')
 (destination/'README.md').write_text('\n'.join(index)+'\n',encoding='utf-8');print('Exported',count,'document topics.')
if __name__=='__main__':main()
