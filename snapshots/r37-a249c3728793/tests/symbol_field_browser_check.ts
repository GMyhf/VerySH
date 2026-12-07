import * as Blockly from '../editor/node_modules/blockly/core';
import {Blocks} from '../editor/src/blocks';
import {initSyntax,parse} from '../editor/src/model';
import {palette} from '../editor/src/language';
import {text} from '../editor/src/syntax_tree';
import type {AstBlock} from '../editor/src/blockly_tree';
const assert=(value:unknown,message:string)=>{if(!value)throw Error(message);};
const settle=async()=>{await new Promise(r=>setTimeout(r,80));await Blockly.renderManagement.finishQueuedRenders();};
try{
await initSyntax();const file='main.verysh',files=new Map<string,string>();
const source='Prefix\nVar Int Count 7\nDo Call Echoline ( $ Count )\n';files.set(file,source);
const blocks=new Blocks(document.querySelector('#tree')!,palette(parse,files,file),parse);blocks.symbolContext=()=>({file,files});let mirror='';blocks.onChange=s=>mirror=s;
blocks.load(parse(source),undefined,file);blocks.setTheme(true);await settle();
const find=(kind:string,value?:string)=>(blocks.workspace.getAllBlocks(false) as AstBlock[]).find(b=>b.vsh?.node.kind===kind&&(!value||text(b.vsh.node)===value))!;
const open=(block:AstBlock)=>{const field=block.getField('TEXT') as any;field.openChoices();return document.querySelector<HTMLInputElement>('.blocklyHtmlInput')!;};
const input=open(find('symbol','Echoline'));assert(input&&document.querySelector('.symbol-picker'),'search dropdown opens');input.value='echolnie';input.dispatchEvent(new InputEvent('input',{bubbles:true}));
const echo=[...document.querySelectorAll<HTMLButtonElement>('.symbol-option')].find(b=>b.querySelector('strong')?.textContent==='EchoLine')!;assert(echo,'fuzzy function choice');echo.dispatchEvent(new PointerEvent('pointerdown',{bubbles:true,cancelable:true}));await settle();
assert(mirror.includes('Call EchoLine ( $ Count )'),'function choice retains arguments and syncs text');assert(mirror.includes('Call Load ( & "io" )'),'native library loaded automatically');assert(!document.querySelector('.symbol-picker'),'dropdown cleaned after selection');
const counter=open(find('symbol','Count'));counter.value='FreshName';counter.dispatchEvent(new InputEvent('input',{bubbles:true}));counter.dispatchEvent(new KeyboardEvent('keydown',{key:'Enter',bubbles:true,cancelable:true}));await settle();assert(blocks.source().includes('Var Int FreshName 7'),'manual new identifier kept');
blocks.load(parse('Prefix\nDo Call Unknown ()\n'),undefined,'incomplete');await settle();const callName=find('symbol','Unknown');const choice=blocks.choices(callName).find(c=>c.label==='EchoLine'&&c.dependency?.load==='io')!;blocks.selectChoice(callName,choice);await settle();assert(blocks.source().includes('Call Load ( & "io" )'),'dependency added before required args filled');assert(!blocks.complete(),'required argument remains a real empty slot');blocks.undo();assert(blocks.source()==='Prefix\nDo Call Unknown ()\n','choice and dependency undo together');
blocks.load(parse('Prefix\nVar Int autopku 0\nDo Call Unknown ()\n'),undefined,'module');await settle();const moduleChoice=blocks.choices(find('symbol','Unknown')).find(c=>c.label==='Version'&&c.dependency?.path?.includes('autopku'))!;blocks.selectChoice(find('symbol','Unknown'),moduleChoice);await settle();assert(blocks.source().includes('Import autopku2'),'Import alias avoids collisions');assert(blocks.source().includes('Call From autopku2 Version ()'),'qualified prefix selector inserted');
blocks.load(parse('Prefix\nVar int Count 1\nDo $ Coutn\n'),undefined,'fix');await settle();const actions:any[]=[];blocks.context(find('symbol','int'),actions);const fix=actions.find(a=>a.text.includes('修复：')&&a.text.includes('Int'));assert(fix,'type repair in block context menu');fix.callback();await settle();assert(blocks.source().includes('Var Int Count'),'one-click type fix');
const countField=find('symbol','Coutn');const variable=open(countField);variable.value='Cou';variable.dispatchEvent(new InputEvent('input',{bubbles:true}));variable.dispatchEvent(new KeyboardEvent('keydown',{key:'ArrowDown',bubbles:true,cancelable:true}));variable.dispatchEvent(new KeyboardEvent('keydown',{key:'Enter',bubbles:true,cancelable:true}));await settle();assert(blocks.source().includes('Do $ Count'),'keyboard variable completion');
open(find('symbol','Int'));assert(document.querySelectorAll('.symbol-option').length>0,'type choices visible');blocks.prepareFile('other',true);await settle();assert(!document.querySelector('.symbol-picker'),'file switch closes popup');
document.querySelector('#result')!.textContent=JSON.stringify({ok:true,checks:['函数模糊搜索与选择','变量手动输入与键盘补全','Load / Import、别名避让和单次撤销','缺参时立即添加依赖且保留真实槽位','类型一键修复、文件切换清理、文本同步']},null,2);
}catch(error){document.querySelector('#result')!.textContent=JSON.stringify({ok:false,error:String(error),stack:(error as Error).stack});throw error;}
