import assert from 'node:assert/strict';
import fs from 'node:fs';
import {importEdits} from '../editor/src/refactor';
import {recentProjects,rememberProject,forgetProject} from '../editor/src/recent';
const w=new WebAssembly.Instance(new WebAssembly.Module(fs.readFileSync('editor/public/verysh_syntax.wasm')),{}).exports as any;
function parse(source:string){const bytes=new TextEncoder().encode(source),p=w.vsh_alloc(bytes.length);new Uint8Array(w.memory.buffer,p,bytes.length).set(bytes);const r=w.vsh_parse(p,bytes.length),n=w.vsh_result_length();try{return JSON.parse(new TextDecoder().decode(new Uint8Array(w.memory.buffer,r,n)));}finally{w.vsh_free(p,bytes.length);w.vsh_free(r,n);}}
const sources=new Map([
 ['main.verysh','Prefix\n# Import P & "pkg"\nVar String Note & "pkg/module.verysh"\nImport P # 注释😀\n & "pkg"\n'],
 ['pkg/module.verysh','Prefix\nImport C & "../common.verysh"\nImport Child & "./child"\n'],
 ['pkg/child.verysh','Prefix\nImport Parent & "./module.verysh"\n'],
 ['common.verysh','Prefix\n']
]);
const inventory=new Set(sources.keys()),moved=importEdits(sources,inventory,'pkg','src/newpkg',false,parse);
assert.equal(moved.length,2);const main=moved.find(e=>e.path==='main.verysh')!.source;assert.ok(main.includes('& "src/newpkg"'));assert.ok(main.includes('# Import P & "pkg"'));assert.ok(main.includes('Var String Note & "pkg/module.verysh"'));assert.ok(main.includes('# 注释😀'));
assert.ok(moved.find(e=>e.path==='pkg/module.verysh')!.source.includes('& "../../common.verysh"'));assert.ok(!moved.some(e=>e.path==='pkg/child.verysh'));
const caps=new Map(sources);caps.set('main.verysh','Prefix\nImport P & "PKG"\n');assert.ok(importEdits(caps,inventory,'pkg','src/pkg',false,parse,true).find(e=>e.path==='main.verysh')!.source.includes('src/pkg'));
const copied=importEdits(sources,inventory,'pkg','copies/pkg',true,parse);assert.equal(copied.length,1);assert.equal(copied[0].nextPath,'copies/pkg/module.verysh');assert.ok(!copied.some(e=>e.path==='main.verysh'));
const renamed=importEdits(sources,inventory,'pkg/child.verysh','pkg/renamed.verysh',false,parse);assert.ok(renamed[0].source.includes('& "renamed"'));assert.ok(!renamed[0].source.includes('Child & "./child"'));
const escaped=new Map([['main.verysh','Prefix\nImport P & "pkg"\n'],['pkg/module.verysh','Prefix\n']]);assert.ok(importEdits(escaped,new Set(escaped.keys()),'pkg','带$符号',false,parse)[0].source.includes('带$$符号'));
const data=new Map<string,string>(),storage={getItem:(k:string)=>data.get(k)??null,setItem:(k:string,v:string)=>data.set(k,v)};rememberProject(storage,'D:/Projects/Alpha');rememberProject(storage,'D:/Projects/Beta');rememberProject(storage,'d:/projects/ALPHA');assert.equal(recentProjects(storage).length,2);assert.equal(recentProjects(storage)[0].name,'ALPHA');forgetProject(storage,'d:/projects/alpha');assert.equal(recentProjects(storage)[0].name,'Beta');
console.log('Import refactor: incoming/outgoing, copy isolation, package shorthand, comments, Unicode escaping; recent project ordering/deduplication passed.');
