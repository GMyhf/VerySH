import assert from 'node:assert/strict';
import fs from 'node:fs';
import {palette,issues} from '../editor/src/language';
import {libraryTree,libraryCategories} from '../editor/src/library';
const w=new WebAssembly.Instance(new WebAssembly.Module(fs.readFileSync('editor/public/verysh_syntax.wasm')),{}).exports as any;
function parse(source:string){const b=new TextEncoder().encode(source),p=w.vsh_alloc(b.length);new Uint8Array(w.memory.buffer,p,b.length).set(b);const r=w.vsh_parse(p,b.length),n=w.vsh_result_length();try{return JSON.parse(new TextDecoder().decode(new Uint8Array(w.memory.buffer,r,n)));}finally{w.vsh_free(p,b.length);w.vsh_free(r,n);}}
const entries=palette(parse,new Map(),'main.verysh'),strings=libraryTree(entries).find(n=>n.name==='数据')!.children.find(n=>n.name==='字符串')!;
assert.ok(strings.entries.some(n=>n.source==='& "文本"'&&n.label.includes('&')));
assert.ok(strings.entries.some(n=>n.source==='$ X'));
const categories=libraryCategories(entries,e=>({kind:'block',source:e.source}));let count=0;
const visit=(items:any[])=>{for(const item of items){if(item.kind==='category'){assert.ok(item.contents.every((n:any)=>n.kind==='category')||item.contents.every((n:any)=>n.kind==='block'),'no category mixes blocks and directories');visit(item.contents);}else count++;}};visit(categories);assert.equal(count,entries.length);
const check=(source:string)=>issues(source,'main.verysh',new Map([['main.verysh',source]]),parse);
const typo=check('Prefix\nDo Call Echoline ( & "hello" )');assert.ok(typo.some(n=>n.message.includes('EchoLine')&&n.message.includes('大小写')&&n.message.includes('Load ( & "io" )')));
const missing=check('Prefix\nDo Call EchoLine ( & "hello" )');assert.ok(missing.some(n=>n.message.includes('Load ( & "io" )')));
assert.equal(check('Prefix\nDo Call Load ( & "io" )\nDo Call EchoLine ( & "hello" )').length,0);
const loadedTypo=check('Prefix\nDo Call Load ( & "io" )\nDo Call Echoline ( & "hello" )');assert.ok(loadedTypo.some(n=>n.message.includes('EchoLine')&&n.message.includes('大小写')&&!n.message.includes('先添加')));
assert.ok(entries.filter(e=>e.source.includes('Call EchoLine')).filter(e=>e.category==='语句').every(e=>e.dependency?.load==='io'));
console.log('String palette, case-sensitive function suggestions, io loading hints and template dependencies passed.');
