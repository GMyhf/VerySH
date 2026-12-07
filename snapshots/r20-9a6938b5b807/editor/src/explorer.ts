import {icon} from './ui';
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
 selected='';onOpen=async(_path:string)=>{};onError=(_error:unknown)=>{};
 constructor(private host:HTMLElement,private list:(path:string)=>Promise<FileEntry[]>){host.setAttribute('role','tree');host.setAttribute('aria-label','项目文件');}
 setProject(root:string,entries:FileEntry[]){this.epoch++;this.root=root;this.selected='';this.directories=new Map([['',entries]]);this.expanded=new Set(['']);this.render();}
 setDraft(paths:Iterable<string>){if(this.root)return;const dirs=new Map<string,FileEntry[]>([['',[]]]);for(const path of paths){const parts=path.split('/');let parent='';for(let i=0;i<parts.length;i++){const name=parts[i],next=(parent?parent+'/':'')+name;const list=dirs.get(parent)!;if(!list.some(e=>e.path===next))list.push({name,path:next,kind:i<parts.length-1?'directory':'file'});if(i<parts.length-1&&!dirs.has(next))dirs.set(next,[]);parent=next;}}this.directories=dirs;this.render();}
 entries(){return [...this.directories.values()].flat();}
 parent(){const entry=this.entries().find(e=>e.path===this.selected);return entry?.kind==='directory'?entry.path:this.selected.split('/').slice(0,-1).join('/');}
 update(active:string,dirty:Iterable<string>,filter:string){this.active=active;this.dirty=new Set(dirty);this.filter=filter.toLowerCase();this.render();}
 async refresh(){if(!this.root)return;const epoch=this.epoch;const keys=[...this.directories.keys()];const results=await Promise.all(keys.map(async path=>{try{return [path,await this.list(path)] as const;}catch(error){if(!path)throw error;return [path,[] as FileEntry[]] as const;}}));if(epoch!==this.epoch)return;this.directories=new Map(results);this.render();}
 async reveal(path:string){const parts=path.split('/');for(let i=1;i<parts.length;i++){const parent=parts.slice(0,i).join('/');this.expanded.add(parent);if(this.root&&!this.directories.has(parent))this.directories.set(parent,await this.list(parent));}this.render();}
 private render(){
  const walk=(parent:string,depth:number):string=>{const entries=[...(this.directories.get(parent)??[])].sort((a,b)=>Number(b.kind==='directory')-Number(a.kind==='directory')||a.name.localeCompare(b.name,'zh-CN',{numeric:true}));return entries.map(entry=>{
   const directory=entry.kind==='directory',open=this.expanded.has(entry.path);const children=directory&&(open||this.filter)?walk(entry.path,depth+1):'';
   if(this.filter&&!entry.path.toLowerCase().includes(this.filter)&&!children)return '';
   const glyph=directory?(open?'folder-opened':'folder'):/\.(png|jpe?g|gif|webp|bmp|svg)$/i.test(entry.name)?'file-media':languageFile(entry.name)?'file-code':'file';
   return `<div role="treeitem" ${directory?`aria-expanded="${open}"`:''} aria-selected="${this.active===entry.path}" class="explorer-entry"><button class="file ${this.active===entry.path?'active':''}" data-path="${escape(entry.path)}" data-kind="${entry.kind}" style="padding-left:${8+depth*14}px" title="${escape(entry.path)}${entry.accessible===false?' · 链接指向项目目录外':''}" ${entry.accessible===false?'disabled':''}>${directory?icon(open?'chevron-down':'chevron-right'):'<span class="tree-spacer"></span>'}${icon(glyph)}<span class="file-name">${escape(entry.name)}</span>${this.dirty.has(entry.path)?'<span class="dirty-dot">●</span>':''}</button>${children?`<div role="group">${children}</div>`:''}</div>`;
  }).join('');};
  this.host.innerHTML=walk('',0)||'<div class="empty">'+(this.filter?'没有匹配的文件':'文件夹为空，可新建文件或文件夹')+'</div>';
  this.host.querySelectorAll<HTMLButtonElement>('button[data-path]').forEach(button=>button.onclick=async()=>{const path=button.dataset.path!;this.selected=path;try{if(button.dataset.kind==='directory'){if(this.expanded.has(path))this.expanded.delete(path);else{this.expanded.add(path);if(this.root&&!this.directories.has(path)){const epoch=this.epoch;const entries=await this.list(path);if(epoch!==this.epoch)return;this.directories.set(path,entries);}}this.render();}else await this.onOpen(path);}catch(error){this.onError(error);}});
 }
}
