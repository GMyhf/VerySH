import assert from 'node:assert/strict';
import fs from 'node:fs';
import * as Blockly from '../editor/node_modules/blockly/index.js';
import {serialized,readStatement,attachDependencies} from '../editor/src/blocks';
import {programState,programSource} from '../editor/src/program';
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
const ws=new Blockly.Workspace(),root=Blockly.serialization.blocks.append(programState(parse('Prefix\nVar Int json 0\n'),serialized),ws) as any;
await new Promise(r=>setTimeout(r,20));ws.clearUndo();Blockly.Events.setGroup(true);
const state=serialized(documentShape(parse('Do '+json.source)).children[0]);
state.extraState.help=json.help;state.extraState.dependency=json.dependency;
const block=Blockly.serialization.blocks.append(state,ws,{recordUndo:true}) as any;
assert.ok(!programSource(root,readStatement).includes('Import'),'detached library block adds no import');
root.getInput('item1').connection.connect(block.previousConnection);attachDependencies(root,parse);Blockly.Events.setGroup(false);
const emitted=programSource(root,readStatement);assert.match(emitted,/Import json2 & "python\/json.verysh"/);assert.match(emitted,/Call From json2 Dumps/);assert.ok(emitted.indexOf('Import')<emitted.indexOf('Do Call'));
attachDependencies(root,parse);assert.equal(programSource(root,readStatement),emitted);
assert.equal(block.getTooltip(),json.help);
await new Promise(r=>setTimeout(r,30));ws.undo(false);assert.equal(programSource(root,readStatement),'Prefix\nVar Int json 0\n');ws.undo(true);assert.equal(programSource(root,readStatement),emitted);
console.log('Library tree: nested categories, parameter/docs metadata, detached exclusion, auto-import, aliases, deduplication and single-group undo/redo passed.');
}
main().catch(e=>{console.error(e.message);process.exitCode=1;});
