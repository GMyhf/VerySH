"""Embed each native library's Document declarations into its DLL at build time."""
import argparse,json,re
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
LINE=re.compile(r'^Document\s+(\S+)\s+&\s+"(.*)"\s*$')
def decode(text):
    out=[];i=0
    while i<len(text):
        c=text[i];i+=1
        if c=='$':
            if i==len(text):raise ValueError('Unfinished document escape')
            c=text[i];i+=1;c={'n':'\n','t':'\t','a':'\a','b':'\b'}.get(c,c)
        out.append(c)
    return ''.join(out)
def main():
    parser=argparse.ArgumentParser();parser.add_argument('--check',action='store_true');args=parser.parse_args();count=0
    destination=ROOT/'.cache/library-docs';destination.mkdir(parents=True,exist_ok=True)
    sources=[*sorted((ROOT/'lib').glob('*/documentation.verysh')),ROOT/'syntax/documentation.verysh',ROOT/'syntax/runtime.documentation.verysh']
    syntax=[]
    for source in sources:
        module='runtime' if source.name=='runtime.documentation.verysh' else 'syntax' if source.parent.name=='syntax' else source.parent.name;entries=[];seen=set()
        for line in source.read_text(encoding='utf8').splitlines():
            line=line.strip()
            if not line or line.startswith('#') or line=='Prefix':continue
            match=LINE.fullmatch(line)
            if not match:raise ValueError(f'{source}: expected Document topic & "text"')
            topic,text=match.groups();topic=module if topic=='Library' else topic
            if module=='syntax':syntax.append((topic,decode(text)))
            if topic in seen:raise ValueError(f'{source}: duplicate topic {topic}')
            seen.add(topic);entries.append('set('+json.dumps(topic)+','+json.dumps(decode(text),ensure_ascii=True)+');')
        if module not in ('syntax','runtime') and module not in seen:raise ValueError(f'{source}: missing Document Library')
        target=destination/(module+'.inc');content='// Generated from '+source.relative_to(ROOT).as_posix()+'\n'+'\n'.join(entries)+'\n'
        if args.check:
            if not target.exists() or target.read_text()!=content:raise ValueError('Stale documentation: '+str(target))
        elif not target.exists() or target.read_text()!=content:target.write_text(content,encoding='ascii')
        count+=len(entries)
    content='#ifndef VERYSH_LANGUAGE_DOCS_H\n#define VERYSH_LANGUAGE_DOCS_H\n#include <string>\n// Generated from syntax/documentation.verysh by tools/library_docs.py.\nstatic const std::string LanguageSyntaxDocumentation=std::string("VerySh 基础语法：前缀表达式与括号列表\\n\\n")\n'+''.join('+ R"VERYSH('+name+'\n'+body+'\n\n)VERYSH"\n' for name,body in syntax)+';\n#endif\n'
    header=destination/'language_docs.h'
    if args.check:
        if not header.exists() or header.read_text(encoding='utf8')!=content:raise ValueError('Stale language_docs.h')
    elif not header.exists() or header.read_text(encoding='utf8')!=content:header.write_text(content,encoding='utf8')
    print(f'{count} library-local Document declarations '+('verified' if args.check else 'embedded'))
if __name__=='__main__':main()
