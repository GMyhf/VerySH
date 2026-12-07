"""Build a separate, byte-preserving Git archive from the saved object inventory."""
from pathlib import Path
from datetime import datetime,timezone,timedelta
import subprocess,json,hashlib,collections,re,difflib

ROOT=Path.cwd();OUT=ROOT/'.cache/history-recovery';REPORTS=OUT/'reports';REPORTS.mkdir(exist_ok=True)
BRANCH='archive/recovered-history';TZ=timezone(timedelta(hours=8))
def git(*args,data=None):
    p=subprocess.run(['git',*args],input=data,stdout=subprocess.PIPE,stderr=subprocess.PIPE)
    if p.returncode:raise RuntimeError('git '+args[0]+': '+p.stderr.decode('utf8','replace'))
    return p.stdout
def batch(ids):
    ids=list(dict.fromkeys(ids));raw=git('cat-file','--batch',data=('\n'.join(ids)+'\n').encode());p=0;result={}
    for oid in ids:
        end=raw.index(b'\n',p);header=raw[p:end].split();size=int(header[2]);body=raw[end+1:end+1+size];p=end+size+2
        assert header[0].decode()==oid
        assert hashlib.sha1(header[1]+b' '+str(size).encode()+b'\0'+body).hexdigest()==oid
        result[oid]=body
    return result
def decode(data):
    try:return data.decode('utf8'),'UTF-8'
    except UnicodeDecodeError:
        if b'\0'not in data:
            try:return data.decode('gb18030'),'GB18030-compatible (inferred)'
            except UnicodeDecodeError:pass
        return data.decode('utf8','replace'),'binary or unknown encoding'
def json_bytes(data):return (json.dumps(data,ensure_ascii=False,indent=2)+'\n').encode('utf8')
def flatten_tree(oid):
    result={}
    for line in git('ls-tree','-rz','--full-tree',oid).split(b'\0'):
        if line:
            meta,name=line.split(b'\t',1);mode,kind,child=meta.split()
            assert kind==b'blob'
            result[name.decode('utf8','surrogateescape')]=child.decode()
    return result
inventory=json.loads((OUT/'original-inventory.json').read_text())
base=inventory['baseline_commit'];assert git('rev-parse','HEAD').decode().strip()==base
assert not git('status','--porcelain')
flat=json.loads((OUT/'flat-snapshots.json').read_text());tree_index=json.loads((OUT/'tree-index.json').read_text())
current=flatten_tree(base)
original={x['oid']:x for x in inventory['objects']}
blob_ids={x['oid']for x in inventory['objects']if x['type']=='blob'}
all_ids=blob_ids|{oid for f in flat.values()for oid in f.values()}|set(current.values())
blobs=batch(sorted(all_ids));tree_bodies=batch(sorted(tree_index['trees']))
for x in inventory['objects']:
    p=ROOT/'.git/objects'/x['oid'][:2]/x['oid'][2:]
    x['local_loose_object_mtime']=datetime.fromtimestamp(p.stat().st_mtime,TZ).isoformat()if p.exists()else None
inventory.update(recovered_at=datetime.now(TZ).isoformat(),mtime_caveat='Local object-file mtime is observed filesystem metadata, not an original commit date; copying, unpacking or migration can change it.',original_commit_objects_found=0)
path_by_oid=collections.defaultdict(set)
for files in list(flat.values())+[current]:
    for path,oid in files.items():path_by_oid[oid].add(path)
def versions(files):
    result={}
    for path in ['editor/package.json','editor/src-tauri/tauri.conf.json','syntax/Cargo.toml']:
        if path not in files:continue
        text,_=decode(blobs[files[path]])
        if path.endswith('.json'):
            try:result[path]=json.loads(text).get('version')
            except ValueError:pass
        else:
            match=re.search(r'^version\s*=\s*"([^"]+)"',text,re.M)
            if match:result[path]=match[1]
    return result
