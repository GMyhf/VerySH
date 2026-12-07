import * as Blockly from 'blockly';
import * as Zh from 'blockly/msg/zh-hans';
Blockly.setLocale(Zh as unknown as Record<string,string>);
import type {Shape,SyntaxResult} from './model';
import {documentShape,render} from './model';
import operators from '../../syntax/operators.json';
type PrefixBlock=Blockly.BlockSvg & {shape:Shape;rebuild:()=>void;mutate:(add:boolean)=>void;saveExtraState:()=>any;loadExtraState:(s:Shape)=>void};
const extra=(s:Shape)=>({...s,children:[]});
function serialized(s:Shape):any{return {type:'prefix_node',extraState:extra(s),fields:s.children.length?{}:{literal:s.segments[0]},inputs:Object.fromEntries(s.children.map((c,i)=>['child'+i,{block:serialized(c)}]))};}
Blockly.Blocks['prefix_node']={
 init(this:PrefixBlock){this.shape={id:'',kind:'value',segments:['0'],children:[],start:0,end:0};this.setOutput(true);this.rebuild();},
 saveExtraState(this:PrefixBlock){return extra(this.shape);},
 loadExtraState(this:PrefixBlock,s:Shape){this.shape=extra(s);this.rebuild();},
 mutate(this:PrefixBlock,add:boolean){const old=JSON.stringify(this.saveExtraState());Blockly.Events.setGroup(true);try{const s=this.shape;if(add){if(s.segments.length===1&&(s.kind==='list'||s.kind==='parameters'||s.kind==='indices'))s.segments=s.kind==='indices'?['[ ',' ]']:['( ',' )'];else s.segments.splice(-1,0,s.kind==='program'?'\n':s.kind==='indices'?', ':' ');}else if(s.segments.length>1){s.segments[s.segments.length-2]+=s.segments.pop();}this.rebuild();Blockly.Events.fire(new Blockly.Events.BlockChange(this,'mutation',null,old,JSON.stringify(this.saveExtraState())));}finally{Blockly.Events.setGroup(false);}},
 rebuild(this:PrefixBlock){const connections=this.inputList.filter(i=>i.type===Blockly.inputs.inputTypes.VALUE).map(i=>i.connection?.targetConnection??null);for(const input of [...this.inputList])this.removeInput(input.name);const s=this.shape;this.setInputsInline(operators.includes(s.kind)||['&','$','Member','From','parameters','Call','Do'].includes(s.kind));this.setColour(s.kind==='list'||s.kind==='program'||s.kind==='parameters'?150:s.kind==='string'?30:s.kind==='number'?260:210);const title=this.appendDummyInput('title');if(operators.includes(s.kind)&&s.segments.length===3){const menu=new Blockly.FieldDropdown(operators.map(op=>[op,op]));menu.setValue(s.kind);menu.setValidator(value=>{const old=s.kind;s.segments[0]=value+s.segments[0].slice(old.length);s.kind=value;return value;});title.appendField(menu,'operator');}else title.appendField(s.kind);if(['program','list','parameters','indices'].includes(s.kind))title.appendField(new Blockly.FieldImage('data:image/svg+xml,'+encodeURIComponent('<svg xmlns="http://www.w3.org/2000/svg" width="18" height="18"><text x="3" y="14" fill="white">+</text></svg>'),18,18,'增加列表项',()=>this.mutate(true)));
 if(s.segments.length===1){const multiline=s.literalEncoded??s.segments[0].includes('\n');s.literalEncoded=multiline;this.appendDummyInput('literal').appendField(new Blockly.FieldTextInput(multiline?JSON.stringify(s.segments[0]):s.segments[0]),'literal');this.setTooltip(multiline?'多行片段用 JSON 字符串显示，换行和注释原样保存。':'编辑词元；文字字符串使用 & 前缀。');}
 else{for(let i=0;i<s.segments.length;++i){const label=s.segments[i].trim();if(label&&label!==s.kind&&!label.includes('#'))this.appendDummyInput('gap'+i).appendField(label.length>34?label.slice(0,32)+'…':label);if(i+1<s.segments.length){const input=this.appendValueInput('child'+i).setCheck(null);if(connections[i])input.connection?.connect(connections[i]!);}}this.setTooltip('插槽对应语法树子节点。拖动替换、复制、撤销；右键增删列表项。');}
 if(s.segments.length===1&&!['program','list','parameters','indices'].includes(s.kind))this.removeInput('title');const comments=s.segments.filter(g=>g.includes('#')).join('\n');if(comments)this.setCommentText(comments);
 this.customContextMenu=items=>{items.push({text:'增加列表项 / 子节点',enabled:['program','list','parameters','indices'].includes(s.kind),callback:()=>this.mutate(true)});if(['program','list','parameters','indices'].includes(s.kind)&&s.segments.length>1)items.push({text:'移除最后一个插槽',enabled:true,callback:()=>this.mutate(false)});};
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
 const create=(s:Shape):PrefixBlock=>{const b=this.workspace.newBlock('prefix_node',s.id) as PrefixBlock;b.loadExtraState(s);b.initSvg();s.children.forEach((c,i)=>{const child=create(c);b.getInput('child'+i)?.connection?.connect(child.outputConnection!);});b.render();if(old[s.id]?.collapsed)b.setCollapsed(true);return b;};
 const roots=document.children.map((s,i)=>{this.gaps.set(s.id,document.segments[i]);return create(s);});
 let y=20;roots.forEach((b,i)=>{const s=document.children[i];if(!old[s.id]&&(b.getDescendants(false).length>14||b.getHeightWidth().height>220))b.setCollapsed(true);const position=b.getRelativeToSurfaceXY();b.moveBy((old[s.id]?.x??20)-position.x,(old[s.id]?.y??y)-position.y);y+=b.getHeightWidth().height+20;});
 if(!this.loaded){this.workspace.scroll(0,0);this.loaded=true;}
 }finally{Blockly.Events.enable();this.updating=false;}}
 source(){const shape=(b:Blockly.Block|null):Shape=>{if(!b)return {id:'empty',kind:'empty',segments:[''],children:[],start:0,end:0};const p=b as PrefixBlock;if(p.shape.segments.length===1){let value=b.getFieldValue('literal')??'';if(p.shape.literalEncoded)try{const decoded=JSON.parse(value);if(typeof decoded==='string')value=decoded;}catch{}p.shape.segments=[value];p.shape.children=[];}else p.shape.children=p.shape.segments.slice(1).map((_,i)=>shape(b.getInputTargetBlock('child'+i)));return p.shape;};const roots=this.workspace.getTopBlocks(true);const program:Shape={id:'document',kind:'document',segments:[...roots.map((b,i)=>this.gaps.get(b.id)||(i?'\n':'')),this.suffix],children:roots.map(shape),start:0,end:0};return render(program);}
 bindSpans(result:SyntaxResult){const bySpan=new Map<string,{id:string;kind:string}>();const visit=(nodes:any[])=>{for(const n of nodes){bySpan.set(n.start+':'+n.end,n);visit(n.children);}};visit(result.nodes??[]);for(const b of this.workspace.getAllBlocks(false)){const p=b as PrefixBlock;if(p.shape.kind==='program')continue;const n=bySpan.get(p.shape.start+':'+p.shape.end);if(n){p.shape.id=n.id;}}}

 layout(){return Object.fromEntries(this.workspace.getAllBlocks(false).map(b=>[(b as PrefixBlock).shape.id,{...b.getRelativeToSurfaceXY(),collapsed:b.isCollapsed()}]));}
 highlight(offset:number){const matches=this.workspace.getAllBlocks(false).filter(b=>{const s=(b as PrefixBlock).shape;return s.start<=offset&&offset<=s.end;}).sort((a,b)=>{const x=(a as PrefixBlock).shape,y=(b as PrefixBlock).shape;return x.end-x.start-(y.end-y.start);});this.workspace.highlightBlock(matches[0]?.id??null);}
 resize(){Blockly.svgResize(this.workspace);}
}

