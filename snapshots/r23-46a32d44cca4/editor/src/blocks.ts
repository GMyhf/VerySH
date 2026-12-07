import * as Blockly from 'blockly';
import {fieldIcon} from './icons';
import {blockHelp,helpMenu} from './block_help';
import catalog from './generated/catalog.json';
import * as Zh from 'blockly/msg/zh-hans';
Blockly.setLocale(Zh as unknown as Record<string,string>);
import type {Shape,SyntaxResult} from './model';
import {documentShape,render} from './model';
import operators from '../../syntax/operators.json';
import {programState,programSource,isStatement,programPosition,statementMenu,appendToProgram,type ProgramBlock} from './program';
import {libraryTree,dependencyPlan,type PaletteEntry,type Dependency} from './library';
import {compactPlan,at,pathKey,text,clone,editField,changeList,type Path} from './compact';
export type PrefixBlock=Blockly.BlockSvg & {shape:Shape;statementFrame?:{id:string;segments:string[]};statement:boolean;refreshRole:()=>void;leading?:string;help?:string;dependency?:Dependency;emitted?:Shape;rebuild:()=>void;mutate:(path:Path,add:boolean,parameters:boolean,body:boolean)=>void;saveExtraState:()=>any;loadExtraState:(s:any)=>void};
export function readShape(b:PrefixBlock):Shape {
 const result=clone(b.shape);const plan=compactPlan(b.shape);
 for(const row of plan.rows){for(const p of row.parts){if(p.kind==='field'){const value=b.getFieldValue('field_'+pathKey(p.path));if(value!==null)editField(result,p.path,value);}if(p.kind==='operator'){const n=at(result,p.path),value=b.getFieldValue('op_'+pathKey(p.path));if(value&&value!==n.kind){n.segments[0]=value+n.segments[0].slice(n.kind.length);n.kind=value;}}}
 if(row.slot){const child=b.getInputTargetBlock('slot_'+pathKey(row.slot)) as PrefixBlock|null;const parent=at(result,row.slot.slice(0,-1));parent.children[row.slot.at(-1)!]=child?(row.role==='statement'?readStatement(child):readShape(child)):{id:'empty',kind:'empty',segments:[''],children:[],start:0,end:0};}}
 b.emitted=result;return result;
}
// A block keeps its value expression; its destination owns whether that value is
// evaluated as a statement. The source frame preserves explicit Do comments.
export function readStatement(b:PrefixBlock):Shape {const value=readShape(b);return isStatement(value)?value:{id:b.statementFrame?.id??value.id,kind:'Do',segments:b.statementFrame?.segments??['Do ',''],children:[value],start:value.start,end:value.end};}
export function statementDestination(b:Blockly.Block){return !!b.previousConnection?.targetConnection?.getCheck()?.includes('VshStatement');}
export function serialized(s:Shape,ids=false,statement=true):any {
 const frame=s.kind==='Do'&&s.children.length===1?{id:s.id,segments:s.segments}:undefined,content=frame?s.children[0]:s;
 return {type:'prefix_node',...(ids?{id:s.id}:{}),extraState:{shape:clone(content),statement,statementFrame:frame},inputs:Object.fromEntries(compactPlan(content).rows.filter(r=>r.slot).map(r=>['slot_'+pathKey(r.slot!),{block:serialized(at(content,r.slot!),ids,r.statement)}]))};
}
export function attachDependencies(root:ProgramBlock,parse:(s:string)=>SyntaxResult){
 for(const item of root.getDescendants(false)){
  const block=item as unknown as PrefixBlock,dep=block.dependency;if(!dep)continue;
  const validSource=programSource(root,readStatement);
  const plan=dependencyPlan(validSource,dep,parse);
  if(dep.alias&&plan.alias!==dep.alias){
   for(const child of block.getDescendants(false) as PrefixBlock[]){if(!child.shape)continue;
    for(const row of compactPlan(child.shape).rows)for(const part of row.parts){if(part.kind!=='field')continue;const parent=at(child.shape,part.path.slice(0,-1));if(parent.kind==='From'&&part.path.at(-1)===0&&child.getFieldValue('field_'+pathKey(part.path))===dep.alias)child.setFieldValue(plan.alias,'field_'+pathKey(part.path));}
   }
  }
  // Forget the pending dependency with an undoable mutation. Restoring a drag
  // restores this metadata as well; ordinary layout changes do not add imports.
  const before=JSON.stringify(block.saveExtraState());block.dependency=undefined;
  Blockly.Events.fire(new Blockly.Events.BlockChange(block,'mutation',null,before,JSON.stringify(block.saveExtraState())));
  if(!plan.source)continue;
  const shape=documentShape(parse(plan.source)).children[0];const imported=Blockly.serialization.blocks.append(serialized(shape),root.workspace,{recordUndo:true});
  root.grow();for(let i=root.count-1;i>0;i--)root.swap(i,i-1);
  root.getInput('item0')!.connection!.connect(imported.previousConnection!);
 }
}