def delta(old,new):
    added=sorted(set(new)-set(old));removed=sorted(set(old)-set(new));modified=sorted(p for p in set(old)&set(new)if old[p]!=new[p])
    copies=[]
    for a in added:
        for r in removed:
            if new[a]==old[r]:copies.append({'from':r,'to':a,'blob':new[a]})
    return {'added':added,'removed':removed,'modified':modified,'same_blob_at_new_path':copies,'counts':{'added':len(added),'removed':len(removed),'modified':len(modified),'identical':sum(old[p]==new[p]for p in set(old)&set(new))}}
ordered=sorted(flat,key=lambda oid:(original[oid]['local_loose_object_mtime']or'9999',oid))
snapshots=[]
for i,oid in enumerate(ordered,1):
    files=flat[oid];v=versions(files);ver=v.get('editor/package.json')
    source_root='src/'if any(p.startswith('src/')for p in files)else'flat C++ sources'
    readme=decode(blobs[files['README.md']])[0]if'README.md'in files else''
    title=next((l for l in readme.splitlines()if l.startswith('# ')),'')
    snaps={'id':f'R{i:02d}','directory':f'r{i:02d}-{oid[:12]}','root_tree':oid,'observed_object_mtime':original[oid]['local_loose_object_mtime'],'declared_studio_version':ver,'declared_versions':v,'file_count':len(files),'referenced_blob_bytes':sum(len(blobs[x])for x in files.values()),'source_layout':source_root,'readme_title':title,'readme_encoding':decode(blobs[files['README.md']])[1]if'README.md'in files else None,'current_comparison':delta(current,files)['counts']}
    snaps['changes_from_previous_display_entry']=delta(flat[ordered[i-2]],files)if i>1 else None
    snapshots.append(snaps)

mapped={oid for f in flat.values()for oid in f.values()}
orphans=sorted(blob_ids-mapped)
candidate_lines={oid:set(decode(data)[0].splitlines()[:180])for oid,data in blobs.items()if oid in path_by_oid and b'\0'not in data[:4000]}
loose=[]
for oid in orphans:
    data=blobs[oid];text,encoding=decode(data);details={'oid':oid,'bytes':len(data),'local_object_mtime':original[oid]['local_loose_object_mtime'],'encoding':encoding,'original_paths_known':False}
    try:
        j=json.loads(text);details['format']='JSON'
        if isinstance(j,dict):
            details['top_level_keys']=list(j)[:12]
            if'version'in j:details['declared_version']=j['version']
            if 'lockfileVersion'in j:details['suggested_path']='editor/package-lock.json';details['path_evidence']='npm lockfile schema; inferred path'
            elif'productName'in j and'bundle'in j:details['suggested_path']='editor/src-tauri/tauri.conf.json';details['path_evidence']='Tauri configuration schema; inferred path'
            elif'devDependencies'in j and'scripts'in j:details['suggested_path']='editor/package.json';details['path_evidence']='Node frontend package schema; inferred path'
    except ValueError:pass
    if'suggested_path'not in details:
        lines=set(text.splitlines()[:180]);scores=[]
        for other,other_lines in candidate_lines.items():
            if not other_lines or not lines:continue
            ratio=min(len(data),len(blobs[other]))/max(1,max(len(data),len(blobs[other])))
            if ratio<.2:continue
            score=len(lines&other_lines)/max(1,len(lines|other_lines))
            if score>=.18:scores.append((score,other))
        if scores:
            score,other=max(scores);details['similarity_candidates']=sorted(path_by_oid[other]);details['line_set_similarity']=round(score,4)
            details['path_evidence']='Content similarity only; not proof of original path'
    details['first_nonempty_line']=next((line for line in text.splitlines()if line.strip()),'')[:160]
    loose.append(details)
pattern=re.compile(rb'sk-(?:proj-)?[A-Za-z0-9_-]{24,}|gh[pousr]_[A-Za-z0-9]{24,}|-----BEGIN (?:RSA |EC |OPENSSH )?PRIVATE KEY-----')
assert not any(pattern.search(blobs[oid])for oid in blob_ids),'Potential credential material requires separate review'

