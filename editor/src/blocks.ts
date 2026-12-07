import * as Blockly from 'blockly/core';
import * as Chinese from 'blockly/msg/zh-hans';
import type {SyntaxResult} from './model';
import {documentShape,render,byteToChar} from './model';
import {symbolChoices,builtinTypes,visible,declarations,issues,type Parser} from './language';
import {genericApplication} from './symbol_edits';
import type {SymbolChoice,SymbolKind,SourceFix} from './symbol_edits';
import {libraryCategories,dependencyPlan,type PaletteEntry} from './library';
import {modal} from './ui';
import catalog from './generated/catalog.json';
import {clone,text,makeTree,hole,listNode,leafNode,expression,slot,accepts,readNode,templateNode,readDocument,walk,locate,detach,place,insertChild,removeChild,type TreeNode,type TreeState,type Slot} from './syntax_tree';
import {blockState,readBlock,nodeData,colour,compactLayout,type AstBlock,type AstWorkspace,type TreeHost} from './blockly_tree';

Blockly.setLocale(Object.fromEntries(Object.entries(Chinese).filter(([,v])=>typeof v==='string')) as Record<string,string>);
type Layout=Record<string,{x:number;y:number;collapsed?:boolean;state?:any}>;
const escape=(s:string)=>s.replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]!));
const types=builtinTypes;
type PreviewBlock=AstBlock&{previewOnly?:boolean};

/** Values keep ordinary output sockets. Near statement sockets the native
 * previewer shows a Do wrapper; dropping inserts that real AST node. */
class PrefixDrag extends Blockly.dragging.BlockDragStrategy {
 private preview?:Blockly.InsertionMarkerPreviewer;
 private proxy?:PreviewBlock;
 private target?:Blockly.RenderedConnection;
 constructor(private node:AstBlock,private owner:Blocks){super(node);}
 override startDrag(event?:PointerEvent){this.owner.dragging=true;this.owner.layoutDrag=true;super.startDrag(event);this.owner.raise(this.node);}
 override drag(location:Blockly.utils.Coordinate){super.drag(location);this.node.bringToFront();this.previewValue();}
 private previewValue(){
  const ws=this.node.workspace as AstWorkspace;
  if(!this.node.outputConnection||!this.node.vsh||!expression(readBlock(this.node)))return;
  const pos=this.node.getRelativeToSurfaceXY(),offset=this.node.outputConnection.getOffsetInBlock(),desc=new Set(this.node.getDescendants(false).map(n=>n.id)),output=this.node.outputConnection;
  let target:Blockly.RenderedConnection|undefined,distance=38;
  for(const block of ws.getAllBlocks(false) as PreviewBlock[]){
   if(block.isInsertionMarker()||block.previewOnly||desc.has(block.id))continue;
   for(const input of block.inputList)if(input.connection?.type===Blockly.ConnectionType.INPUT_VALUE&&ws.connectionChecker.doTypeChecks(output,input.connection)&&Math.hypot(pos.x+offset.x-input.connection.x,pos.y+offset.y-input.connection.y)<38){this.clearPreview();return;}
   const cons=[block.nextConnection,...block.inputList.filter(i=>i.type===Blockly.inputs.inputTypes.STATEMENT).map(i=>i.connection)].filter(Boolean) as Blockly.RenderedConnection[];
   for(const con of cons){const d=Math.hypot(pos.x+16-con.x,pos.y-con.y);if(d<distance){distance=d;target=con;}}
  }
  if(this.target===target)return;this.clearPreview();if(!target)return;
  Blockly.Events.disable();try{
   const wrapper=makeTree({id:'do-preview',kind:'Do',segments:['Do ',''],children:[readBlock(this.node)],start:0,end:0});
   this.proxy=Blockly.serialization.blocks.append(blockState(wrapper,{role:'statement',label:'语句'},false),ws) as PreviewBlock;
   for(const child of this.proxy.getDescendants(false) as PreviewBlock[])child.previewOnly=true;this.proxy.getSvgRoot().style.display='none';
   this.preview=new Blockly.InsertionMarkerPreviewer(this.proxy);this.target=target;
   this.preview.previewConnection(this.proxy.previousConnection,target);
  }finally{Blockly.Events.enable();}
 }
 private clearPreview(){Blockly.Events.disable();try{this.preview?.dispose();this.preview=undefined;this.proxy?.dispose(false);this.proxy=undefined;this.target=undefined;}finally{Blockly.Events.enable();}}
 override endDrag(event?:PointerEvent){const target=this.target;this.clearPreview();super.endDrag(event);if(target&&!this.node.isDeadOrDying()&&!this.node.outputConnection?.isConnected())this.owner.wrapAt(this.node,target);if(!this.node.isDeadOrDying())this.node.bringToFront();this.owner.dragging=false;this.owner.schedule();}
 override revertDrag(){this.clearPreview();super.revertDrag();this.owner.dragging=false;this.owner.layoutDrag=false;this.owner.schedule();}
}