Blockly.Blocks['prefix_node']={
 refreshRole(this:PrefixBlock){const field=this.getField('contextRole');if(field){const label=statementDestination(this)?'Do':'';if(field.getValue()!==label){Blockly.Events.disable();try{field.setValue(label);}finally{Blockly.Events.enable();}}}},
 customContextMenu(this:PrefixBlock,options:any[]){helpMenu(this,options);statementMenu(this,options);if(!this.getParent()){const root=this.workspace.getBlockById('program') as ProgramBlock|null;if(root)options.push({text:'接入 Prefix 末尾（作为语句）',enabled:true,callback:()=>appendToProgram(this,root)});}},
 init(this:PrefixBlock){this.shape={id:'',kind:'number',segments:['0'],children:[],start:0,end:0};this.setOutput(true);this.rebuild();},
 saveExtraState(this:PrefixBlock){return {shape:clone(readShape(this)),statement:this.statement,statementFrame:this.statementFrame,leading:this.leading,help:this.help,dependency:this.dependency};},
 loadExtraState(this:PrefixBlock,s:{shape:Shape;statementFrame?:PrefixBlock["statementFrame"];statement?:boolean;leading?:string;help?:string;dependency?:Dependency}){this.shape=clone(s.shape);this.statementFrame=s.statementFrame;this.statement=true;this.leading=s.leading;this.help=s.help;this.dependency=s.dependency;this.setOutput(false);this.setPreviousStatement(this.statement,isStatement(this.shape)?'VshStatement':['VshExpression','VshStatement']);this.rebuild();},
 mutate(this:PrefixBlock,path:Path,add:boolean,parameters:boolean,body:boolean){const state=this.saveExtraState();const previous=JSON.stringify(state);this.shape=clone(state.shape);const group=Blockly.Events.getGroup();Blockly.Events.setGroup(group||true);try{changeList(this.shape,path,add,parameters,body);const next=clone(this.shape);this.rebuild();Blockly.Events.fire(new Blockly.Events.BlockChange(this,'mutation',null,previous,JSON.stringify({...state,shape:next})));for(const row of compactPlan(next).rows){if(!row.slot)continue;const input=this.getInput('slot_'+pathKey(row.slot));if(input?.connection&&!input.connection.targetBlock()){const child=Blockly.serialization.blocks.append(serialized(at(next,row.slot),false,row.statement),this.workspace,{recordUndo:true});input.connection.connect(row.statement?child.previousConnection!:child.outputConnection!);}}}finally{Blockly.Events.setGroup(group||false);}},
 rebuild(this:PrefixBlock){const connections=new Map(this.inputList.filter(i=>i.connection).map(i=>[i.name,i.connection!.targetConnection]));for(const input of [...this.inputList])this.removeInput(input.name);
 const s=this.shape,plan=compactPlan(s);this.setInputsInline(!plan.body);this.setColour(['Def','Lambda','Class','Struct'].includes(s.kind)?270:['If','For','While','Try','ForEach'].includes(s.kind)?195:['Var','Assign','Field'].includes(s.kind)?210:['Call','Do','Import'].includes(s.kind)?165:operators.includes(s.kind)?230:40);
 plan.rows.forEach((row,index)=>{const name=row.slot?'slot_'+pathKey(row.slot):'row_'+index;const input=row.slot?(row.statement?this.appendStatementInput(name):this.appendValueInput(name)).setCheck(row.role==='statement'?'VshStatement':'VshExpression'):this.appendDummyInput(name);
 if(index===0&&!isStatement(s))input.appendField(new Blockly.FieldLabel(''),'contextRole');
 for(const p of row.parts){if(p.kind==='label')input.appendField(p.text);else if(p.kind==='field'){input.appendField(new Blockly.FieldTextInput(text(at(s,p.path))),'field_'+pathKey(p.path));}else if(p.kind==='operator'){const menu=new Blockly.FieldDropdown(operators.map(op=>[op,op]));menu.setValue(at(s,p.path).kind);input.appendField(menu,'op_'+pathKey(p.path));}else{input.appendField(new Blockly.FieldImage(fieldIcon('add'),16,16,p.parameters?'增加参数':'增加列表项',()=>this.mutate(p.path,true,p.parameters,p.body)));input.appendField(new Blockly.FieldImage(fieldIcon('remove'),16,16,p.parameters?'删除末尾参数':'删除末尾列表项',()=>this.mutate(p.path,false,p.parameters,p.body)));}}
 const connection=connections.get(name);if(input.connection&&connection)input.connection.connect(connection);
 });
 for(const [name,connection]of connections)if(connection&&!this.getInput(name))connection.getSourceBlock().dispose(false);
 this.setTooltip(this.help||'表达式拖入 Prefix 或正文自动作为 Do 语句执行；拖入初值或参数使用返回值。直接编辑类型、名称和参数。复杂表达式可嵌套；＋／− 添加或移除参数、正文项。内容与 VerySh 文本双向同步。');
 this.refreshRole();
 const comments=s.segments.filter(g=>g.includes('#')).join('\n');if(comments)this.setCommentText(comments);
 }
};
export class Blocks {
 workspace:Blockly.WorkspaceSvg;updating=false;onChange=(_source:string)=>{};onSelect=(_start:number,_end:number)=>{};onNotice=(_message:string)=>{};onHelp=(_title:string,_body:string)=>{};private documentId='';private lastSource='';
 constructor(host:HTMLElement,templates:PaletteEntry[],parser:(s:string)=>SyntaxResult){
 this.parser=parser;this.templates=templates;
 this.workspace=Blockly.inject(host,{toolbox:{kind:'categoryToolbox',contents:[]},maxInstances:{prefix_program:1},media:new URL('blockly/media/',document.baseURI).href,sounds:false,readOnly:false,trashcan:true,collapse:true,zoom:{controls:true,wheel:true,startScale:0.85,minScale:0.25,maxScale:2},move:{scrollbars:true,drag:true,wheel:true},grid:{spacing:24,length:1,colour:'#667085',snap:true}});
 blockHelp.set(this.workspace,block=>{const node=block as PrefixBlock;const kind=node.shape?.kind??'Prefix';const sections=catalog.languageDocumentation.split(/\n\s*\n/).filter(line=>new RegExp('(^|[^A-Za-z])'+kind.replace(/[.*+?^${}()|[\]\\]/g,'\\$&')+'(?:[^A-Za-z]|$)').test(line));this.onHelp(kind+' 帮助',node.help||sections.join('\n\n')||('源码：\n'+(node.shape?render(readShape(node)):this.source())+'\n\n'+catalog.languageDocumentation));});
 this.setTemplates(templates);this.setTheme(document.documentElement.dataset.theme==='light');
 host.addEventListener('keydown',event=>{if(!event.altKey||!['ArrowUp','ArrowDown'].includes(event.key)||(event.target as HTMLElement).closest('input,textarea,[contenteditable=true]'))return;const selected=Blockly.getSelected();if(!(selected instanceof Blockly.BlockSvg)||selected.workspace!==this.workspace)return;const position=programPosition(selected);if(!position)return;event.preventDefault();event.stopPropagation();position.root.swap(position.index,position.index+(event.key==='ArrowUp'?-1:1));});
 let pending=0;
 this.workspace.addChangeListener(e=>{if(this.updating)return;if(e.type===Blockly.Events.SELECTED){const b=this.workspace.getBlockById((e as Blockly.Events.Selected).newElementId??'') as PrefixBlock|null;if(b?.shape)this.onSelect(b.shape.start,b.shape.end);return;}if(e.isUiEvent)return;if(e.type===Blockly.Events.BLOCK_MOVE||e.type===Blockly.Events.BLOCK_CREATE)for(const node of this.workspace.getAllBlocks(false))if(node.type==='prefix_node')(node as PrefixBlock).refreshRole();if(e.recordUndo&&(e.type===Blockly.Events.BLOCK_MOVE||e.type===Blockly.Events.BLOCK_CREATE)){const group=Blockly.Events.getGroup();Blockly.Events.setGroup(e.group||true);try{this.addDependencies();}finally{Blockly.Events.setGroup(group||false);}}clearTimeout(pending);pending=window.setTimeout(()=>{if(!this.updating){const source=this.source();if(source!==this.lastSource){this.lastSource=source;this.onChange(source);}this.warnDetached();}},70);});
 }
 private loaded=false;
 private parser:(s:string)=>SyntaxResult;private templates:PaletteEntry[];
 setTemplates(templates:PaletteEntry[],query=''){
 this.templates=templates;const filtered=templates.filter(t=>!query||(t.label+' '+t.source+' '+t.category+' '+t.help).toLowerCase().includes(query.toLowerCase()));
 const toolbox=this.workspace.getToolbox() as Blockly.Toolbox|null;const flatten=(items:any[]):any[]=>items.flatMap(t=>[t,...flatten(t.getChildToolboxItems?.()??[])]);const key=(t:any):string=>t?(t.getParent()?key(t.getParent())+'/':'')+(t.getName?.()??''):'';const open=new Set(flatten(toolbox?.getToolboxItems()??[]).filter(t=>t.isExpanded?.()).map(key));const selected=key(toolbox?.getSelectedItem());
 const leaf=(name:string,path:string,entries:PaletteEntry[])=>{const key='LIB_'+path;this.workspace.registerToolboxCategoryCallback(key,()=>entries.flatMap(t=>{const r=this.parser(t.source);if(!r.ok)return [];const root=documentShape(r),state=serialized(root.children[0]??root);Object.assign(state.extraState,{help:t.help,dependency:t.dependency});return [{kind:'block',...state}];}));return {kind:'category',id:path,name,custom:key};};
 const branches=(items:ReturnType<typeof libraryTree>):any[]=>items.map(b=>b.children.length?{kind:'category',id:b.path,name:b.name,expanded:!!query||open.has(b.path),contents:[...(b.entries.length?[leaf('函数',b.path+'/@',b.entries)]:[]),...branches(b.children)]}:leaf(b.name,b.path,b.entries));
 this.workspace.updateToolbox({kind:'categoryToolbox',contents:branches(libraryTree(filtered))});if(selected){const next=flatten(toolbox?.getToolboxItems()??[]).find(t=>key(t)===selected);if(next)toolbox?.setSelectedItem(next);}
 }
 addDependencies(){const root=this.root();if(root)attachDependencies(root,this.parser);}
 annotate(state:any){if(!state)return;const shape=state.extraState?.shape as Shape|undefined;if(shape){const key=(s:string)=>s.split('(')[0].replace(/\s+/g,' ').trim();const match=this.templates.find(t=>t.help&&key(t.source)===key(render(shape)));if(match)state.extraState.help=match.help;}for(const value of Object.values(state.inputs??{}) as any[])this.annotate(value.block);}
 setTheme(light:boolean){this.workspace.setTheme(Blockly.Theme.defineTheme(light?'verysh-light':'verysh-dark',{name:light?'verysh-light':'verysh-dark',base:Blockly.Themes.Classic,componentStyles:{workspaceBackgroundColour:light?'#f5f7fa':'#141b24',toolboxBackgroundColour:light?'#eef1f5':'#1b2430',toolboxForegroundColour:light?'#28384a':'#d8e2f0',flyoutBackgroundColour:light?'#e5eaf0':'#202c39',flyoutForegroundColour:light?'#243348':'#d8e2f0',flyoutOpacity:1,scrollbarColour:light?'#a5b3c4':'#52657e',insertionMarkerColour:'#42bda8',insertionMarkerOpacity:0.5}}));}
 prepareFile(id:string,force=false){if(!force&&this.documentId===id)return;this.updating=true;Blockly.Events.disable();try{this.workspace.clear();Blockly.serialization.blocks.append(programState(this.parser('Prefix\n'),serialized),this.workspace);this.documentId='';}finally{Blockly.Events.enable();this.updating=false;}this.warnDetached();}
 root(){return this.workspace.getBlockById('program') as ProgramBlock|null;}
 insert(entry:string|PaletteEntry){const source=typeof entry==='string'?entry:entry.source;const r=this.parser(source);if(!r.ok)throw Error(r.error);const root=this.root();if(!root)throw Error('缺少 Prefix 根');Blockly.Events.setGroup(true);try{for(const child of documentShape(r).children){const state=serialized(child);if(typeof entry!=='string')Object.assign(state.extraState,{help:entry.help,dependency:entry.dependency});const block=Blockly.serialization.blocks.append(state,this.workspace,{recordUndo:true}) as PrefixBlock;appendToProgram(block,root);this.workspace.centerOnBlock(block.id);}this.addDependencies();}finally{Blockly.Events.setGroup(false);}this.warnDetached();}
 undo(redo=false){this.workspace.undo(redo);}
 fit(){this.workspace.zoomToFit();}
 warnDetached(){const root=this.root();const loose=this.workspace.getTopBlocks(false).filter(b=>b!==root);for(const b of this.workspace.getAllBlocks(false))if(b.type==='prefix_node'){(b as PrefixBlock).refreshRole();(b as Blockly.BlockSvg).setWarningText(loose.includes(b)?(isStatement((b as PrefixBlock).shape)?'未接入 Prefix：请拖入空位置，或右键接入末尾。':'未接入：可拖入 Prefix/正文自动生成 Do，或拖入初值/参数位置使用返回值；也可右键接入 Prefix。'):null);}this.onNotice(loose.length?`${loose.length} 个游离积木未接入 Prefix，不参与运行。`:'');}
 load(result:SyntaxResult,layout?:Record<string,{x:number;y:number;collapsed?:boolean;state?:any}>,documentId='main',forceLayout=false){if(!result.ok)return;const state=programState(result,serialized);this.annotate(state);this.updating=true;Blockly.Events.disable();const old=forceLayout?(layout??{}):this.documentId===documentId?this.layout():(layout??{});this.documentId=documentId;this.lastSource=result.source;try{this.workspace.clear();const root=Blockly.serialization.blocks.append(state,this.workspace) as Blockly.BlockSvg;const pos=root.getRelativeToSurfaceXY();root.moveBy((old.program?.x??20)-pos.x,(old.program?.y??20)-pos.y);if(old.program?.collapsed)root.setCollapsed(true);for(const [id,entry]of Object.entries(old)){if(id==='program'||!entry.state)continue;Blockly.serialization.blocks.append(entry.state,this.workspace);}if(!this.loaded){this.workspace.scroll(0,0);this.loaded=true;}}finally{Blockly.Events.enable();this.updating=false;}this.warnDetached();}
 complete(){const root=this.root();return !!root&&root.getDescendants(false).every(b=>{if(b.type!=='prefix_node')return true;const node=b as unknown as PrefixBlock;return compactPlan(node.shape).rows.every(row=>!row.slot||at(node.shape,row.slot.slice(0,-1)).kind==='list'||!!node.getInputTargetBlock('slot_'+pathKey(row.slot)));});}
 source(){const root=this.root();return root?programSource(root,readStatement):'Prefix\n';}
 bindSpans(result:SyntaxResult){const bySpan=new Map<string,{id:string;kind:string}>();const visit=(nodes:any[])=>{for(const n of nodes){bySpan.set(n.start+':'+n.end,n);visit(n.children);}};visit(result.nodes??[]);for(const b of this.workspace.getAllBlocks(false)){const p=b as PrefixBlock;if(!p.shape)continue;if(p.emitted){p.shape.start=p.emitted.start;p.shape.end=p.emitted.end;}const n=bySpan.get(p.shape.start+':'+p.shape.end);if(n){p.shape.id=n.id;}}}

 layout():Record<string,{x:number;y:number;collapsed?:boolean;state?:any}>{return Object.fromEntries(this.workspace.getTopBlocks(false).map(b=>[b.type==='prefix_program'?'program':b.id,{...(b as Blockly.BlockSvg).getRelativeToSurfaceXY(),collapsed:b.isCollapsed(),...(b.type==='prefix_program'?{}:{state:Blockly.serialization.blocks.save(b,{addCoordinates:true})})}]));}
 highlight(offset:number){const root=this.root();const all:Blockly.BlockSvg[]=root?.getDescendants(false)??[];const matches=all.filter(b=>{const s=(b as PrefixBlock).shape;return s&&s.start<=offset&&offset<=s.end;}).sort((a,b)=>{const x=(a as PrefixBlock).shape,y=(b as PrefixBlock).shape;return x.end-x.start-(y.end-y.start);});this.workspace.highlightBlock(matches[0]?.id??null);}
 resize(){Blockly.svgResize(this.workspace);}
}

