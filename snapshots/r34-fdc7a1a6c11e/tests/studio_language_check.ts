import assert from 'node:assert/strict';
import fs from 'node:fs';
import {palette,completionOptions,issues} from '../editor/src/language';
import {projectTemplates} from '../editor/src/projects';
import {documentShape,render} from '../editor/src/model';
const {instance}=await WebAssembly.instantiate(fs.readFileSync('editor/public/verysh_syntax.wasm'),{});const w=instance.exports as any;
function parse(source:string){const bytes=new TextEncoder().encode(source),p=w.vsh_alloc(bytes.length);new Uint8Array(w.memory.buffer,p,bytes.length).set(bytes);const r=w.vsh_parse(p,bytes.length),n=w.vsh_result_length();try{return JSON.parse(new TextDecoder().decode(new Uint8Array(w.memory.buffer,r,n)));}finally{w.vsh_free(p,bytes.length);w.vsh_free(r,n);}}
const files=new Map<string,string>(Object.entries(projectTemplates[1].files) as [string,string][]);
const all=palette(parse,files,'main.verysh');for(const t of all){const r=parse(t.source);assert.ok(r.ok,t.label+': '+r.error);assert.equal(render(documentShape(r)),t.source);}
for(const t of projectTemplates)for(const [file,source]of Object.entries(t.files)){assert.ok(parse(source!).ok,t.name);assert.deepEqual(issues(source!,file,new Map(Object.entries(t.files) as [string,string][]),parse),[],t.name);}
const moduleSource=files.get('main.verysh')!+'\nCall From Calc ';
assert.ok(completionOptions(moduleSource,'main.verysh',moduleSource.length,files,parse).some(c=>c.label==='Add'),'module completion while typing');
const local='Prefix\nVar Int Local 3\nDo Call Load ( & "io" )\n';
assert.ok(completionOptions(local,'main.verysh',local.length,files,parse).some(c=>c.label==='Local'));
assert.ok(!completionOptions(local,'main.verysh',local.length,files,parse).some(c=>c.label==='Offset'),'no template variable pollution');
assert.ok(completionOptions(local,'main.verysh',local.length,files,parse).some(c=>c.label==='EchoLine'));
assert.ok(!completionOptions('Prefix','main.verysh',6,files,parse).some(c=>c.label==='EchoLine'),'unloaded library filtered');
assert.ok(issues('Prefix\nDo Call Load ( & "io" )\nDo Call EchoLine ()','main.verysh',files,parse).some(d=>d.message.includes('需要 1')));
assert.ok(issues('Prefix\nAssign Missing 1','main.verysh',files,parse).some(d=>d.message.includes('未定义')));
assert.ok(issues('Prefix\nBreak','main.verysh',files,parse).some(d=>d.severity==='error'));
assert.ok(issues('Prefix\nVar Int X (','main.verysh',files,parse)[0].from>0);
console.log(`${all.length} generated blocks, 4 project templates, VerySh completions and live diagnostics passed`);