# Store the original source trees directly. Git deduplicates identical objects.
def tree(items):
    lines=[]
    for name,kind,oid,mode in items:
        assert '/'not in name and'\0'not in name
        lines.append(mode.encode()+b' '+kind.encode()+b' '+oid.encode()+b'\t'+name.encode('utf8')+b'\0')
    return git('mktree','-z',data=b''.join(lines)).decode().strip()
def blob(data):return git('hash-object','-w','--stdin',data=data).decode().strip()

file_history=collections.defaultdict(lambda:collections.defaultdict(list))
for snap in snapshots:
    for path,oid in flat[snap['root_tree']].items():file_history[path][oid].append(snap['id'])
file_history={path:[{'blob':oid,'snapshots':ids,'bytes':len(blobs[oid])}for oid,ids in variants.items()]for path,variants in sorted(file_history.items())}
report={'baseline_commit':base,'recovered_at':inventory['recovered_at'],'snapshot_count':len(snapshots),'original_unreachable_trees':len(tree_bodies),'original_unreachable_blobs':len(blob_ids),'mapped_original_blobs':len(blob_ids&mapped),'unmapped_original_blobs':len(orphans),'observed_object_mtime_range':[min(s['observed_object_mtime']for s in snapshots if s['observed_object_mtime']),max(s['observed_object_mtime']for s in snapshots if s['observed_object_mtime'])],'snapshot_object_mtimes_unavailable':sum(s['observed_object_mtime']is None for s in snapshots),'unique_declared_studio_versions':sorted({s['declared_studio_version']for s in snapshots if s['declared_studio_version']},key=lambda v:tuple(map(int,v.split('.')))),'partial_version_only_in_unmapped_blobs':sorted({x['declared_version']for x in loose if x.get('declared_version')and x['declared_version']not in {s['declared_studio_version']for s in snapshots}}),'original_commit_history':'No original commit objects; no original authors, dates, messages or parent links recovered. Snapshot ordering uses observed local object mtimes only.','validation_scope':'Hash and graph integrity; no historical version was rebuilt or executed.'}

docs={}
docs['recovery/inventory.json']=json_bytes(inventory)
docs['recovery/snapshots.json']=json_bytes({'ordering':'local loose-object mtime; display order only, not commit ancestry','snapshots':snapshots})
docs['recovery/file-history.json']=json_bytes(file_history)
docs['recovery/loose-files.json']=json_bytes(loose)
docs['recovery/summary.json']=json_bytes(report)
for s in snapshots:
    if s['changes_from_previous_display_entry']:
        docs['recovery/changes/'+s['id']+'.json']=json_bytes({'snapshot':s['id'],'comparison':'previous display entry, not a proven parent',**s['changes_from_previous_display_entry']})
rows=['# 恢复出的迭代线索','','以下时间是原 Git 松散对象文件的本地修改时间（北京时间），不是提交时间。复制、迁移和解包可能改变它。R01–R49 是展示编号，不是原提交编号，前后条目不构成已证实的父子关系。','','| 编号 | 对象文件时间（观测） | Studio 声明版本 | 文件数 | 源码布局 | 与上一展示条目的差异 |','| --- | --- | --- | ---: | --- | --- |']
for s in snapshots:
    c=s['changes_from_previous_display_entry'];counts=c['counts']if c else None
    diff=('-'if counts is None else f"+{counts['added']} / -{counts['removed']} / 修改 {counts['modified']}")
    rows.append(f"| [{s['id']}](../snapshots/{s['directory']}) | {s['observed_object_mtime']or'未知'} | {s['declared_studio_version']or'未发现版本声明'} | {s['file_count']} | {s['source_layout']} | {diff} |")
