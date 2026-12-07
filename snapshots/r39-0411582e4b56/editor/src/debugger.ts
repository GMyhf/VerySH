import {StateEffect,StateField,EditorState} from '@codemirror/state';
import {EditorView,Decoration,gutter,GutterMarker,type DecorationSet} from '@codemirror/view';
import {byteToChar} from './model';
import {request} from './backend';
import {icon} from './ui';
import {showHelp} from './help_view';
import debuggerHelp from '../../docs/DEBUGGER.md?raw';

export interface DebugLocation{file:string;line:number;start:number;end:number;source:string}
interface Value{type:string;preview:string;handle?:number;count?:number;truncated?:boolean}
interface Variable{name:string;scope?:number;value:Value;items?:Value[]}
interface Frame{name:string;location:DebugLocation;variables:Variable[]}
interface Snapshot{event:string;epoch:number;reason:string;error:string;location:DebugLocation;frames:Frame[];globals:Variable[]}
export const debugRefresh=StateEffect.define<void>();
export const execution=StateEffect.define<{from:number;to:number;error:boolean}|null>();
const executionField=StateField.define<DecorationSet>({create:()=>Decoration.none,update(value,tr){value=value.map(tr.changes);for(const effect of tr.effects)if(effect.is(execution)){
 value=effect.value?Decoration.set([Decoration.line({class:effect.value.error?'debug-error-line':'debug-current-line'}).range(tr.state.doc.lineAt(effect.value.from).from),Decoration.mark({class:effect.value.error?'debug-error-node':'debug-current-node'}).range(effect.value.from,Math.max(effect.value.from+1,effect.value.to))],true):Decoration.none;
 }return value;},provide:f=>EditorView.decorations.from(f)});
