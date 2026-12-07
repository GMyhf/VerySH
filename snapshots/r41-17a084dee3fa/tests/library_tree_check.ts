import assert from 'node:assert/strict';
import fs from 'node:fs';
import {documentShape} from '../editor/src/model';
import {libraryTree,dependencyPlan} from '../editor/src/library';
import {palette} from '../editor/src/language';
const w=new WebAssembly.Instance(new WebAssembly.Module(fs.readFileSync('editor/public/verysh_syntax.wasm')),{}).exports as any;
function parse(source:string){const bytes=new TextEncoder().encode(source),p=w.vsh_alloc(bytes.length);new Uint8Array(w.memory.buffer,p,bytes.length).set(bytes);const r=w.vsh_parse(p,bytes.length),n=w.vsh_result_length();try{return JSON.parse(new TextDecoder().decode(new Uint8Array(w.memory.buffer,r,n)));}finally{w.vsh_free(p,bytes.length);w.vsh_free(r,n);}}
async function main(){
const entries=palette(parse,new Map(),'main.verysh'),tree=libraryTree(entries);
const libs=tree.find(b=>b.name==='库')!,py=libs.children.find(b=>b.name==='python')!;
assert.ok(py.children.find(b=>b.name==='text')!.children.find(b=>b.name==='regex'));
const json=py.children.find(b=>b.name==='json')!.entries.find(t=>t.label==='Dumps')!;
assert.ok(json.help?.includes('String Dumps'));assert.ok(json.dependency?.path);
assert.equal(dependencyPlan('Prefix\nImport J & "python/json"',json.dependency!,parse).alias,'J');
assert.equal(dependencyPlan('Prefix\nVar Int json 0',json.dependency!,parse).alias,'json2');
console.log('Library tree: nested categories, parameter/docs metadata and alias planning passed.');
}
main().catch(e=>{console.error(e.message);process.exitCode=1;});