/** The shared AST defines the language; Blockly owns geometry and gestures. */
export class Blocks implements TreeHost {
 onRename=(_start:number,_end:number)=>{};
 setDiagnostics(source:string,diagnostics:{from:number;to:number;message:string;severity:string;nodeId?:string}[]){
  const all=this.workspace.getAllBlocks(false) as AstBlock[],messages=new Map<string,string[]>();
  if(source===this.source()){const nodes:TreeNode[]=[];walk(this.state.root,n=>nodes.push(n));for(const diagnostic of diagnostics){const start=new TextEncoder().encode(source.slice(0,diagnostic.from)).length,end=new TextEncoder().encode(source.slice(0,diagnostic.to)).length;const node=nodes.find(n=>diagnostic.nodeId&&n.id===diagnostic.nodeId)??nodes.filter(n=>n.kind!=='Prefix'&&n.start<=start&&n.end>=end).sort((a,b)=>(a.end-a.start)-(b.end-b.start))[0];if(node){const list=messages.get(node.uid)??[];list.push(diagnostic.message);messages.set(node.uid,list);}}}
  Blockly.Events.disable();try{for(const block of all){const text=messages.get(block.id)?.join('\n')??null;block.setWarningText(text,'analysis');block.getSvgRoot()?.classList.toggle('analysis-error',!!text);}}finally{Blockly.Events.enable();}
 }
 onBreakpoint=(_start:number,_end:number)=>{};
 debugHighlight(start?:number,end?:number,error=false){
  this.host.querySelectorAll('.debug-execution,.debug-exception').forEach(el=>el.classList.remove('debug-execution','debug-exception'));
  if(start===undefined)return;
  const matches:TreeNode[]=[];walk(this.state.root,n=>{if(n.start<=start&&start<n.end&&n.kind!=='Prefix')matches.push(n);});
  matches.sort((a,b)=>Number(!(a.start===start&&a.end===end))-Number(!(b.start===start&&b.end===end))||(a.end-a.start)-(b.end-b.start));
  const block=matches[0]&&this.workspace.getBlockById(matches[0].uid);if(!block)return;let parent=block.getParent();while(parent){parent.setCollapsed(false);parent=parent.getParent();}block.getSvgRoot().classList.add(error?'debug-exception':'debug-execution');this.workspace.centerOnBlock(block.id);
 }
 debugBreakpoints(lines:number[]){const source=this.source();walk(this.state.root,n=>{const block=this.workspace.getBlockById(n.uid);if(!block)return;const line=source.slice(0,byteToChar(source,n.start)).split('\n').length;block.getSvgRoot().classList.toggle('debug-breakpoint',lines.includes(line)&&!['Prefix','list','symbol','string','number','parameters'].includes(n.kind));});}
 updating=false;dragging=false;layoutDrag=false;onChange=(_source:string)=>{};onSelect=(_start:number,_end:number)=>{};onNotice=(_message:string)=>{};onHelp=(_title:string,_body:string)=>{};onLayoutChange=()=>{};canChangeSource=()=>true;symbolContext=()=>({file:'main.verysh',files:new Map<string,string>()});
 readonly workspace:AstWorkspace;
 private canvas=document.createElement('div');private state:TreeState;private documentId='';private lastSource='';private baseline='';private history:string[]=[];private future:string[]=[];private selected=new Set<string>();private closed=new Set<string>();private pending=0;private rendering=false;private front='';private templateKey='';private parameterDocs=new Map<string,{label:string;detail:string}[]>();private clipboard:{source:string;nodes:TreeNode[]}|null=null;
 constructor(private host:HTMLElement,private templates:PaletteEntry[],private parser:(s:string)=>SyntaxResult){
  this.state=readDocument(parser('Prefix\n'));host.classList.add('blockly-editor');this.canvas.className='blockly-canvas';this.canvas.tabIndex=0;this.canvas.setAttribute('aria-label','VerySh 积木画布');host.replaceChildren(this.canvas);
  this.workspace=Blockly.inject(this.canvas,{renderer:'geras',rendererOverrides:{SPACER_DEFAULT_HEIGHT:5,MEDIUM_LARGE_PADDING:6,LARGE_PADDING:8,STATEMENT_INPUT_PADDING_LEFT:16,EMPTY_INLINE_INPUT_PADDING:10,FIELD_BORDER_RECT_X_PADDING:4},media:new URL('blockly/media/',document.baseURI).href,toolbox:{kind:'categoryToolbox',contents:[]},trashcan:true,maxTrashcanContents:32,collapse:true,comments:true,disable:false,sounds:false,move:{scrollbars:true,drag:true,wheel:true},zoom:{controls:true,wheel:true,startScale:.85,maxScale:1.6,minScale:.3,scaleSpeed:1.12},grid:{spacing:24,length:1,colour:'#8192a64d',snap:false},plugins:{connectionChecker:'verysh'}}) as AstWorkspace;
  this.workspace.treeHost=this;this.setTemplates(templates);this.setTheme(document.documentElement.dataset.theme==='light');
  this.workspace.addChangeListener(event=>{
   if(this.rendering||event.workspaceId!==this.workspace.id)return;
   if(event.type===Blockly.Events.SELECTED){const id=(event as Blockly.Events.Selected).newElementId,b=id?this.workspace.getBlockById(id) as AstBlock|null:null;if(b?.vsh){this.clearSelection();this.selected.add(this.identity(b));this.raise(b);const at=locate(this.state,this.identity(b));if(at&&!at.loose)this.onSelect(at.node.start,at.node.end);}return;}
   if(event.type===Blockly.Events.BLOCK_DRAG){if(!(event as Blockly.Events.BlockDrag).isStart)this.schedule();return;}
   if(!event.isUiEvent)this.schedule();
  });
  this.canvas.addEventListener('keydown',event=>{
   if((event.target as Element).closest('input,textarea,[contenteditable=true]'))return;
   const key=event.key.toLowerCase(),mod=event.ctrlKey||event.metaKey;
   if(mod&&['c','x','v'].includes(key)){event.stopImmediatePropagation();return;}
   if(mod&&['a','z','y'].includes(key)){event.preventDefault();event.stopImmediatePropagation();if(key==='a')this.selectAll();else this.undo(key==='y'||event.shiftKey);return;}
   if(['Delete','Backspace'].includes(event.key)){event.preventDefault();event.stopImmediatePropagation();this.deleteSelection();}
   const block=this.current();if(!block)return;
   if(event.key==='F1'){event.preventDefault();event.stopImmediatePropagation();this.help(block);}
   if(event.key==='F2'){event.preventDefault();event.stopImmediatePropagation();if(event.shiftKey)void this.edit(block);else{const node=readBlock(block);this.onRename(node.start,node.end);}}
  },true);
  const copying=(event:ClipboardEvent,cut=false)=>{if((event.target as Element).closest('input,textarea,[contenteditable=true]'))return;const nodes=this.selectedNodes();if(!nodes.length)return;event.preventDefault();event.stopPropagation();const source=nodes.map(text).join('\n');this.clipboard={source,nodes};event.clipboardData?.setData('text/plain',source);if(cut)this.deleteSelection();};
  this.canvas.addEventListener('copy',e=>copying(e));this.canvas.addEventListener('cut',e=>copying(e,true));this.canvas.addEventListener('paste',e=>{if((e.target as Element).closest('input,textarea,[contenteditable=true]'))return;const source=e.clipboardData?.getData('text/plain');if(!source)return;e.preventDefault();e.stopPropagation();try{const nodes=this.clipboard?.source===source?this.clipboard.nodes.map(makeTree):documentShape(this.parser(source)).children.filter(n=>text(n)!=='Prefix').map(makeTree);this.change(()=>{for(const [i,node]of nodes.entries())this.state.loose.push({node,x:100+i*20,y:100+i*45});});}catch(error){this.onNotice('粘贴失败：'+String(error));}});
  this.paint();
 }
 private identity(b:AstBlock){return b.vsh?.implicit?b.getInputTargetBlock('P0')?.id??b.id:b.id;}
 private current(){const b=Blockly.common.getSelected();return b instanceof Blockly.BlockSvg&&b.workspace===this.workspace?b as AstBlock:null;}
 private clearSelection(){for(const b of this.workspace.getAllBlocks(false))b.getSvgRoot()?.classList.remove('verysh-multi-selected');this.selected.clear();}
 selectAll(){document.getSelection()?.removeAllRanges();this.clearSelection();for(const n of [...this.state.root.children,...this.state.loose.map(n=>n.node)]){this.selected.add(n.uid);this.workspace.getBlockById(n.uid)?.getSvgRoot().classList.add('verysh-multi-selected');}this.focus();}
 private selectedNodes(){const ids=new Set(this.selected),current=this.current();if(!ids.size&&current)ids.add(this.identity(current));return [...ids].filter(id=>{let at=locate(this.state,id);if(!at||at.node===this.state.root)return false;while(at.parent){if(ids.has(at.parent.uid))return false;at=locate(this.state,at.parent.uid)!;}return true;}).map(id=>{const at=locate(this.state,id)!,node=clone(at.node);node.originRole=at.context.role;return node;});}
 private deleteSelection(){const nodes=this.selectedNodes();if(!nodes.length)return;Blockly.Events.setGroup(true);try{for(const node of nodes){const block=this.workspace.getBlockById(node.uid) as AstBlock|null,parent=block?.getParent() as AstBlock|null;(parent?.vsh?.implicit?parent:block)?.dispose(true,true);}}finally{Blockly.Events.setGroup(false);}this.clearSelection();this.schedule();}
 private snapshot(){return JSON.stringify({state:this.state,closed:[...this.closed]});}
 private restore(value:string){const saved=JSON.parse(value);this.state=saved.state;this.closed=new Set(saved.closed??[]);this.paint();this.emit();}
 schedule(){if(this.rendering||this.pending)return;this.pending=window.setTimeout(()=>{this.pending=0;if(this.dragging||this.workspace.isDragging())return;this.reconcile();},0);}
 raise(block:AstBlock){this.front=block.id;block.bringToFront();}
 private consumePlaceholders(){
  for(const b of this.workspace.getAllBlocks(false) as AstBlock[]){
   if(b.vsh?.node.kind!=='empty'||!b.previousConnection)continue;
   const at=locate(this.state,b.id);if(!at?.parent||!listNode(at.parent))continue;
   const before=b.previousConnection.targetBlock(),after=b.nextConnection?.targetBlock();
   const oldBefore=at.index?at.parent.children[at.index-1].uid:at.parent.uid,oldAfter=at.parent.children[at.index+1]?.uid;
   if(before&&before.id!==oldBefore&&(before as AstBlock).vsh?.node.kind!=='empty'||after&&after.id!==oldAfter&&(after as AstBlock).vsh?.node.kind!=='empty')b.dispose(true);
  }
 }
 private readWorkspace(){
  const root=this.workspace.getBlockById(this.state.root.uid) as AstBlock|null;if(!root)throw Error('Prefix 根不能删除');
  const xy=root.getRelativeToSurfaceXY();this.state={...this.state,root:readBlock(root),x:xy.x,y:xy.y,loose:[]};this.closed.clear();
  for(const b of this.workspace.getAllBlocks(false) as PreviewBlock[])if(b.vsh&&!b.previewOnly&&!b.isInsertionMarker()&&b.isCollapsed())this.closed.add(b.id);
  for(const b of this.workspace.getTopBlocks(false) as PreviewBlock[])if(b!==root&&b.vsh&&!b.previewOnly&&!b.isInsertionMarker()){
   let current:AstBlock|null=b;while(current){const node=readBlock(current),p=current.getRelativeToSurfaceXY();node.originRole=current.vsh?.context.role;this.state.loose.push({node,x:p.x,y:p.y});current=current.getNextBlock() as AstBlock|null;}
  }
  const nodes=new Map<string,TreeNode>();walk(this.state.root,n=>nodes.set(n.uid,n));for(const item of this.state.loose)walk(item.node,n=>nodes.set(n.uid,n));for(const b of this.workspace.getAllBlocks(false) as AstBlock[])if(b.vsh&&!b.vsh.implicit&&nodes.has(b.id))b.vsh.node=clone(nodes.get(b.id)!);
 }
 private reconcile(){
  const before=this.baseline;try{
   this.consumePlaceholders();const previous=this.state;this.readWorkspace();this.rememberDeleted(previous);let repaint=this.refreshContexts();if(this.source()!==this.lastSource&&!this.canChangeSource())throw Error('请先修复文本语法；游离积木仍可自由整理。');
   if(this.addDependencies())repaint=true;const next=this.snapshot(),content=(state:TreeState)=>JSON.stringify({source:render(clone(state.root)),loose:state.loose.map(n=>text(n.node)),trash:(state.trash??[]).map(n=>n.uid)}),record=this.layoutDrag||content(previous)!==content(this.state);this.layoutDrag=false;if(next===before)return;
   if(before&&record){this.history.push(before);if(this.history.length>100)this.history.shift();this.future=[];}
   if(repaint)this.paint();this.emit();
  }catch(error){if(before){const saved=JSON.parse(before);this.state=saved.state;this.closed=new Set(saved.closed??[]);this.paint();}this.onNotice(String(error));}
 }
 private rememberDeleted(previous:TreeState){
  const ids=new Set<string>();walk(this.state.root,n=>ids.add(n.uid));for(const item of this.state.loose)walk(item.node,n=>ids.add(n.uid));
  const removed:TreeNode[]=[];const scan=(node:TreeNode,parent:TreeNode|null)=>{if(!ids.has(node.uid)&&parent&&ids.has(parent.uid))removed.push(clone(node));};
  walk(previous.root,scan);for(const item of previous.loose){if(!ids.has(item.node.uid))removed.push(clone(item.node));else walk(item.node,scan);}
  this.state.trash=[...removed,...(previous.trash??[])].slice(0,24);
 }
 private refreshContexts(){let rebuild=false;const update=(n:TreeNode,_p:TreeNode|null,_i:number,s:Slot)=>{const b=this.workspace.getBlockById(n.uid) as AstBlock|null;if(!b?.vsh)return;if((b.getParent() as AstBlock|null)?.vsh?.implicit)s={role:'expression',label:'表达式'};const data=nodeData(n,s);if(data.sequence!==b.vsh.sequence)rebuild=true;else {b.vsh.context=s;b.setColour(colour(n,s));compactLayout(b);}this.decorate(b);};walk(this.state.root,update);for(const item of this.state.loose)walk(item.node,update,{role:item.node.originRole??'any',label:'游离节点'});return rebuild;}
 private change(action:()=>void){const before=this.snapshot();try{action();if(this.source()!==this.lastSource&&!this.canChangeSource())throw Error('请先修复文本语法；游离积木仍可自由整理。');this.addDependencies();if(this.snapshot()===before)return;this.history.push(before);this.future=[];this.paint();this.emit();}catch(error){const saved=JSON.parse(before);this.state=saved.state;this.closed=new Set(saved.closed??[]);this.paint();this.onNotice(String(error));}}
 private emit(){const source=this.source();this.baseline=this.snapshot();if(source!==this.lastSource){this.lastSource=source;this.onChange(source);}this.onLayoutChange();this.warnDetached();}
 source(){return render(this.state.root);}
 complete(){let complete=true;walk(this.state.root,(n,parent,_i,s)=>{if(['empty','invalid'].includes(n.kind)||parent&&!accepts(s,n))complete=false;if(listNode(n)&&s.role==='params'&&n.children.length%2)complete=false;});return complete;}
 root(){return this.state.root;}
 focus(){this.canvas.focus({preventScroll:true});}
 nodeCount(){let n=0;walk(this.state.root,()=>n++);for(const item of this.state.loose)walk(item.node,()=>n++);return n;}
 prepareFile(id:string,force=false){if(!force&&id===this.documentId)return;this.documentId='';this.state=readDocument(this.parser('Prefix\n'));this.lastSource='';this.history=[];this.future=[];this.clearSelection();this.closed.clear();this.paint();this.warnDetached();}
 setTheme(light:boolean){this.workspace.setTheme(Blockly.Theme.defineTheme('verysh-'+(light?'light':'dark'),{name:'verysh',base:Blockly.Themes.Classic,fontStyle:{family:'Consolas, Microsoft YaHei, monospace',size:12},componentStyles:{workspaceBackgroundColour:light?'#f8fafc':'#182330',toolboxBackgroundColour:light?'#eef2f7':'#1e2b39',toolboxForegroundColour:light?'#344154':'#c5d1e0',flyoutBackgroundColour:light?'#e2e9f2':'#253548',flyoutForegroundColour:light?'#344154':'#d6e2ef',flyoutOpacity:1,scrollbarColour:light?'#8e9eb2':'#637a96',scrollbarOpacity:.55,insertionMarkerColour:light?'#078b80':'#58d7c4',insertionMarkerOpacity:.55}}));}
 setTemplates(templates:PaletteEntry[],query=''){
  this.templates=templates;const key=query+'\n'+templates.map(t=>t.category+'\t'+t.label+'\t'+t.source).join('\n');if(key===this.templateKey)return;this.templateKey=key;
  const extra:PaletteEntry[]=[...types.map(source=>({label:source,source,category:'数据 / 类型'})),{label:'标识符',source:'Value',category:'数据 / 叶子'},{label:'数字',source:'0',category:'数据 / 叶子'},{label:'空列表',source:'()',category:'数据 / 列表'}];
  const quote:PaletteEntry={label:'引号内文本（接入 &）',source:'""',category:'数据 / 字符串',help:'这是 & 字符串常量的文本子节点，可单独编辑或替换。要创建完整字符串，请拖入本目录的 & 字符串常量积木；引号文本只能接入 & 的文本槽。'};
  const filtered=[...extra,...templates,quote].filter(t=>t.source.trim()!=='Prefix'&&(!query||(t.label+' '+t.source+' '+t.category+' '+t.help).toLowerCase().includes(query.toLowerCase())));
  const leaf=(entry:PaletteEntry)=>{try{return {kind:'block',...blockState(this.entryNode(entry),undefined,false)};}catch{return null;}};
  const toolbox={kind:'categoryToolbox',contents:libraryCategories(filtered,leaf)};if(!toolbox.contents.length)toolbox.contents.push({kind:'category',name:'无匹配结果',colour:'#548fa0',contents:[]});this.workspace.updateToolbox(toolbox);const flyout=this.workspace.getFlyout();if(flyout)(flyout.getWorkspace() as AstWorkspace).treeHost=this;
 }
 private entryNode(entry:PaletteEntry){let node:TreeNode;if(entry.source.trim()==='()')node=readNode('()',{role:'args',label:'列表'},this.parser);else if(entry.source.trim().startsWith('"'))node=readNode(entry.source,{role:'string',label:'字符串文本'},this.parser);else node=templateNode(entry.source,this.parser);node.help=entry.help;node.dependency=entry.dependency;return node;}
 insert(entry:string|PaletteEntry){const item=typeof entry==='string'?{label:entry,source:entry}:entry,current=this.current();this.change(()=>{const node=this.entryNode(item),at=current&&locate(this.state,this.identity(current));if(at&&listNode(at.node))place(this.state,node,at.node,at.node.children.length,slot(at.node,at.node.children.length,at.context.role),true);else if(at?.parent&&accepts(at.context,node))place(this.state,node,at.parent,at.index,at.context);else if(accepts({role:'statement',label:'语句'},node))place(this.state,node,this.state.root,this.state.root.children.length,{role:'statement',label:'语句'},true);else this.state.loose.push({node,x:60,y:60});});}
 private dependencySource(){const source=this.source();if(this.parser(source).ok)return source;const fragments=this.state.root.children.map(text).filter(s=>this.parser('Prefix\n'+s).ok),names=new Set<string>();walk(this.state.root,n=>{if(['Var','Def','Class','Struct','Field'].includes(n.kind)){const child=n.children[['Class','Struct'].includes(n.kind)?0:1];if(!child)return;const name=text(child);if(/^[\p{L}_][\p{L}\p{N}_]*$/u.test(name))names.add(name);}});return 'Prefix\n'+fragments.join('\n')+'\n'+[...names].map(name=>'Var Any '+name+' Null').join('\n');}
 private addDependencies(){let changed=false;const pending:TreeNode[]=[];walk(this.state.root,n=>{if(n.dependency)pending.push(n);});for(const n of pending){changed=true;const dep=n.dependency!,plan=dependencyPlan(this.dependencySource(),dep,this.parser);if(dep.alias&&plan.alias!==dep.alias)walk(n,c=>{if(c.kind==='From'&&text(c.children[0])===dep.alias)c.children[0].segments=[plan.alias];});n.dependency=undefined;if(plan.source){insertChild(this.state.root,0,makeTree(documentShape(this.parser(plan.source)).children[0]),'body');changed=true;}}return changed;}
 undo(redo=false){const from=redo?this.future:this.history,to=redo?this.history:this.future,value=from.pop();if(!value)return;to.push(this.snapshot());this.restore(value);}
 fit(){this.workspace.zoomToFit();}
 resize(){Blockly.svgResize(this.workspace);}
 warnDetached(){this.onNotice([this.state.loose.length?`${this.state.loose.length} 个游离节点不参与运行；拖入连接口或右键接入 Prefix。`:'',!this.complete()?'有待补全的节点，暂不能运行。':''].filter(Boolean).join(' '));}
 layout():Layout{return {program:{x:this.state.x,y:this.state.y,collapsed:this.closed.has(this.state.root.uid),state:{format:7,compact:this.state.compact,trash:clone(this.state.trash??[]),...(!this.complete()?{source:this.source(),draftRoot:clone(this.state.root)}:{}),closed:[...this.closed],collapsed:[...this.closed].map(id=>locate(this.state,id)?.node.id).filter(Boolean),scale:this.workspace.scale,scroll:[this.workspace.scrollX,this.workspace.scrollY]}},...Object.fromEntries(this.state.loose.map(item=>[item.node.uid,{x:item.x,y:item.y,state:{format:7,node:clone(item.node)}}]))};}
 load(result:SyntaxResult,layout?:Layout,documentId='main',force=false){
  if(!result.ok)return;if(!force&&this.documentId===documentId&&this.lastSource===result.source)return;const same=this.documentId===documentId,old=force?(layout??{}):same?this.layout():(layout??{}),next=readDocument(result);
  if(old.program?.state?.draftRoot&&old.program.state.source===result.source)next.root=clone(old.program.state.draftRoot);
  next.x=old.program?.x??24;next.y=old.program?.y??28;next.compact=true;
  for(const [id,entry]of Object.entries(old)){if(id==='program'||!entry.state)continue;const v=entry.state;let node:TreeNode|undefined;if([5,6,7].includes(v.format)&&v.node)node=clone(v.node);else if(v.extraState?.shape){node=makeTree(v.extraState.shape);if(v.extraState.statementFrame){const f=v.extraState.statementFrame,wrapper=makeTree({id:f.id,kind:'Do',segments:f.segments,children:[],start:0,end:0});wrapper.children=[node];node=wrapper;}node.help=v.extraState.help;node.dependency=v.extraState.dependency;}if(node)next.loose.push({node,x:entry.x,y:entry.y});}
  next.trash=(old.program?.state?.trash??[]).map(makeTree);this.closed=new Set(old.program?.state?.closed??[]);if(old.program?.collapsed)this.closed.add(next.root.uid);const collapsed=new Set(old.program?.state?.collapsed??[]);walk(next.root,n=>{if(collapsed.has(n.id))this.closed.add(n.uid);});
  this.state=next;this.documentId=documentId;this.lastSource=result.source;this.history=[];this.future=[];this.paint();const saved=old.program?.state;if(saved?.scale)this.workspace.setScale(saved.scale);if(saved?.scroll)this.workspace.scroll(...saved.scroll as [number,number]);this.warnDetached();
 }
 loadDraft(source:string,layout:Layout|undefined,id:string){const draft=layout?.program?.state;if(!draft?.draftRoot||draft.source!==source)return false;this.load(this.parser('Prefix\n'),layout,id,true);this.state.root=clone(draft.draftRoot);this.lastSource=source;this.paint();this.warnDetached();return true;}
 bindSpans(_result:SyntaxResult){this.source();}
 highlight(offset:number){const found:TreeNode[]=[];walk(this.state.root,n=>{if(n.start<=offset&&offset<=n.end)found.push(n);});found.sort((a,b)=>(a.end-a.start)-(b.end-b.start));this.host.querySelector('.text-linked')?.classList.remove('text-linked');if(found[0])this.workspace.getBlockById(found[0].uid)?.getSvgRoot().classList.add('text-linked');}
 private paint(){this.rendering=true;Blockly.Events.disable();try{this.workspace.clear();const root=Blockly.serialization.blocks.append({...blockState(this.state.root,{role:'body',label:'文件'}),x:this.state.x,y:this.state.y},this.workspace) as AstBlock;root.setDeletable(false);for(const item of this.state.loose)Blockly.serialization.blocks.append({...blockState(item.node),x:item.x,y:item.y},this.workspace);for(const b of this.workspace.getAllBlocks(false) as AstBlock[]){b.setCollapsed(this.closed.has(b.id));compactLayout(b);this.decorate(b);}this.workspace.getBlockById(this.front)?.bringToFront();this.source();this.baseline=this.snapshot();}finally{Blockly.Events.enable();this.rendering=false;}this.resize();}
 decorate(block:AstBlock){if(!block.vsh)return;const el=block.getSvgRoot?.();if(el){el.dataset.kind=block.vsh.node.kind;el.dataset.uid=block.id;el.dataset.role=block.vsh.context.binding??block.vsh.context.role;}if(block.workspace===this.workspace&&!block.isInsertionMarker())block.setDragStrategy(new PrefixDrag(block,this));}
 private choiceLocation(block:AstBlock){
  let at=locate(this.state,this.identity(block));if(!at)return;
  let kind:SymbolKind='variable',declaration=false,selector:string|undefined;
  const parent=at.parent,context=at.context,parentAt=parent?locate(this.state,parent.uid):undefined;
  if(context.role==='type'||context.binding==='type'){kind='type';declaration=context.role==='name'&&parent?.kind!=='Type';}
  else if(context.binding==='module'||parent?.kind==='From'&&parentAt?.context.binding==='module'){kind='module';selector=parent?.kind==='From'&&at.index===1?text(parent.children[0]):undefined;}
  else if(context.role==='selector'||context.binding==='function'||parent?.kind==='Member'&&parentAt?.context.role==='selector'){kind='function';declaration=parent?.kind==='Def';}
  else declaration=context.role==='name';
  if((kind==='function'||kind==='type')&&!declaration&&parent?.kind==='From'&&at.index===1){selector=text(parent.children[0]);at=parentAt!;}
  if(kind==='function'&&parent?.kind==='Member'&&parentAt?.context.role==='selector')at=parentAt;
  return {at,kind,declaration,selector};
 }
 choices(block:AstBlock){const info=this.choiceLocation(block);if(!info)return [];const {file,files}=this.symbolContext(),source=this.source();return symbolChoices(source,file,byteToChar(source,info.at.node.start),files,this.parser,info.kind,{selector:info.selector,declaration:info.declaration,entries:this.templates});}
 selectChoice(block:AstBlock,choice:SymbolChoice){const info=this.choiceLocation(block);if(!info)return;this.change(()=>{const at=info.at,value=!info.declaration&&at.parent?.kind!=='Type'?genericApplication(choice.value,choice.genericParameters):choice.value,next=readNode(value,at.context,this.parser);next.help=choice.help;next.dependency=info.declaration?undefined:choice.dependency;if(at.parent){at.parent.children[at.index]=next;if(at.parent.kind==='Call'){at.parent.help=choice.help;const args=at.parent.children.at(-1)!;while(listNode(args)&&args.children.length<(choice.arity??0))insertChild(args,args.children.length,hole(),'args');}}else{const item=this.state.loose.find(n=>n.node.uid===at.node.uid);if(item)item.node=next;}this.front=next.uid;});}
 choiceHelp(choice:SymbolChoice){this.onHelp(choice.label+' 帮助',choice.help||choice.detail);}
 private applyFix(fix:SourceFix){if(fix.file&&fix.file!==this.symbolContext().file||this.source()!==fix.expected){this.onNotice('内容已变化，请重新打开修复菜单。');return;}this.change(()=>{this.state.root=readDocument(this.parser(fix.source)).root;});}
 validateLeaf(block:AstBlock,value:string){try{const context=block.vsh!.context,node=readNode(value,context.role==='any'?{role:block.vsh!.node.kind==='string'?'string':'expression',label:context.label}:context,this.parser);if(!leafNode(node)||node.kind!==block.vsh!.node.kind){setTimeout(()=>this.replace(block,node),0);return null;}return text(node);}catch{return null;}}
 private replace(block:AstBlock,next:TreeNode){this.change(()=>{const at=locate(this.state,this.identity(block));if(!at)return;next.help=at.node.help;next.dependency=at.node.dependency;if(at.parent)at.parent.children[at.index]=next;else {const loose=this.state.loose.find(n=>n.node.uid===block.id);if(loose)loose.node=next;}});}
 resizeList(block:AstBlock,delta:number){this.change(()=>{const at=locate(this.state,this.identity(block));if(!at||!listNode(at.node))return;const node=at.node;if(delta>0)insertChild(node,node.children.length,hole(),at.context.role);else if(node.children.length){const removed=removeChild(node,node.children.length-1);if(removed.kind!=='empty'){removed.originRole=slot(node,node.children.length,at.context.role).role;const p=block.getRelativeToSurfaceXY();this.state.loose.push({node:removed,x:p.x+block.width+50,y:p.y+30});}}});}
 wrapAt(block:AstBlock,target:Blockly.RenderedConnection){const node=readBlock(block);if(!expression(node))return;const wrapper=makeTree({id:'do',kind:'Do',segments:['Do ',''],children:[hole()],start:0,end:0});const b=Blockly.serialization.blocks.append(blockState(wrapper,{role:'statement',label:'语句'}),this.workspace,{recordUndo:true}) as AstBlock;b.getInput('P0')!.connection!.connect(block.outputConnection);target.connect(b.previousConnection);b.bringToFront();}
 inputNote(block:AstBlock,index:number){
  if(!block.vsh||!listNode(block.vsh.node)||block.vsh.context.role!=='args')return;
  const call=block.getParent() as AstBlock|null;if(call?.vsh?.node.kind!=='Call')return;
  const doc=this.documentation(readBlock(call));if(!doc)return;
  let notes=this.parameterDocs.get(doc);if(!notes){notes=[];for(const row of doc.matchAll(/^\| ([^|]+) \| ([^|]+) \| (是|否) \| ([^|]+) \| ([^|]+) \|/gm))notes.push({label:row[1].trim(),detail:row[1].trim()+'\n类型：'+row[2].trim()+' · 必填：'+row[3]+'\n默认值：'+row[4].trim()+'\n'+row[5].trim()});this.parameterDocs.set(doc,notes);}
  return notes[index];
 }
 private documentation(node:TreeNode){const key=(s:string)=>s.replace(/^Do\s+/,'').split('(')[0].replace(/\s+/g,' ').trim();return node.help||this.templates.find(t=>t.help&&key(t.source)===key(text(node)))?.help;}
 tooltip(block:AstBlock){if(!block.vsh)return '';const n=readBlock(block),docs=this.documentation(n)||(catalog.syntaxDocumentation as Record<string,string>)[n.kind];return block.vsh.context.label+'\n'+(docs??text(n));}
 private help(block:AstBlock){const n=readBlock(block),topics=catalog.syntaxDocumentation as Record<string,string>,kind=n.kind==='symbol'?text(n):n.kind==='parameters'?'list':n.kind;let body=this.documentation(n)||topics[kind];if(!body){let p=block.getParent() as AstBlock|null;while(p){if(p.vsh?.node.kind==='Call'){body=this.documentation(readBlock(p))??'';break;}p=p.getParent() as AstBlock|null;}}this.onHelp(kind+' 帮助',body||catalog.languageDocumentation);}
 private async edit(block:AstBlock){const at=locate(this.state,this.identity(block));if(!at||at.node===this.state.root)return;let node:TreeNode|undefined;const data=await modal('替换'+at.context.label,`<textarea class="ast-source-editor" name="source" aria-label="前缀源码" autofocus>${escape(text(at.node))}</textarea>`,'替换',async data=>{try{node=at.node.kind==='Pair'?templateNode(String(data.get('source')??''),this.parser):readNode(String(data.get('source')??''),at.context,this.parser);}catch(error){return String(error);}});if(data&&node)this.replace(block,node);}
 context(block:AstBlock,options:(Blockly.ContextMenuRegistry.LegacyContextMenuOption|Blockly.ContextMenuRegistry.ContextMenuOption)[]){const root=block.vsh?.node.kind==='Prefix',action=(text:string,callback:()=>void,enabled=true)=>options.push({text,enabled,callback});const source=this.source(),{file,files}=this.symbolContext(),at=locate(this.state,this.identity(block));if(at){const from=byteToChar(source,at.node.start),to=byteToChar(source,at.node.end);for(const fix of issues(source,file,files,this.parser).filter(d=>d.from>=from&&d.to<=to).flatMap(d=>d.fixes??[]).slice(0,5))action('修复：'+fix.label,()=>this.applyFix(fix));}action('查看函数 / 语法帮助',()=>this.help(block));if(at&&!at.loose&&!root)action('重命名符号… F2',()=>this.onRename(at.node.start,at.node.end));if(at&&!at.loose&&!root)action('切换此行断点',()=>this.onBreakpoint(at.node.start,at.node.end));if(!root)action('编辑 / 替换整个节点…',()=>void this.edit(block));if(block.vsh&&listNode(block.vsh.node)){action('＋ 增加末尾槽位',()=>this.resizeList(block,1));action('− 减少末尾槽位（子树保留为游离积木）',()=>this.resizeList(block,-1),!!block.vsh.node.children.length);}
  if(root)action('恢复最近删除的子树',()=>this.change(()=>{const node=this.state.trash?.shift();if(node)this.state.loose.push({node:makeTree(node),x:300,y:80});}),!!this.state.trash?.length);
  if(!root&&!block.isInFlyout){const node=readBlock(block);if(accepts({role:'statement',label:'语句'},node))action('接入 Prefix 末尾',()=>this.change(()=>{const n=detach(this.state,this.identity(block));place(this.state,n,this.state.root,this.state.root.children.length,{role:'statement',label:'语句'},true);}));action('移出为游离积木',()=>{block.unplug(true);block.moveBy(50,25);block.bringToFront();this.schedule();},!!block.getParent());}
 }
}
