"""Extract one archived source snapshot to a new directory without checking out a branch."""
from pathlib import Path,PurePosixPath
import argparse,hashlib,json,os,subprocess,sys
def git(repo,*args,data=None):
    p=subprocess.run(['git','-C',str(repo),*args],input=data,stdout=subprocess.PIPE,stderr=subprocess.PIPE)
    if p.returncode:raise RuntimeError(p.stderr.decode('utf8','replace').strip())
    return p.stdout
def read_blobs(repo,oids):
    ids=list(dict.fromkeys(oids));raw=git(repo,'cat-file','--batch',data=('\n'.join(ids)+'\n').encode());pos=0;result={}
    for oid in ids:
        end=raw.index(b'\n',pos);header=raw[pos:end].split();size=int(header[2]);data=raw[end+1:end+1+size];pos=end+size+2
        if header[:2]!=[oid.encode(),b'blob']:raise RuntimeError('Unexpected object type: '+oid)
        if hashlib.sha1(b'blob '+str(size).encode()+b'\0'+data).hexdigest()!=oid:raise RuntimeError('Blob hash mismatch: '+oid)
        result[oid]=data
    return result
def prepare(args):
    repo=Path(args.repo).resolve();ref=args.ref
    entries=json.loads(git(repo,'show',ref+':recovery/snapshots.json'))['snapshots']
    return repo,ref,entries
def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--repo',default='.');p.add_argument('--ref',default='origin/archive/recovered-history')
    group=p.add_mutually_exclusive_group(required=True);group.add_argument('--list',action='store_true');group.add_argument('--snapshot');group.add_argument('--loose',help='Original SHA of an unmapped blob')
    p.add_argument('--output');a=p.parse_args();repo,ref,entries=prepare(a)
    if a.list:
        for s in entries:print(s['id'],s['declared_studio_version']or'unknown-version',s['observed_object_mtime']or'unknown-time',s['root_tree'],s['file_count'])
        return
    if not a.output:raise ValueError('--output is required')
    output=Path(a.output).resolve()
    if output.exists():raise ValueError('Output must not already exist: '+str(output))
    if a.loose:
        loose=json.loads(git(repo,'show',ref+':recovery/loose-files.json'))
        candidates=[s for s in loose if s['oid'].startswith(a.loose)]
        if len(candidates)!=1:raise ValueError('Loose SHA is missing or ambiguous')
        oid=candidates[0]['oid'];data=read_blobs(repo,[oid])[oid];output.parent.mkdir(parents=True,exist_ok=True)
        with output.open('xb')as f:f.write(data)
        print(json.dumps({'blob':oid,'output':str(output),'bytes':len(data),'verified':True}));return
    candidates=[s for s in entries if a.snapshot.upper()==s['id']or s['root_tree'].startswith(a.snapshot)or s['directory']==a.snapshot]
    if len(candidates)!=1:raise ValueError('Snapshot is missing or ambiguous; use --list and select Rxx')
    s=candidates[0];tree=git(repo,'rev-parse',ref+':snapshots/'+s['directory']).decode().strip()
    if tree!=s['root_tree']:raise RuntimeError('Original tree identity mismatch')
    files=[]
    for line in git(repo,'ls-tree','-rz','--full-tree',tree).split(b'\0'):
        if not line:continue
        meta,name=line.split(b'\t',1);mode,kind,oid=meta.split();name=name.decode('utf8')
        path=PurePosixPath(name)
        if path.is_absolute()or any(part in ('..','.')or'\\'in part or':'in part for part in path.parts):raise ValueError('Unsafe archived path: '+name)
        if kind!=b'blob'or mode not in (b'100644',b'100755'):raise ValueError('Unsupported entry: '+name)
        files.append((name,oid.decode(),mode))
    if len(files)!=s['file_count']:raise RuntimeError('File count mismatch')
    blobs=read_blobs(repo,[oid for _,oid,_ in files]);output.mkdir(parents=True,exist_ok=False)
    for name,oid,mode in files:
        target=output.joinpath(*PurePosixPath(name).parts)
        if not target.resolve().is_relative_to(output):raise ValueError('Escaping output path: '+name)
        target.parent.mkdir(parents=True,exist_ok=True)
        with target.open('xb')as f:f.write(blobs[oid])
        if mode==b'100755':target.chmod(0o755)
    print(json.dumps({'snapshot':s['id'],'original_tree':tree,'files':len(files),'output':str(output),'verified':True}))
if __name__=='__main__':
    try:main()
    except Exception as error:print(str(error),file=sys.stderr);sys.exit(1)
