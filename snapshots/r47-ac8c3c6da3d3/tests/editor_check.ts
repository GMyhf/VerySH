import assert from 'node:assert/strict';
import fs from 'node:fs/promises';
import {fileURLToPath} from 'node:url';
import {documentShape,render,byteToChar} from '../editor/src/model.ts';
const bytes=await fs.readFile(new URL('../editor/public/verysh_syntax.wasm',import.meta.url));
const {instance}=await WebAssembly.instantiate(bytes,{});const w=instance.exports as any;
function parse(source:string){const bytes=new TextEncoder().encode(source);const p=w.vsh_alloc(bytes.length);new Uint8Array(w.memory.buffer,p,bytes.length).set(bytes);const r=w.vsh_parse(p,bytes.length),n=w.vsh_result_length();try{return JSON.parse(new TextDecoder().decode(new Uint8Array(w.memory.buffer,r,n)));}finally{w.vsh_free(p,bytes.length);w.vsh_free(r,n);}}
const templates=JSON.parse(await fs.readFile(new URL('../syntax/nodes.json',import.meta.url),'utf8'));
for(const t of templates){const result=parse(t.source);assert.equal(result.ok,true,t.label+': '+result.error);assert.equal(render(documentShape(result)),t.source);}
const source='Prefix\n# 中文 😀 注释\nVar Int X + # 参数间注释\n 1 2\nDef Int F ( Int N ) (\n # 函数注释\n Return + N X\n)\n';const result=parse(source);assert.equal(result.ok,true,result.error);assert.equal(render(documentShape(result)),source);assert.equal(parse('Prefix\nVar Int X (').ok,false);assert.equal(byteToChar('😀中文',4),2);
console.log('WASM: all language palette templates, exact comment/Unicode roundtrip, invalid input and UTF-8 spans passed');

for(const name of ['modules/python/basic.verysh','modules/openai.verysh','modules/gl.verysh','modules/glut.verysh','generated/sample_cpp/module.verysh','generated/python_math.verysh']){const text=await fs.readFile(new URL('../'+name,import.meta.url),'utf8');const r=parse(text);assert.equal(r.ok,true,name+': '+r.error);assert.equal(render(documentShape(r)),text);}
console.log('Generated and shipped library modules share the same WASM syntax model');

const editing=documentShape(parse('Prefix\nDo Call EchoLine ( & "x" )\nDo Call EchoLine ( & "y" )\n'));const mutate=(n:any)=>{if(n.kind==='string'&&n.segments[0]==='"x"')n.segments[0]='"中文😀"';n.children.forEach(mutate);};mutate(editing);const edited=render(editing);const last=editing.children.at(-1)!;assert.equal(last.start,new TextEncoder().encode(edited.slice(0,edited.lastIndexOf('Do'))).length);console.log('Block edits recompute Unicode byte spans for text-position linking');

const delimiters='Prefix\nDo Call EchoLine ( & ")" )\nDo Call EchoLine ( & "]" )\n##\n)\n]\n##\n';const delimiterResult=parse(delimiters);assert.equal(delimiterResult.ok,true,delimiterResult.error);assert.equal(render(documentShape(delimiterResult)),delimiters);console.log('Quoted and commented closing delimiters remain data');
