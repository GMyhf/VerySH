import fs from 'node:fs';
import path from 'node:path';
const root = path.resolve(import.meta.dirname, '../..');
const read = p => fs.readFileSync(path.join(root,p),'utf8');
const native = [];const constants=[];
const decode = {i:'Int',l:'Long',b:'Bool',c:'Char',d:'Double',s:'String',f:'Func',a:'Any'};
for (const dir of fs.readdirSync(path.join(root,'lib'),{withFileTypes:true}).filter(d=>d.isDirectory())) {
  const base='lib/'+dir.name;
  const docs={};
  if(fs.existsSync(path.join(root,base,'documentation.verysh')))for(const m of read(base+'/documentation.verysh').matchAll(/^Document\s+(\S+)\s+&\s+"(.*)"/gm))docs[m[1]]=m[2];
  const cpp=fs.readdirSync(path.join(root,base)).filter(f=>/\.(cpp|h|inc)$/.test(f)).map(f=>read(base+'/'+f)).join('\n');
  for(const m of cpp.matchAll(/\bK\(([A-Z][A-Z_0-9]+)\)/g))constants.push({name:m[1],library:dir.name});
  const rows=[...cpp.matchAll(/(?:\{|\bA\(|\bCreate_func\()\s*"(\w+)"\s*,\s*"([a-zA-Z]+)"\s*,/g),...cpp.matchAll(/\bX\(\s*(\w+)\s*,\s*"([a-zA-Z]+)"/g)];
  for(const m of rows){
    if([...m[2]].some(c=>!decode[c.toLowerCase()]))continue;
    const params=[...m[2].slice(1)].map((c,i)=>({type:decode[c.toLowerCase()],name:'Arg'+(i+1),ref:c===c.toUpperCase()}));
    native.push({name:m[1],library:dir.name,result:decode[m[2][0].toLowerCase()],params,doc:docs[m[1]]??''});
  }
}
const seen=new Set();for(let i=native.length-1;i>=0;i--){const key=native[i].library+':'+native[i].name;if(seen.has(key))native.splice(i,1);else seen.add(key);}
const modules={};
for(const f of fs.readdirSync(path.join(root,'modules'),{recursive:true}).map(f=>f.replaceAll('\\','/')).filter(f=>f.endsWith('.verysh')))modules[f]=read('modules/'+f);
for(const f of ['generated/sample_cpp/module.verysh','generated/python_math.verysh'])if(fs.existsSync(path.join(root,f)))modules[f]=read(f);
const runtime=[];for(const source of ['native.cpp','docs.cpp'])for(const m of read(source).matchAll(/(?:\{|Create_func\()\s*"(\w+)"\s*,\s*"([a-zA-Z]+)"\s*,/g)){if([...m[2]].some(c=>!decode[c.toLowerCase()]))continue;runtime.push({name:m[1],result:decode[m[2][0].toLowerCase()],params:[...m[2].slice(1)].map((c,i)=>({type:decode[c.toLowerCase()],name:'Arg'+(i+1)}))});}
const grammar=read('syntax/src/lib.rs').split('match head.as_str(){')[1].split('if children.is_empty()')[0];
const keywords=[...new Set([...grammar.matchAll(/"([A-Za-z]+)"/g)].map(m=>m[1]).concat('Prefix True False Null Random Break Gap Exit Nop Self Base Func Artifact Module PythonObject NativeObject X64 X86 EXE DLL'.split(' ')))];
fs.mkdirSync(path.join(root,'editor/src/generated'),{recursive:true});
fs.writeFileSync(path.join(root,'editor/src/generated/catalog.json'),JSON.stringify({native,modules,keywords,constants,runtime,languageDocumentation:read("language_docs.h").split('R"VERYSH(')[1].split(')VERYSH"')[0]},null,2));
fs.cpSync(path.join(root,'editor/node_modules/blockly/media'),path.join(root,'editor/public/blockly/media'),{recursive:true});
console.log(`VerySh catalog: ${native.length} native functions, ${Object.keys(modules).length} modules; Blockly media bundled`);

fs.mkdirSync(path.join(root,"editor/public/licenses"),{recursive:true});
fs.copyFileSync(path.join(root,"editor/node_modules/@vscode/codicons/LICENSE"),path.join(root,"editor/public/licenses/Codicons-CC-BY-4.0.txt"));
fs.writeFileSync(path.join(root,"editor/public/licenses/Codicons-NOTICE.txt"),"Codicons by Microsoft, https://github.com/microsoft/vscode-codicons . Licensed under CC BY 4.0; glyph geometry unchanged; theme colours and raster sizes adapted.\n");

const iconNames=["add","remove","type-hierarchy-sub"];fs.writeFileSync(path.join(root,"editor/src/generated/icons.json"),JSON.stringify(Object.fromEntries(iconNames.map(name=>[name,read("editor/node_modules/@vscode/codicons/src/icons/"+name+".svg")]))));
