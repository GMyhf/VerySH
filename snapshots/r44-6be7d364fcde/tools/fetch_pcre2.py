"""Fetch pinned PCRE2 source into this repository; never install system tools."""
import hashlib,json,tarfile,urllib.request
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
VERSION='10.49'
URL='https://github.com/PCRE2Project/pcre2/releases/download/pcre2-10.49/pcre2-10.49.tar.bz2'
SHA256='53c156e1ba416a20da8e65395daa132da0d80e76910424caca3fcdae7831d384'
def main():
    target=ROOT/'third_party'/('pcre2-'+VERSION)
    if all((target/name).exists() for name in ['src/pcre2_compile.c','CMakeLists.txt','verysh-source.json']):return target
    cache=ROOT/'.cache/dependencies';cache.mkdir(parents=True,exist_ok=True);archive=cache/('pcre2-'+VERSION+'.tar.bz2')
    if not archive.exists()or hashlib.sha256(archive.read_bytes()).hexdigest()!=SHA256:
        data=urllib.request.urlopen(URL,timeout=60).read();assert hashlib.sha256(data).hexdigest()==SHA256,'PCRE2 source checksum mismatch';archive.write_bytes(data)
    parent=(ROOT/'third_party').resolve();parent.mkdir(exist_ok=True)
    with tarfile.open(archive)as source:
        for member in source.getmembers():
            resolved=(parent/member.name).resolve();assert resolved.is_relative_to(parent)and resolved!=parent,'Archive path escapes third_party'
        source.extractall(parent,filter='data')
    (target/'verysh-source.json').write_text(json.dumps({'version':VERSION,'url':URL,'sha256':SHA256},indent=2)+'\n',encoding='utf8')
    return target
if __name__=='__main__':print(main())
