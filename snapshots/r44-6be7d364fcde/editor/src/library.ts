import type {Parser} from './language';
export interface Dependency{path?:string;alias?:string;load?:string}
export interface PaletteEntry{label:string;source:string;category?:string;help?:string;dependency?:Dependency}
export interface LibraryBranch{name:string;path:string;entries:PaletteEntry[];children:LibraryBranch[]}
export interface PaletteCategory<T>{kind:'category';name:string;colour:string;contents:(T|PaletteCategory<T>)[]}
// Parent categories only contain directories; blocks always live in a selectable
// leaf. Otherwise a parent's own blocks are easy to miss while expanding it.
export function libraryCategories<T>(entries:PaletteEntry[],leaf:(entry:PaletteEntry)=>T|null):PaletteCategory<T>[]{
 const branch=(items:LibraryBranch[]):PaletteCategory<T>[]=>items.map(b=>{const blocks=b.entries.map(leaf).filter((item):item is T=>item!==null),children=branch(b.children);return {kind:'category',name:b.name,colour:'#548fa0',contents:blocks.length&&children.length?[{kind:'category',name:b.path==='数据'?'基础积木':'本级积木',colour:'#548fa0',contents:blocks},...children]:[...blocks,...children]};});
 return branch(libraryTree(entries));
}
export function libraryTree(entries:PaletteEntry[]):LibraryBranch[]{
 const roots:LibraryBranch[]=[];
 for(const entry of entries){let level=roots,path='';for(const name of (entry.category??'数据').split('/').map(s=>s.trim()).filter(Boolean)){path+=(path?'/':'')+name;let branch=level.find(b=>b.name===name);if(!branch){branch={name,path,entries:[],children:[]};level.push(branch);}level=branch.children;if(path===(entry.category??'数据').split('/').map(s=>s.trim()).filter(Boolean).join('/'))branch.entries.push(entry);}}
 return roots;
}
const canonical=(path:string)=>path.replaceAll('\\','/').replace(/(?:\/module|\/index)?\.verysh$/,'');
// Planning only reads parsed imports, never comments or string contents. The caller
// inserts the result before the first use, in the same tree undo transaction.
export function dependencyPlan(source:string,dependency:Dependency,parse:Parser){
 const nodes=parse(source).nodes??[];
 if(dependency.load){const found=nodes.some(n=>n.kind==='Do'&&n.children[0]?.kind==='Call'&&n.children[0].children[0]?.text==='Load'&&n.children[0].children.at(-1)?.children[0]?.text===`& "${dependency.load}"`);return {source:found?'':`Do Call Load ( & "${dependency.load}" )`,alias:''};}
 const imports=nodes.filter(n=>n.kind==='Import');
 const found=imports.find(n=>canonical(n.children[1].text.replace(/^&\s*"|"$/g,''))===canonical(dependency.path??''));
 if(found)return {source:'',alias:found.children[0].text};
 const names=new Set<string>();const visit=(ns:typeof nodes)=>{for(const n of ns){if(['Var','Def','Field'].includes(n.kind))names.add(n.children[1]?.text);if(['Class','Struct','Import'].includes(n.kind))names.add(n.children[0]?.text);visit(n.children);}};visit(nodes);
 const base=dependency.alias??'Library';let alias=base,index=2;while(names.has(alias))alias=base+index++;
 return {source:`Import ${alias} & "${dependency.path}"`,alias};
}
