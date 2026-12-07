import assert from 'node:assert/strict';
import fs from 'node:fs';
import * as Blockly from '../editor/node_modules/blockly/index.js';
import {serialized,readShape} from '../editor/src/blocks';
import {programState,programSource,programPosition,type ProgramBlock} from '../editor/src/program';
import {decodeFile,uniqueFile,validRelative} from '../editor/src/explorer';
const w=new WebAssembly.Instance(new WebAssembly.Module(fs.readFileSync('editor/public/verysh_syntax.wasm')),{}).exports as any;
function parse(source:string){const b=new TextEncoder().encode(source),p=w.vsh_alloc(b.length);new Uint8Array(w.memory.buffer,p,b.length).set(b);const r=w.vsh_parse(p,b.length),n=w.vsh_result_length();try{return JSON.parse(new TextDecoder().decode(new Uint8Array(w.memory.buffer,r,n)));}finally{w.vsh_free(p,b.length);w.vsh_free(r,n);}}
const workspace=new Blockly.Workspace();
Blockly.Events.disable();const root=Blockly.serialization.blocks.append(programState(parse('Prefix\n# 保留注释\nVar Int A 1\nDef Int F () ( Return A )\nVar Int B 2\n'),serialized),workspace) as ProgramBlock;Blockly.Events.enable();
const source=()=>programSource(root,readShape as any),original=source();
const flush=()=>new Promise(resolve=>setTimeout(resolve,5));
async function roundtrip(action:()=>void){workspace.clearUndo();const before=source(),count=root.count;action();await flush();const after=source(),next=root.count;workspace.undo(false);await flush();assert.equal(source(),before,'undo source');assert.equal(root.count,count,'undo count');workspace.undo(true);await flush();assert.equal(source(),after,'redo source');assert.equal(root.count,next,'redo count');}
async function main(){
 await roundtrip(()=>root.shrink());assert.equal(root.count,3);assert.equal(source(),original,'empty slot only');
 const middle=root.getInputTargetBlock('item1')!;assert.equal(programPosition(middle.getChildren(false)[0])?.index,1);
 await roundtrip(()=>root.remove(1));assert.equal(root.count,2);assert.ok(!source().includes('Def Int F'));assert.ok(source().includes('# 保留注释'));assert.ok(!workspace.getAllBlocks(false).some(b=>(b as any).shape?.kind==='Return'));
 await roundtrip(()=>root.swap(0,1));assert.ok(source().indexOf('Var Int B')<source().indexOf('Var Int A'));
 await roundtrip(()=>root.grow());assert.equal(root.count,3);
 root.shrink();root.shrink();root.shrink();root.shrink();await flush();assert.equal(root.count,1);assert.equal(source(),'Prefix\n');
 const restored=Blockly.serialization.blocks.append(Blockly.serialization.blocks.save(root)!,new Blockly.Workspace()) as ProgramBlock;assert.equal(programSource(restored,readShape as any),'Prefix\n');
 assert.equal(decodeFile({kind:'text',encoding:'GB18030',bytes:[0xd6,0xd0,0xce,0xc4],size:4}).source,'中文');assert.equal(decodeFile({kind:'text',encoding:'GB18030',bytes:[0x81],size:1}).kind,'binary');
 assert.equal(uniqueFile('main.verysh',n=>n==='main.verysh'),'main2.verysh');assert.ok(validRelative('素材/配置.json'));assert.ok(!validRelative('../main.verysh'));assert.ok(!validRelative('C:/main.verysh'));
 console.log('Prefix add/remove nested subtree, order, grouped undo/redo, serialization, comments and file decoding passed.');workspace.dispose();
}
main().catch(error=>{console.error(error);process.exitCode=1;});