rows+=['','## 可确认的阶段变化','','- 较早的目录以平铺的 C++ 文件与 Dev-C++ 工程为主，随后出现模块、对象与文档等源码文件。','- 带 editor/package.json 的快照提供了独立的 Studio 版本声明；本次找到了 '+', '.join(report['unique_declared_studio_versions'])+'。','- 后续快照出现 src/、include/、cmake/ 等拆分目录；可通过每条记录的文件列表和差异清单核对。','- 33 个未关联文件中还存在 Studio 0.6.0 的 package.json、锁文件、Tauri 配置及发布文档线索；它们不是完整的 0.6.0 源码快照。','','## 如何比较','','请以恢复分支中的两个目录为输入比较；差异可以证明文件改变，不能单独证明真实开发顺序。例如：','','    git diff archive/recovered-history:snapshots/'+snapshots[0]['directory']+' archive/recovered-history:snapshots/'+snapshots[1]['directory'],'','每个快照的原树哈希、观测时间和完整变化列表保存在 snapshots.json、changes/；每个路径出现过的文件内容哈希保存在 file-history.json。']
rows+=['','## 每份目录快照的文件变更线索','','以下新增、修改均相对于前一个展示条目，仅用于导航，不作为原提交关系或任务完成的证明。完整路径列表见 changes/。']
for snap in snapshots:
    rows+=['','### '+snap['id']+' / Studio '+(snap['declared_studio_version']or'版本未知')]
    change=snap['changes_from_previous_display_entry']
    if not change:
        rows+=['最早的已知对象时间条目；没有可靠的更早父版本。']
        continue
    for label,key in [('新增文件','added'),('修改文件','modified'),('移除路径','removed')]:
        selected=[path for path in change[key]if path.endswith(('.cpp','.h','.hpp','.rs','.ts','.md','.verysh','.py','.ps1','.toml'))]
        if selected:rows+=['- '+label+'（节选）：'+', '.join(selected[:10])+('；其余见变化清单。'if len(selected)>10 else'。')]
    if change['same_blob_at_new_path']:rows+=['- 有 '+str(len(change['same_blob_at_new_path']))+' 组相同 blob 出现在新路径，可作为源码搬迁的直接证据。']
docs['recovery/ITERATIONS.md']=('\n'.join(rows)+'\n').encode()
orphan_rows=['# 未关联到完整目录快照的文件','','以下 33 个 blob 原样保存。建议路径仅是内容或文件格式推断，不把它当作原路径事实，也不将它们拼接进任何完整快照。','','| 原始 blob | 字节数 | 格式或推断路径线索 |','| --- | ---: | --- |']
for x in loose:
    hint=x.get('suggested_path')or', '.join(x.get('similarity_candidates',[]))or x.get('format')or x['encoding']
    orphan_rows.append(f"| [{x['oid']}](../loose-files/{x['oid']}.blob) | {x['bytes']} | {hint.replace('|','/')} |")
