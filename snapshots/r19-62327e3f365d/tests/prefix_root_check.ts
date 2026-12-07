import assert from 'node:assert/strict';
import fs from 'node:fs';
import * as Blockly from '../editor/node_modules/blockly/index.js';
import {serialized,readShape} from '../editor/src/blocks';
import {programState,programSource} from '../editor/src/program';
import {documentShape} from '../editor/src/model';
import {moduleSymbols,completionOptions} from '../editor/src/language';
const w=new WebAssembly.Instance(new WebAssembly.Module(fs.readFileSync('editor/public/verysh_syntax.wasm')),{}).exports as any;
function parse(source:string){const bytes=new TextEncoder().encode(source),p=w.vsh_alloc(bytes.length);new Uint8Array(w.memory.buffer,p,bytes.length).set(bytes);const r=w.vsh_parse(p,bytes.length),n=w.vsh_result_length();try{return JSON.parse(new TextDecoder().decode(new Uint8Array(w.memory.buffer,r,n)));}finally{w.vsh_free(p,bytes.length);w.vsh_free(r,n);}}
const source='# 文件说明 😀\nPrefix\n# first\nVar Int A 1\nDo Call EchoLine ( $ A )\n';
const ws=new Blockly.Workspace();const root=Blockly.serialization.blocks.append(programState(parse(source),serialized),ws) as any;
assert.equal(root.isDeletable(),false);assert.equal(programSource(root,readShape),source);
const loose=Blockly.serialization.blocks.append(serialized(documentShape(parse('Do Call EchoLine ( & "loose" )')).children[0]),ws) as any;
assert.equal(programSource(root,readShape),source,'unattached blocks never enter the program');
root.swap(0,1);assert.ok(programSource(root,readShape).indexOf('Do Call')<programSource(root,readShape).indexOf('Var Int'));
root.swap(0,1);assert.equal(programSource(root,readShape),source);
const first=root.getInputTargetBlock('item0');root.getInput('item0').connection.disconnect();assert.ok(!programSource(root,readShape).includes('Var Int A'));
root.getInput('item0').connection.connect(first.previousConnection);assert.equal(programSource(root,readShape),source);
root.getInput('item2').connection.connect(loose.previousConnection);assert.ok(programSource(root,readShape).includes('"loose"'));
const restored=Blockly.serialization.blocks.append(Blockly.serialization.blocks.save(root)!,new Blockly.Workspace()) as any;assert.equal(programSource(restored,readShape),programSource(root,readShape));
assert.throws(()=>programState(parse('Prefix\nPrefix'),serialized),/只能有一个/);
const moduleSource='Prefix\nImport Py & "python"\n';const files=new Map([['main.verysh',moduleSource]]);
assert.ok(moduleSymbols('From Py Json',moduleSource,'main.verysh',files,parse).some(s=>s.name==='Loads'));
assert.ok(moduleSymbols('From From Py Text Regex',moduleSource,'main.verysh',files,parse).some(s=>s.name==='Search'));
const incomplete=moduleSource+'Do Call From From Py Json Lo';assert.ok(completionOptions(incomplete,'main.verysh',incomplete.length,files,parse).some(s=>s.label==='Loads'));
for(const file of ['samples/python/basics.verysh','samples/python/openai_text.verysh','samples/python/openai_chat.verysh','samples/python/openai_stream.verysh']){const s=fs.readFileSync(file,'utf8'),r=parse(s);assert.ok(r.ok,r.error);const block=Blockly.serialization.blocks.append(programState(r,serialized),new Blockly.Workspace()) as any;assert.equal(programSource(block,readShape),s);}
console.log('Prefix root: exact Unicode/comment roundtrip, explicit reorder, detach/reattach, loose exclusion, serialization, nested library completion and examples passed.');
