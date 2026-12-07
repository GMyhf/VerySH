import type {SyntaxResult} from './model';
import {byteToChar} from './model';
export const within=(path:string,parent:string)=>path===parent||path.startsWith(parent+'/');
export const relocate=(path:string,from:string,to:string)=>within(path,from)?to+path.slice(from.length):path;
export function cleanPath(path:string){const out:string[]=[];for(const part of path.replaceAll('\\','/').split('/')){if(part==='..'){if(!out.length)return null;out.pop();}else if(part&&part!=='.')out.push(part);}return out.join('/');}
const parent=(path:string)=>path.split('/').slice(0,-1).join('/');
export function relativePath(file:string,target:string){const a=parent(file).split('/').filter(Boolean),b=target.split('/');while(a.length&&b.length&&a[0]===b[0]){a.shift();b.shift();}return [...a.map(()=>'..'),...b].join('/');}
const candidates=(base:string)=>[base,base+'/module.verysh',base+'/index.verysh',base+'.verysh'];
export function resolveImport(file:string,path:string,known:Set<string>,ignoreCase=false){if(/^(?:[A-Za-z]:|\/)/.test(path))return null;const base=cleanPath(parent(file)+'/'+path);return base===null?null:candidates(base).map(p=>known.has(p)?p:ignoreCase?[...known].find(k=>k.toLowerCase()===p.toLowerCase()):undefined).find(Boolean)??null;}
function pathLiteral(path:string){return '"'+path.replaceAll('$',()=>'$$').replaceAll('"','$"')+'"';}
export interface RefactorEdit{path:string;nextPath:string;source:string}
// Resolve against the old inventory, then project importer and module separately.
// Copy redirects internal dependencies only inside the new copy; existing users
// continue to import the original. Comments and unrelated strings are untouched.
export function importEdits(sources:Map<string,string>,inventory:Set<string>,from:string,to:string,copy:boolean,parse:(s:string)=>SyntaxResult,ignoreCase=false):RefactorEdit[]{
 const edits:RefactorEdit[]=[];for(const [file,source]of sources){if(!/\.verysh$/i.test(file)||copy&&!within(file,from))continue;const nextFile=relocate(file,from,to),r=parse(source);if(!r.tokens)throw Error('无法安全更新 Import，请先修复未闭合的字符串或注释：'+file);
  const tokens=r.tokens.filter(t=>!t.trivia),changes:{start:number;end:number;text:string}[]=[];
  for(let i=0;i<tokens.length-3;i++){const [head,alias,amp,literal]=tokens.slice(i,i+4);if(head.quoted||head.text!=='Import'||alias.quoted||amp.text!=='&'||!literal.quoted)continue;
   const decoded=literal.text;
   const target=resolveImport(file,decoded,inventory,ignoreCase);if(!target)continue;const nextTarget=relocate(target,from,to);
   if(nextFile===file&&nextTarget===target)continue;
   // Keep a package/extension shorthand if it still resolves to the same module.
   const newInventory=new Set([...inventory].map(p=>copy?p:relocate(p,from,to)));if(copy)for(const p of inventory)if(within(p,from))newInventory.add(relocate(p,from,to));
   if(resolveImport(nextFile,decoded,newInventory,ignoreCase)===nextTarget)continue;
   let path=relativePath(nextFile,nextTarget);if(!decoded.endsWith('.verysh')&&path.endsWith('/module.verysh'))path=path.slice(0,-14);else if(!decoded.endsWith('.verysh')&&path.endsWith('/index.verysh'))path=path.slice(0,-13);else if(!decoded.endsWith('.verysh')&&path.endsWith('.verysh'))path=path.slice(0,-7);
   if(resolveImport(nextFile,path,newInventory,ignoreCase)!==nextTarget)path=relativePath(nextFile,nextTarget);
   changes.push({start:byteToChar(source,literal.start),end:byteToChar(source,literal.end),text:pathLiteral(path)});
  }
  let updated=source;for(const c of changes.reverse())updated=updated.slice(0,c.start)+c.text+updated.slice(c.end);if(updated!==source)edits.push({path:file,nextPath:nextFile,source:updated});
 }return edits;
}
