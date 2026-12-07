"""Build a small pinned Python worker distribution from official CPython/PyPI archives."""
import argparse,hashlib,json,urllib.request,zipfile,shutil
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
def fetch(item,cache):
 path=cache/item['filename'];cache.mkdir(parents=True,exist_ok=True)
 if not path.exists():
  with urllib.request.urlopen(item['url'],timeout=60)as r:data=r.read(item['size']+1)
  if len(data)!=item['size']or hashlib.sha256(data).hexdigest()!=item['sha256']:raise RuntimeError('Archive integrity mismatch: '+item['filename'])
  path.write_bytes(data)
 if hashlib.sha256(path.read_bytes()).hexdigest()!=item['sha256']:raise RuntimeError('Cached archive modified: '+str(path))
 return path
def extract(path,destination):
 destination.mkdir(parents=True,exist_ok=True);root=destination.resolve()
 with zipfile.ZipFile(path)as archive:
  for member in archive.infolist():
   target=(root/member.filename).resolve()
   if not target.is_relative_to(root)or (member.external_attr>>16)&0o170000==0o120000:raise RuntimeError('Invalid archive path')
   if member.file_size>100*1024*1024:raise RuntimeError('Archive member too large')
  archive.extractall(root)
def main():
 p=argparse.ArgumentParser();p.add_argument('--output',default='dist/runtime/python');a=p.parse_args();lock=json.loads((ROOT/'interop/python.lock.json').read_text(encoding='utf8'));out=Path(a.output).resolve()
 extract(fetch(lock['python'],ROOT/'.cache/python-downloads'),out)
 for item in lock['wheels']:extract(fetch(item,ROOT/'.cache/python-downloads'),out/'Lib/site-packages')
 (out/'python313._pth').write_text('python313.zip\n.\nLib/site-packages\nimport site\n',encoding='utf8');shutil.copy2(ROOT/'interop/python.lock.json',out/'distribution.lock.json');print('Packaged CPython '+lock['version']+' x64 and '+str(len(lock['wheels']))+' pinned wheels at '+str(out))
if __name__=='__main__':main()
