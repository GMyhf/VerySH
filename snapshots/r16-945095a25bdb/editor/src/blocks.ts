import * as Blockly from 'blockly';
import * as Zh from 'blockly/msg/zh-hans';
Blockly.setLocale(Zh as unknown as Record<string,string>);
import type {Shape,SyntaxResult} from './model';
import {documentShape,render} from './model';
import operators from '../../syntax/operators.json';
import {compactPlan,at,pathKey,text,clone,editField,changeList,type Path} from './compact';
type PrefixBlock=Blockly.BlockSvg & {shape:Shape;statement:boolean;rebuild:()=>void;mutate:(path:Path,add:boolean,parameters:boolean,body:boolean)=>void;saveExtraState:()=>any;loadExtraState:(s:any)=>void};
export function readShape(b:PrefixBlock):Shape {
 const plan=compactPlan(b.shape);
 for(const row of plan.rows){for(const p of row.parts){if(p.kind==='field'){const value=b.getFieldValue('field_'+pathKey(p.path));if(value!==null)editField(b.shape,p.path,value);}if(p.kind==='operator'){const n=at(b.shape,p.path),value=b.getFieldValue('op_'+pathKey(p.path));if(value&&value!==n.kind){n.segments[0]=value+n.segments[0].slice(n.kind.length);n.kind=value;}}}
 if(row.slot){const child=b.getInputTargetBlock('slot_'+pathKey(row.slot)) as PrefixBlock|null;const parent=at(b.shape,row.slot.slice(0,-1));parent.children[row.slot.at(-1)!]=child?readShape(child):{id:'empty',kind:'empty',segments:[''],children:[],start:0,end:0};}}
 return b.shape;
}
export function serialized(s:Shape,ids=false,statement=false):any {return {type:'prefix_node',...(ids?{id:s.id}:{}),extraState:{shape:clone(s),statement},inputs:Object.fromEntries(compactPlan(s).rows.filter(r=>r.slot).map(r=>['slot_'+pathKey(r.slot!),{block:serialized(at(s,r.slot!),ids,r.statement)}]))};}
const buttonImage=(symbol:string)=>'data:image/svg+xml,'+encodeURIComponent(`<svg xmlns="http://www.w3.org/2000/svg" width="16" height="16"><text x="3" y="13" fill="white" font-size="16">${symbol}</text></svg>`);
Blockly.Blocks['prefix_node']={
 init(this:PrefixBlock){this.shape={id:'',kind:'number',segments:['0'],children:[],start:0,end:0};this.setOutput(true);this.rebuild();},
 saveExtraState(this:PrefixBlock){return {shape:clone(readShape(this)),statement:this.statement};},
 loadExtraState(this:PrefixBlock,s:{shape:Shape;statement?:boolean}){this.shape=clone(s.shape);this.statement=!!s.statement;this.setOutput(!this.statement);this.setPreviousStatement(this.statement);this.rebuild();},
 mutate(this:PrefixBlock,path:Path,add:boolean,parameters:boolean,body:boolean){const previous=JSON.stringify(this.saveExtraState());const group=Blockly.Events.getGroup();Blockly.Events.setGroup(group||true);try{changeList(this.shape,path,add,parameters,body);const next=clone(this.shape);this.rebuild();Blockly.Events.fire(new Blockly.Events.BlockChange(this,'mutation',null,previous,JSON.stringify({shape:next,statement:this.statement})));for(const row of compactPlan(next).rows){if(!row.slot)continue;const input=this.getInput('slot_'+pathKey(row.slot));if(input?.connection&&!input.connection.targetBlock()){const child=Blockly.serialization.blocks.append(serialized(at(next,row.slot),false,row.statement),this.workspace,{recordUndo:true});input.connection.connect(row.statement?child.previousConnection!:child.outputConnection!);}}}finally{Blockly.Events.setGroup(group||false);}},
 rebuild(this:PrefixBlock){const connections=new Map(this.inputList.filter(i=>i.connection).map(i=>[i.name,i.connection!.targetConnection]));for(const input of [...this.inputList])this.removeInput(input.name);
 const s=this.shape,plan=compactPlan(s);this.setInputsInline(!plan.body);this.setColour(['Def','Lambda','Class','Struct'].includes(s.kind)?270:['If','For','While','Try','ForEach'].includes(s.kind)?195:['Var','Assign','Field'].includes(s.kind)?210:['Call','Do','Import'].includes(s.kind)?165:operators.includes(s.kind)?230:40);
 plan.rows.forEach((row,index)=>{const name=row.slot?'slot_'+pathKey(row.slot):'row_'+index;const input=row.slot?(row.statement?this.appendStatementInput(name):this.appendValueInput(name)).setCheck(null):this.appendDummyInput(name);
 for(const p of row.parts){if(p.kind==='label')input.appendField(p.text);else if(p.kind==='field'){input.appendField(new Blockly.FieldTextInput(text(at(s,p.path))),'field_'+pathKey(p.path));}else if(p.kind==='operator'){const menu=new Blockly.FieldDropdown(operators.map(op=>[op,op]));menu.setValue(at(s,p.path).kind);input.appendField(menu,'op_'+pathKey(p.path));}else{input.appendField(new Blockly.FieldImage(buttonImage('+'),16,16,p.parameters?'增加参数':'增加列表项',()=>this.mutate(p.path,true,p.parameters,p.body)));input.appendField(new Blockly.FieldImage(buttonImage('−'),16,16,p.parameters?'删除末尾参数':'删除末尾列表项',()=>this.mutate(p.path,false,p.parameters,p.body)));}}
 const connection=connections.get(name);if(input.connection&&connection)input.connection.connect(connection);
 });
 for(const [name,connection]of connections)if(connection&&!this.getInput(name))connection.getSourceBlock().dispose(false);
 this.setTooltip('直接编辑类型、名称和参数。复杂表达式可嵌套；＋／− 添加或移除参数、正文项。内容与 VerySh 文本双向同步。');
 const comments=s.segments.filter(g=>g.includes('#')).join('\n');if(comments)this.setCommentText(comments);
 }
};
export class Blocks {
 workspace:Blockly.WorkspaceSvg;updating=false;onChange=(_source:string)=>{};onSelect=(_start:number,_end:number)=>{};
 constructor(host:HTMLElement,templates:{label:string;source:string;category?:string}[],parser:(s:string)=>SyntaxResult){
 this.parser=parser;this.templates=templates;
 this.workspace=Blockly.inject(host,{toolbox:{kind:'categoryToolbox',contents:[]},media:new URL('blockly/media/',document.baseURI).href,sounds:false,readOnly:false,trashcan:true,collapse:true,zoom:{controls:true,wheel:true,startScale:0.85,minScale:0.25,maxScale:2},move:{scrollbars:true,drag:true,wheel:true},grid:{spacing:24,length:1,colour:'#667085',snap:true}});
 this.setTemplates(templates);this.setTheme(document.documentElement.dataset.theme==='light');
 let pending=0;
 this.workspace.addChangeListener(e=>{if(this.updating)return;if(e.type===Blockly.Events.SELECTED){const b=this.workspace.getBlockById((e as Blockly.Events.Selected).newElementId??'') as PrefixBlock|null;if(b?.shape)this.onSelect(b.shape.start,b.shape.end);return;}if(e.isUiEvent)return;clearTimeout(pending);pending=window.setTimeout(()=>{if(!this.updating)this.onChange(this.source());},70);});
 }
 private gaps=new Map<string,string>();private suffix='';private loaded=false;
 private parser:(s:string)=>SyntaxResult;private templates:{label:string;source:string;category?:string}[];
 setTemplates(templates:{label:string;source:string;category?:string}[],query=''){
 this.templates=templates;const filtered=templates.filter(t=>!query||(t.label+' '+t.source+' '+t.category).toLowerCase().includes(query.toLowerCase()));
 const categories=[...new Set(filtered.map(t=>t.category??'数据'))];
 this.workspace.updateToolbox({kind:'categoryToolbox',contents:categories.map((name,index)=>{const key='CAT_'+index;this.workspace.registerToolboxCategoryCallback(key,()=>filtered.filter(t=>(t.category??'数据')===name).flatMap(t=>{const r=this.parser(t.source);if(!r.ok)return [];const root=documentShape(r);return [{kind:'label',text:t.label},{kind:'block',...serialized(root.children[0]??root)}];}));return {kind:'category',name,custom:key};})});
 }
 setTheme(light:boolean){this.workspace.setTheme(Blockly.Theme.defineTheme(light?'verysh-light':'verysh-dark',{name:light?'verysh-light':'verysh-dark',base:Blockly.Themes.Classic,componentStyles:{workspaceBackgroundColour:light?'#f5f7fa':'#141b24',toolboxBackgroundColour:light?'#eef1f5':'#1b2430',toolboxForegroundColour:light?'#28384a':'#d8e2f0',flyoutBackgroundColour:light?'#e5eaf0':'#202c39',flyoutForegroundColour:light?'#243348':'#d8e2f0',flyoutOpacity:1,scrollbarColour:light?'#a5b3c4':'#52657e',insertionMarkerColour:'#42bda8',insertionMarkerOpacity:0.5}}));}
 insert(source:string){const r=this.parser(source);if(!r.ok)throw Error(r.error);Blockly.Events.setGroup(true);try{const root=documentShape(r);let y=Math.max(0,...this.workspace.getTopBlocks(false).map(b=>b.getRelativeToSurfaceXY().y+b.getHeightWidth().height))+24;for(const child of root.children){const b=Blockly.serialization.blocks.append(serialized(child),this.workspace,{recordUndo:true}) as PrefixBlock;const at=b.getRelativeToSurfaceXY();b.moveBy(20-at.x,y-at.y);y+=b.getHeightWidth().height+20;this.workspace.centerOnBlock(b.id);}}finally{Blockly.Events.setGroup(false);}}
 undo(redo=false){this.workspace.undo(redo);}
 fit(){this.workspace.zoomToFit();}
 load(result:SyntaxResult,layout?:Record<string,{x:number;y:number;collapsed?:boolean}>){if(!result.ok)return;this.updating=true;Blockly.Events.disable();const old=layout??this.layout();try{this.workspace.clear();const document=documentShape(result);this.gaps.clear();this.suffix=document.segments.at(-1)??'';
 const create=(s:Shape):PrefixBlock=>{const b=Blockly.serialization.blocks.append(serialized(s,true),this.workspace) as PrefixBlock;if(old[s.id]?.collapsed)b.setCollapsed(true);return b;};
 const roots=document.children.map((s,i)=>{this.gaps.set(s.id,document.segments[i]);return create(s);});
 let y=20;roots.forEach((b,i)=>{const s=document.children[i];const position=b.getRelativeToSurfaceXY();b.moveBy((old[s.id]?.x??20)-position.x,(old[s.id]?.y??y)-position.y);y+=b.getHeightWidth().height+20;});
 if(!this.loaded){this.workspace.scroll(0,0);this.loaded=true;}
 }finally{Blockly.Events.enable();this.updating=false;}}
 source(){const roots=this.workspace.getTopBlocks(true);const program:Shape={id:'document',kind:'document',segments:[...roots.map((b,i)=>this.gaps.get(b.id)||(i?'\n':'')),this.suffix],children:roots.map(b=>readShape(b as PrefixBlock)),start:0,end:0};return render(program);}
 bindSpans(result:SyntaxResult){const bySpan=new Map<string,{id:string;kind:string}>();const visit=(nodes:any[])=>{for(const n of nodes){bySpan.set(n.start+':'+n.end,n);visit(n.children);}};visit(result.nodes??[]);for(const b of this.workspace.getAllBlocks(false)){const p=b as PrefixBlock;if(p.shape.kind==='program')continue;const n=bySpan.get(p.shape.start+':'+p.shape.end);if(n){p.shape.id=n.id;}}}

 layout(){return Object.fromEntries(this.workspace.getAllBlocks(false).map(b=>[(b as PrefixBlock).shape.id,{...b.getRelativeToSurfaceXY(),collapsed:b.isCollapsed()}]));}
 highlight(offset:number){const matches=this.workspace.getAllBlocks(false).filter(b=>{const s=(b as PrefixBlock).shape;return s.start<=offset&&offset<=s.end;}).sort((a,b)=>{const x=(a as PrefixBlock).shape,y=(b as PrefixBlock).shape;return x.end-x.start-(y.end-y.start);});this.workspace.highlightBlock(matches[0]?.id??null);}
 resize(){Blockly.svgResize(this.workspace);}
}

