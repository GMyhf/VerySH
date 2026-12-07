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
    for source in sorted((ROOT/'lib').glob('*/documentation.verysh')):
        module=source.parent.name;entries=[];seen=set()
        for line in source.read_text(encoding='utf8').splitlines():
            line=line.strip()
            if not line or line.startswith('#') or line=='Prefix':continue
            match=LINE.fullmatch(line)
            if not match:raise ValueError(f'{source}: expected Document topic & "text"')
            topic,text=match.groups();topic=module if topic=='Library' else topic
            if topic in seen:raise ValueError(f'{source}: duplicate topic {topic}')
            seen.add(topic);entries.append('set('+json.dumps(topic)+','+json.dumps(decode(text),ensure_ascii=True)+');')
        if module not in seen:raise ValueError(f'{source}: missing Document Library')
        target=destination/(module+'.inc');content='// Generated from '+source.relative_to(ROOT).as_posix()+'\n'+'\n'.join(entries)+'\n'
        if args.check:
            if not target.exists() or target.read_text()!=content:raise ValueError('Stale documentation: '+str(target))
        elif not target.exists() or target.read_text()!=content:target.write_text(content,encoding='ascii')
        count+=len(entries)
    print(f'{count} library-local Document declarations '+('verified' if args.check else 'embedded'))
if __name__=='__main__':main()
