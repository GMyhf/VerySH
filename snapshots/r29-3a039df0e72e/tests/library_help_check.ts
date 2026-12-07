import assert from 'node:assert/strict';
import fs from 'node:fs';
import {declarations,palette} from '../editor/src/language';
import {helpHTML} from '../editor/src/help_view';
const w=new WebAssembly.Instance(new WebAssembly.Module(fs.readFileSync('editor/public/verysh_syntax.wasm')),{}).exports as any;
function parse(source:string){const b=new TextEncoder().encode(source),p=w.vsh_alloc(b.length);new Uint8Array(w.memory.buffer,p,b.length).set(b);const r=w.vsh_parse(p,b.length),n=w.vsh_result_length();try{return JSON.parse(new TextDecoder().decode(new Uint8Array(w.memory.buffer,r,n)));}finally{w.vsh_free(p,b.length);w.vsh_free(r,n);}}
const all=palette(parse,new Map(),'main.verysh'),root=all.filter(e=>e.category==='库 / autopku'&&e.source.startsWith('Call '));
assert.deepEqual(root.map(e=>e.label).sort(),['Available','Configure','Info','Version']);assert.ok(!all.some(e=>e.dependency&&e.source.startsWith('Do Call From')));
const module=fs.readFileSync('modules/autopku/module.verysh','utf8'),config=declarations(module,'autopku',parse).find(f=>f.name==='Configure')!.doc!;
assert.ok(config.includes('\n'));assert.ok(!config.includes('$n'));assert.ok(config.includes('Pair & "timeout" 90'));assert.ok(config.includes('不是需要创建的文件'));assert.ok(config.includes('cfg.toml'));
let examples=0;for(const path of [...fs.readdirSync('modules/autopku').map(n=>'modules/autopku/'+n),'modules/python/json.verysh']){const source=fs.readFileSync(path,'utf8');assert.ok(parse(source).ok,path);for(const f of declarations(source,path,parse).filter(f=>f.params)){assert.ok(f.doc?.includes('```verysh'),path+': '+f.name);for(const example of f.doc!.matchAll(/```verysh\n([\s\S]*?)```/g)){const r=parse(example[1]);assert.ok(r.ok,path+': '+f.name+' '+r.error);examples++;}}}
const html=helpHTML(config);assert.ok(html.includes('help-copy'));assert.ok(html.includes('Pair &amp; &quot;timeout&quot; 90'));assert.ok(!helpHTML('```text\n<script>alert(1)</script>\n```').includes('<script>'));
fs.mkdirSync('.cache/help-examples',{recursive:true});fs.writeFileSync('.cache/help-examples/configure.verysh',[...config.matchAll(/```verysh\n([\s\S]*?)```/g)][0][1]);
for(const name of ['Loads','DumpsOptions']){const doc=declarations(fs.readFileSync('modules/python/json.verysh','utf8'),'json',parse).find(f=>f.name===name)!.doc!;fs.writeFileSync('.cache/help-examples/'+name+'.verysh',[...doc.matchAll(/```verysh\n([\s\S]*?)```/g)][0][1]);}
console.log(`Library help: one AutoPKU entry per function, decoded documentation, ${examples} parsed examples and escaped/copyable help blocks passed.`);
