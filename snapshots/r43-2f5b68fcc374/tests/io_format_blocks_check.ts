import * as Blockly from '../editor/node_modules/blockly/core';
import {Blocks} from '../editor/src/blocks';
import {initSyntax,parse} from '../editor/src/model';
import {palette,issues} from '../editor/src/language';
import {text} from '../editor/src/syntax_tree';
import {readBlock,type AstBlock} from '../editor/src/blockly_tree';
const assert=(v:unknown,message:string)=>{if(!v)throw Error(message);};
const settle=async()=>{await new Promise(r=>setTimeout(r,80));await Blockly.renderManagement.finishQueuedRenders();};
try{
 await initSyntax();const file='main.verysh',files=new Map<string,string>();
 const entries=palette(parse,files,file),blocks=new Blocks(document.querySelector('#tree')!,entries,parse);
 blocks.symbolContext=()=>({file,files});let mirror='';blocks.onChange=s=>mirror=s;
 const source='Prefix\nDo Call EchoLine ( & "hello" )\n';blocks.load(parse(source),undefined,file);blocks.setTheme(true);await settle();
 const find=(kind:string,value?:string)=>(blocks.workspace.getAllBlocks(false) as AstBlock[]).find(b=>b.vsh?.node.kind===kind&&(!value||text(readBlock(b))===value))!;
 find('&').select();blocks.insert({...entries.find(e=>e.label==='Format'&&e.dependency?.load==='io')!,source:'Call Format ( & "count={:04d}" List ( 7 ) )'});await settle();
 assert(mirror.includes('Call Load ( & "io" )'),'automatic Load');assert(blocks.complete(),'all formatter slots connected');
 assert(find('List')&&find('list')&&find('&'),'template and list are independent AST nodes');
 find('number','7').setFieldValue('12','TEXT');await settle();assert(mirror.includes('12'),'list value edit sync');
 find('string','"count={:04d}"').setFieldValue('"count={:.2f}"','TEXT');await settle();assert(mirror.includes('count={:.2f}'),'template edit sync');
 find('number','12').unplug();await settle();assert(!blocks.complete(),'operand draggable as independent node');blocks.undo();await settle();assert(blocks.complete(),'undo restores operand');
 const saved=blocks.source();blocks.load(parse(saved),blocks.layout(),file,true);await settle();assert(blocks.source()===saved,'text roundtrip exact');
 assert(issues(saved,file,new Map(),parse).filter(p=>p.severity==='error').length===0,'valid static format');
 const choice=blocks.choices(find('symbol','Format')).find(c=>c.label==='FormatMap'&&c.dependency?.load==='io');assert(choice?.help?.includes('完整示例'),'searchable function and full help');
 document.querySelector('#result')!.textContent=JSON.stringify({ok:true,checks:['自动 Load','独立模板和列表积木','数值与模板编辑同步','独立拖出与撤销','文本往返','函数补全和帮助']},null,2);
 (window as any).formatCheck={blocks};
}catch(error){document.querySelector('#result')!.textContent=String(error);throw error;}