class BreakpointMarker extends GutterMarker{toDOM(){const el=document.createElement('span');el.innerHTML=icon('debug-breakpoint');el.title='点击删除断点';return el;}}
const marker=new BreakpointMarker();
export function debugExtensions(file:()=>string,lines:()=>number[],toggle:(line:number)=>void,busy:()=>boolean){return [executionField,StateField.define({create:()=>0,update:(n,tr)=>n+Number(tr.effects.some(e=>e.is(debugRefresh)))}),gutter({class:'debug-gutter',initialSpacer:()=>marker,lineMarker:(view,line)=>lines().includes(view.state.doc.lineAt(line.from).number)?marker:null,lineMarkerChange:u=>u.transactions.some(t=>t.effects.some(e=>e.is(debugRefresh))),domEventHandlers:{mousedown(view,line,event){if((event as MouseEvent).button!==0)return false;toggle(view.state.doc.lineAt(line.from).number);return true;}}}),EditorState.transactionFilter.of(tr=>busy()&&tr.docChanged?[]:tr)];}
const normalize=(s:string)=>s.replaceAll('\\','/').replace(/^\/\/\?\//,'').toLowerCase();
export class Debugger {
 id=0;busy=false;paused=false;epoch=0;root='';snapshot?:Snapshot;
 private points=new Map<string,number[]>();private waiting=new Map<number,(items:Variable[],total:number)=>void>();private serial=0;
 private toolbar=document.createElement('div');private body=document.createElement('div');private message=document.createElement('div');
 onNavigate=async(_location:DebugLocation,_error:boolean)=>{};onChanged=()=>{};onEnded=()=>{};onError=(e:unknown)=>{};
 constructor(readonly panel:HTMLElement){
  try{this.points=new Map(JSON.parse(localStorage.getItem('verysh-debug-breakpoints-v1')??'[]'));}catch{}
  this.toolbar.className='paneltools debug-controls';this.message.className='debug-message';this.body.className='debug-inspector';
  for(const [op,label,glyph]of [['continue','继续 F5','debug-continue'],['step','单步 F11','debug-step-into'],['pause','暂停','debug-pause'],['stop','停止 Shift+F5','debug-stop']]){const button=document.createElement('button');button.innerHTML=icon(glyph);button.title=label;button.ariaLabel=label;button.dataset.op=op;button.onclick=()=>void this.command(op).catch(this.onError);this.toolbar.append(button);}
  const help=document.createElement('button');help.innerHTML=icon('question');help.title='调试帮助与完整示例';help.ariaLabel=help.title;help.onclick=()=>void showHelp('调试器使用说明',debuggerHelp);this.toolbar.append(help);
  panel.append(this.toolbar,this.message,this.body);this.renderState();
 }
 key(file:string){return normalize(/^(?:[A-Za-z]:|\/)/.test(file)?file:this.root.replace(/[\\/]$/,'')+'/'+file);}
 lines(file:string){return this.points.get(this.key(file))??[];}
 toggle(file:string,line:number){const key=this.key(file),values=new Set(this.points.get(key)??[]);values.has(line)?values.delete(line):values.add(line);this.points.set(key,[...values].sort((a,b)=>a-b));localStorage.setItem('verysh-debug-breakpoints-v1',JSON.stringify([...this.points]));this.onChanged();if(this.busy)void this.send({op:'breakpoints',points:this.breakpoints()}).catch(this.onError);}
 breakpoints(){return [...this.points].filter(([file])=>this.root==='draft'||!file.startsWith('draft/')).flatMap(([file,lines])=>lines.map(line=>({file:file.startsWith('draft/')?file.slice(6):file,line})));}
 async begin(id:number){this.id=id;this.busy=true;this.paused=false;this.snapshot=undefined;this.renderState();this.onChanged();}
 async send(command:Record<string,unknown>){if(!this.id)return;await request('debugCommand',{id:this.id,command});}
 async command(op:string){if(!this.busy)return;if(op==='stop'){await request('stop',{id:this.id});return;}if(['step','continue'].includes(op)&&!this.paused)return;await this.send({op});if(op!=='pause'){this.paused=false;this.waiting.clear();this.renderState();this.onChanged();}}
 async events(events:any[]){for(const event of events){if(event.event==='paused'){this.snapshot=event;this.epoch=event.epoch;this.paused=true;this.waiting.clear();this.renderSnapshot(event);this.renderState();this.onChanged();await this.onNavigate(event.location,event.reason==='error');}else if(event.event==='running'){this.paused=false;this.waiting.clear();this.renderState();this.onChanged();}else if(event.event==='inspect'&&event.epoch===this.epoch){const ready=this.waiting.get(event.request);this.waiting.delete(event.request);ready?.(event.items,event.total);}}}
 ended(code:number|null){this.busy=false;this.paused=false;this.id=0;this.waiting.clear();this.renderState();this.message.textContent='调试结束，退出码 '+code+'。下方保留最后一次快照。';this.onChanged();this.onEnded();}
 private renderState(){this.message.textContent=!this.busy?'点击工具栏“调试”开始；点击行号左侧设置断点。':this.paused?(this.snapshot?.reason==='error'?'异常暂停：'+this.snapshot.error:'已暂停 · '+this.snapshot?.location.file+':'+this.snapshot?.location.line):'运行中…';for(const button of this.toolbar.querySelectorAll<HTMLButtonElement>('button[data-op]'))button.disabled=!this.busy||(['step','continue'].includes(button.dataset.op!)&&!this.paused)||(button.dataset.op==='pause'&&this.paused);}
 private rows(rows:Variable[],parent:HTMLElement){for(const row of rows){const value=row.value,line=document.createElement(value.handle!==undefined?'details':'div');line.className='debug-value';const label=document.createElement(value.handle!==undefined?'summary':'span');label.textContent=row.name+(row.scope!==undefined?' [作用域 '+row.scope+']':'')+' : '+value.type+' = '+value.preview+(value.truncated?' …（预览截断）':'');line.append(label);parent.append(line);
   if(value.handle!==undefined){let loaded=false;line.addEventListener('toggle',()=>{if(!(line as HTMLDetailsElement).open||loaded)return;loaded=true;this.inspect(value.handle!,0,line);});}if(row.items)this.rows(row.items.map((value,i)=>({name:String(i),value})),line);
 }}
 private inspect(handle:number,offset:number,parent:HTMLElement){if(!this.paused){const info=document.createElement('div');info.textContent='快照已结束，请在下一次暂停时查看。';parent.append(info);return;}const id=++this.serial,epoch=this.epoch;const note=document.createElement('div');note.textContent='读取中…';parent.append(note);this.waiting.set(id,(items,total)=>{note.remove();this.rows(items,parent);if(offset+items.length<total){const more=document.createElement('button');more.textContent='加载更多（'+(offset+items.length)+' / '+total+'）';more.onclick=()=>{if(epoch!==this.epoch)return;more.remove();this.inspect(handle,offset+items.length,parent);};parent.append(more);}});void this.send({op:'inspect',request:id,epoch,handle,offset}).catch(e=>{note.textContent=String(e);this.waiting.delete(id);});}
 private renderSnapshot(snapshot:Snapshot){this.body.replaceChildren();const stack=document.createElement('div'),locals=document.createElement('div'),globals=document.createElement('details');globals.innerHTML='<summary>全局变量</summary>';const title=document.createElement('h3');title.textContent='调用栈';stack.append(title);const show=(frame:Frame)=>{locals.replaceChildren();const heading=document.createElement('h3');heading.textContent='变量 · '+frame.name;locals.append(heading);this.rows(frame.variables,locals);void this.onNavigate(frame.location,snapshot.reason==='error'&&frame===snapshot.frames[0]).catch(this.onError);};for(const frame of snapshot.frames){const button=document.createElement('button');button.className='debug-frame';button.textContent=frame.name+' · '+frame.location.file+':'+frame.location.line;button.onclick=()=>show(frame);stack.append(button);}this.rows(snapshot.globals,globals);this.body.append(stack,locals,globals);if(snapshot.frames[0]){const heading=document.createElement('h3');heading.textContent='变量 · '+snapshot.frames[0].name;locals.append(heading);this.rows(snapshot.frames[0].variables,locals);}}
 highlight(view:EditorView,location:DebugLocation,error:boolean){const source=view.state.doc.toString();let from=byteToChar(source,location.start),to=byteToChar(source,location.end);from=Math.min(from,Math.max(0,source.length-1));to=Math.min(source.length,Math.max(from+1,to));if(source.length)view.dispatch({effects:[execution.of({from,to,error}),EditorView.scrollIntoView(from,{y:'center'})]});}
}
