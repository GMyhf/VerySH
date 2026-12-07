import assert from 'node:assert/strict';
import fs from 'node:fs';
import * as Blockly from '../editor/node_modules/blockly/index.js';
import {serialized,readShape,readStatement} from '../editor/src/blocks';
import {compactPlan,at,changeList,text} from '../editor/src/compact';
import {documentShape} from '../editor/src/model';
import {palette} from '../editor/src/language';
const instance=new WebAssembly.Instance(new WebAssembly.Module(fs.readFileSync('editor/public/verysh_syntax.wasm')),{});const w=instance.exports as any;
function parse(source:string){const bytes=new TextEncoder().encode(source),p=w.vsh_alloc(bytes.length);new Uint8Array(w.memory.buffer,p,bytes.length).set(bytes);const r=w.vsh_parse(p,bytes.length),n=w.vsh_result_length();try{return JSON.parse(new TextDecoder().decode(new Uint8Array(w.memory.buffer,r,n)));}finally{w.vsh_free(p,bytes.length);w.vsh_free(r,n);}}
const all=palette(parse,new Map(),'main.verysh');
for(const t of all){const root=documentShape(parse(t.source));for(const n of root.children){const plan=compactPlan(n);for(const row of plan.rows){if(row.slot)assert.ok(at(n,row.slot));for(const p of row.parts)if(p.kind!=='label')assert.ok(at(n,p.path));}assert.equal(text(n),t.source.slice(n.start,n.end));}}
const workspace=new Blockly.Workspace();
const make=(source:string)=>Blockly.serialization.blocks.append(serialized(documentShape(parse(source)).children[0]),workspace) as any;
let b=make('Var Int Score 10');assert.equal(b.getDescendants(false).length,1);b.setFieldValue('Long','field_0');b.setFieldValue('Points','field_1');b.setFieldValue('25','field_2');assert.equal(text(readShape(b)),'Var Long Points 25');
b=make('Def Int Add ( Int A Int B ) ( Return + A B )');assert.equal(b.getDescendants(false).length,3);b.setFieldValue('X','field_2_1');assert.equal(text(readShape(b)),'Def Int Add ( Int X Int B ) ( Return + A B )');
const saved=Blockly.serialization.blocks.save(b)!;const copy=Blockly.serialization.blocks.append(saved,new Blockly.Workspace()) as any;assert.equal(text(readShape(copy)),text(readShape(b)));
const body=at(b.shape,[3]);assert.equal(body.children.length,1);b.mutate([2],true,true,false);assert.equal(at(readShape(b),[2]).children.length,6);b.mutate([2],false,true,false);assert.equal(at(readShape(b),[2]).children.length,4);
b.mutate([3],true,false,true);assert.equal(at(readShape(b),[3]).children.length,2);assert.equal(at(readShape(b),[3,1]).segments[0],'Nop');b.mutate([3],false,false,true);assert.equal(at(readShape(b),[3]).children.length,1);
const commented=make('Do Call EchoLine ( # 参数注释\n & "中文😀" )');assert.equal(text(readStatement(commented)),'Do Call EchoLine ( # 参数注释\n & "中文😀" )');assert.equal(commented.getDescendants(false).length,1);
const empty=documentShape(parse('Call F ()')).children[0];changeList(empty,[1],true,false,false);assert.ok(parse(text(empty)).ok);changeList(empty,[1],false,false,false);assert.ok(parse(text(empty)).ok);
console.log(`${all.length} compact templates: fields, function parameters, body statements, serialization and Unicode comments passed; Var 1 block, Def/Add 3 blocks.`);
