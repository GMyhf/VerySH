import {icon} from './ui';
import {ContextMenu} from './context_menu';
export type ExplorerCommand='newFile'|'newFolder'|'rename'|'delete'|'refresh';
export const underPath=(path:string,parent:string)=>path===parent||path.startsWith(parent+'/');
export const movedPath=(path:string,from:string,to:string)=>underPath(path,from)?to+path.slice(from.length):path;
export interface FileEntry{name:string;path:string;kind:'file'|'directory';size?:number;linked?:boolean;accessible?:boolean}
export interface ReadFile{kind:'text'|'image'|'binary';source?:string;encoding?:string;bytes?:number[];mime?:string;size:number;version?:string;reason?:string}
export function decodeFile(file:ReadFile):ReadFile{
 if(file.kind==='text'&&file.source===undefined){try{return {...file,source:new TextDecoder(file.encoding?.toLowerCase()??'utf-8',{fatal:true}).decode(new Uint8Array(file.bytes??[])),bytes:undefined};}catch{return {...file,kind:'binary',bytes:undefined,reason:'无法识别文本编码，已保留原文件'};}}
 return file;
}
export const languageFile=(name:string)=>/\.verysh$/i.test(name);
export function validRelative(name:string){const parts=name.replaceAll('\\','/').split('/');return !!name&&!parts.some(p=>!p||p==='.'||p==='..'||/[<>:"|?*\x00-\x1f]/.test(p)||/[. ]$/.test(p)||/^(con|prn|aux|nul|com[1-9]|lpt[1-9])(?:\.|$)/i.test(p))&&!name.startsWith('/');}
export function uniqueFile(base:string,exists:(name:string)=>boolean){const dot=base.lastIndexOf('.'),stem=dot>=0?base.slice(0,dot):base,ext=dot>=0?base.slice(dot):'';let name=base,index=2;while(exists(name))name=stem+(index++)+ext;return name;}
const escape=(s:string)=>s.replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]!));
export class Explorer {
 private directories=new Map<string,FileEntry[]>();private expanded=new Set(['']);private epoch=0;private root='';private filter='';private active='';private dirty=new Set<string>();
 private menu=new ContextMenu();
 selected='';onCommand=async(_command:ExplorerCommand,_entry?:FileEntry)=>{};onOpen=async(_path:string)=>{};onError=(_error:unknown)=>{};
 constructor(private host:HTMLElement,private list:(path:string)=>Promise<FileEntry[]>){host.setAttribute('role','tree');host.setAttribute('aria-label','项目文件');host.tabIndex=0;host.oncontextmenu=e=>{e.preventDefault();const button=(e.target as HTMLElement).closest<HTMLButtonElement>('button[data-path]');this.context(button?.dataset.path??'',e.clientX,e.clientY);};host.onkeydown=e=>this.key(e);}
 setProject(root:string,entries:FileEntry[]){this.menu.close();this.epoch++;this.root=root;this.selected='';this.directories=new Map([['',entries]]);this.expanded=new Set(['']);this.render();}
 setDraft(paths:Iterable<string>){if(this.root)return;const dirs=new Map<string,FileEntry[]>([['',[]]]);for(const path of paths){const parts=path.split('/');let parent='';for(let i=0;i<parts.length;i++){const name=parts[i],next=(parent?parent+'/':'')+name;const list=dirs.get(parent)!;if(!list.some(e=>e.path===next))list.push({name,path:next,kind:i<parts.length-1?'directory':'file'});if(i<parts.length-1&&!dirs.has(next))dirs.set(next,[]);parent=next;}}this.directories=dirs;this.render();}
 entries(){return [...this.directories.values()].flat();}
 parent(){const entry=this.entries().find(e=>e.path===this.selected);return entry?.kind==='directory'?entry.path:this.selected.split('/').slice(0,-1).join('/');}
 move(from:string,to:string){this.directories=new Map([...this.directories].map(([path,entries])=>[movedPath(path,from,to),entries.map(e=>({...e,path:movedPath(e.path,from,to),name:e.path===from?to.split('/').at(-1)!:e.name}))]));this.expanded=new Set([...this.expanded].map(path=>movedPath(path,from,to)));this.selected=movedPath(this.selected,from,to);this.active=movedPath(this.active,from,to);this.render();}
 forget(path:string){this.directories=new Map([...this.directories].filter(([key])=>!underPath(key,path)).map(([key,entries])=>[key,entries.filter(e=>!underPath(e.path,path))]));this.expanded=new Set([...this.expanded].filter(key=>!underPath(key,path)));if(underPath(this.selected,path))this.selected=path.split('/').slice(0,-1).join('/');this.render();}
 private focusPath(path:string){this.host.querySelector<HTMLButtonElement>('button[data-path="'+CSS.escape(path)+'"]')?.focus();}
 private context(path:string,x:number,y:number){
  this.selected=path;this.render();if(path)this.focusPath(path);else this.host.focus();const entry=this.entries().find(e=>e.path===path),allowed=entry?.accessible!==false;
  const run=(command:ExplorerCommand)=>()=>this.onCommand(command,entry).catch(this.onError);
  this.menu.show(x,y,[{label:'新建文件…',icon:'new-file',enabled:allowed,run:run('newFile')},{label:'新建文件夹…',icon:'new-folder',enabled:allowed,run:run('newFolder')},{label:'重命名…',icon:'edit',shortcut:'F2',enabled:!!entry&&allowed,run:run('rename')},{label:'删除…',icon:'trash',shortcut:'Delete',enabled:!!entry&&allowed,danger:true,run:run('delete')},{label:'刷新目录',icon:'refresh',run:run('refresh')}]);
 }
 private key(e:KeyboardEvent){
  const target=(e.target as HTMLElement).closest<HTMLButtonElement>('button[data-path]'),path=target?.dataset.path??this.selected,entry=this.entries().find(e=>e.path===path);
  if(e.key==='F2'||e.key==='Delete'){if(entry&&entry.accessible!==false){e.preventDefault();this.selected=path;void this.onCommand(e.key==='F2'?'rename':'delete',entry).catch(this.onError);}return;}
  if(e.key==='ContextMenu'||e.key==='F10'&&e.shiftKey){e.preventDefault();const bounds=(target??this.host).getBoundingClientRect();this.context(path,bounds.left+10,bounds.top+20);return;}
  const buttons=[...this.host.querySelectorAll<HTMLButtonElement>('button[data-path]:not(:disabled)')],index=target?buttons.indexOf(target):-1;
  if(e.key==='ArrowDown'||e.key==='ArrowUp'){e.preventDefault();buttons[Math.max(0,Math.min(buttons.length-1,index+(e.key==='ArrowDown'?1:-1)))]?.focus();}
  else if(e.key==='ArrowRight'&&entry?.kind==='directory'){e.preventDefault();if(!this.expanded.has(path))target?.click();else buttons[index+1]?.focus();}
  else if(e.key==='ArrowLeft'&&entry){e.preventDefault();if(entry.kind==='directory'&&this.expanded.has(path)){this.expanded.delete(path);this.render();this.focusPath(path);}else this.focusPath(path.split('/').slice(0,-1).join('/'));}
 }
 update(active:string,dirty:Iterable<string>,filter:string){this.active=active;this.dirty=new Set(dirty);this.filter=filter.toLowerCase();this.render();}
 async refresh(){if(!this.root)return;const epoch=this.epoch;const keys=[...this.directories.keys()];const results=await Promise.all(keys.map(async path=>{try{return [path,await this.list(path)] as const;}catch(error){if(!path)throw error;return [path,[] as FileEntry[]] as const;}}));if(epoch!==this.epoch)return;this.directories=new Map(results);this.render();}
 async reveal(path:string){const parts=path.split('/');for(let i=1;i<parts.length;i++){const parent=parts.slice(0,i).join('/');this.expanded.add(parent);if(this.root&&!this.directories.has(parent))this.directories.set(parent,await this.list(parent));}this.render();}
 private render(){
  const focused=document.activeElement as HTMLElement|null,focusedPath=focused&&this.host.contains(focused)?focused.closest<HTMLElement>('button[data-path]')?.dataset.path:undefined;
  const walk=(parent:string,depth:number):string=>{const entries=[...(this.directories.get(parent)??[])].sort((a,b)=>Number(b.kind==='directory')-Number(a.kind==='directory')||a.name.localeCompare(b.name,'zh-CN',{numeric:true}));return entries.map(entry=>{
   const directory=entry.kind==='directory',open=this.expanded.has(entry.path);const children=directory&&(open||this.filter)?walk(entry.path,depth+1):'';
   if(this.filter&&!entry.path.toLowerCase().includes(this.filter)&&!children)return '';
   const glyph=directory?(open?'folder-opened':'folder'):/\.(png|jpe?g|gif|webp|bmp|svg)$/i.test(entry.name)?'file-media':languageFile(entry.name)?'file-code':'file';
   return `<div role="treeitem" ${directory?`aria-expanded="${open}"`:''} aria-selected="${(this.selected||this.active)===entry.path}" class="explorer-entry"><button class="file ${this.active===entry.path?'active':''} ${this.selected===entry.path?'selected':''}" data-path="${escape(entry.path)}" data-kind="${entry.kind}" style="padding-left:${8+depth*14}px" title="${escape(entry.path)}${entry.accessible===false?' · 链接指向项目目录外':''}" ${entry.accessible===false?'disabled':''}>${directory?icon(open?'chevron-down':'chevron-right'):'<span class="tree-spacer"></span>'}${icon(glyph)}<span class="file-name">${escape(entry.name)}</span>${this.dirty.has(entry.path)?'<span class="dirty-dot">●</span>':''}</button>${children?`<div role="group">${children}</div>`:''}</div>`;
  }).join('');};
  this.host.innerHTML=walk('',0)||'<div class="empty">'+(this.filter?'没有匹配的文件':'文件夹为空，可新建文件或文件夹')+'</div>';
  this.host.querySelectorAll<HTMLButtonElement>('button[data-path]').forEach(button=>{button.onfocus=()=>{this.selected=button.dataset.path!;};button.onclick=async()=>{const path=button.dataset.path!;this.selected=path;try{if(button.dataset.kind==='directory'){if(this.expanded.has(path))this.expanded.delete(path);else{this.expanded.add(path);if(this.root&&!this.directories.has(path)){const epoch=this.epoch;const entries=await this.list(path);if(epoch!==this.epoch)return;this.directories.set(path,entries);}}this.render();}else await this.onOpen(path);}catch(error){this.onError(error);}};});
  if(focusedPath)this.focusPath(focusedPath);
 }
}