docs['recovery/LOOSE_FILES.md']=('\n'.join(orphan_rows)+'\n').encode()
readme=f"""# VerySH 旧版本恢复档案

本分支是独立的恢复归档；main 仍指向 {base}，工作目录、暂存区及当前源码不变。

## 已恢复什么

- 49 份项目根目录快照，逐棵保留原始 Git tree，不改文件字节或文件名。
- 原未引用对象中的 469 个 tree、1080 个 blob 均纳入本分支对象可达图。
- 1047 个旧 blob 能关联到目录快照；另外 33 个以原始哈希单独保存。
- 完整快照中可读出的 Studio 版本从 0.2.0 到 0.7.21，并含无版本号的更早平铺 C++ 工程。
- 另外发现 0.6.0 的零散文件，完整性未知，不冒充完整版本。
- 观测到的项目根对象文件时间范围为 {report['observed_object_mtime_range'][0]} 至 {report['observed_object_mtime_range'][1]}；另有 {report['snapshot_object_mtimes_unavailable']} 份根树缺少可用的松散对象文件时间。

## 从哪里查看

- [迭代线索表](recovery/ITERATIONS.md)：按对象文件时间展示，可点击每份源码目录。
- [快照目录](snapshots)：每个子目录是一棵原始源码树。
- [零散文件索引](recovery/LOOSE_FILES.md)：未恢复出原目录关系的文件。
- [完整机器可读清单](recovery/summary.json)、[原始对象清单](recovery/inventory.json)、[文件版本索引](recovery/file-history.json)。
- [单版本恢复工具](recovery/tools/restore.py)：可只提取一个版本到全新目录，不必检出整个归档。

## 必须保留的事实边界

没有找到任何原始 commit 对象。原提交日期、作者、说明和父子关系均未知，本次没有伪造这些信息。
归档提交的日期是本次备份日期，不是旧版本开发日期。
目录展示顺序依据本地松散对象文件 mtime，复制、迁移和解包可能改变它，不能将其当作严格开发时间线。
版本号是从原始 package.json 与 Tauri 配置中直接读出的 Studio 版本，不自动等同于语言运行时版本。
所有旧文件原样保留，包括 GBK 等非 UTF-8 文件和快照中原有的少量构建残留；没有转码、格式化或补写缺失文件。
此次验证只证明对象哈希、目录结构和提取结果一致，不宣称 49 个版本都能编译或运行。

## 恢复一个版本

下载本分支的 recovery/tools/restore.py 后，在已有仓库克隆中运行：

    python restore.py --repo /path/to/VerySH --ref origin/archive/recovered-history --list
    python restore.py --repo /path/to/VerySH --ref origin/archive/recovered-history --snapshot R01 --output /path/to/new-empty-location

输出位置必须不存在；工具不会覆盖已有目录。源码按 Git blob 原始字节写出，并逐文件校验哈希。
只需旧目录中的单个文件时，也可用 git show 读取原始对象：

    git show origin/archive/recovered-history:snapshots/{snapshots[0]['directory']}/README.md

## 备份与存储

快照直接引用原树，Git 自动复用相同 blob/tree，不另建 49 个安装包或 ZIP。
本地额外保存了一份约 {round((OUT/'original-unreachable.pack').stat().st_size/1024/1024,2)} MiB 的原未引用对象 pack，路径为 .cache/history-recovery/original-unreachable.pack；它的哈希记录在验证清单中。
远端归档本身已包含全部原对象，恢复不依赖这份本地 pack。
"""
docs['README.md']=readme.encode()
docs['recovery/tools/build_archive.py']=Path(__file__).read_bytes()
docs['recovery/tools/restore.py']=(OUT/'restore.py').read_bytes()
# Leaf entry mapping; snapshot and orphan objects stay byte-identical.
nested={}
for path,data in docs.items():
    node=nested
    pieces=path.split('/')
    for name in pieces[:-1]:node=node.setdefault(name,{})
    node[pieces[-1]]=('blob',blob(data),'100644')
nested['snapshots']={s['directory']:('tree',s['root_tree'],'40000')for s in snapshots}
nested['loose-files']={oid+'.blob':('blob',oid,'100644')for oid in orphans}
def build_node(node):
    return tree([(name,'tree',build_node(value),'40000')if isinstance(value,dict)else(name,*value)for name,value in node.items()])
archive_tree=build_node(nested)
reachable={line.split()[0]for line in git('rev-list','--objects',archive_tree).decode().splitlines()}
assert set(original)<=reachable,'Archive does not preserve every original object'
# Every embedded snapshot directory must still be the exact original tree.
for s in snapshots:
    assert git('rev-parse',archive_tree+':snapshots/'+s['directory']).decode().strip()==s['root_tree']
verification={'original_object_count':len(original),'original_objects_covered':len(set(original)&reachable),'original_object_hashes_checked':True,'snapshot_trees_preserved_exactly':len(snapshots),'original_pack_bytes':(OUT/'original-unreachable.pack').stat().st_size,'original_pack_sha256':hashlib.sha256((OUT/'original-unreachable.pack').read_bytes()).hexdigest(),'main_baseline':base,'main_and_index_unchanged':not git('status','--porcelain'),'historical_programs_built_or_run':False,'secret_pattern_matches':0,'scope_of_secret_check':'Common credential formats and private-key markers in all original blobs; not a proof of absence of every sensitive value.'}
docs['recovery/verification.json']=json_bytes(verification)
# Add the verification file to the same native object tree without changing snapshots.
nested['recovery']['verification.json']=('blob',blob(docs['recovery/verification.json']),'100644')
archive_tree=build_node(nested)
for name,data in docs.items():
    p=REPORTS/name;p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(data)
(OUT/'archive-tree.txt').write_text(archive_tree+'\n')
print(json.dumps({'archive_tree':archive_tree,'summary':report,'verification':verification},ensure_ascii=True,indent=2))
