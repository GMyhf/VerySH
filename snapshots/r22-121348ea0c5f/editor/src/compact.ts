import type {Shape} from './model';
import operators from '../../syntax/operators.json';
export type Path=number[];
export type Part={kind:'label';text:string}|{kind:'field';path:Path}|{kind:'operator';path:Path}|{kind:'list';path:Path;body:boolean;parameters:boolean};
export interface Row{parts:Part[];slot?:Path;statement?:boolean;role?:'statement'|'expression'}
export const at=(shape:Shape,path:Path):Shape=>path.reduce((n,i)=>n.children[i],shape);
export const pathKey=(path:Path)=>path.length?path.join('_'):'root';
export function text(n:Shape):string{return n.segments.map((s,i)=>s+(n.children[i]?text(n.children[i]):'')).join('');}
export function clone(n:Shape):Shape{return JSON.parse(JSON.stringify(n));}
const bodyPositions:Record<string,number[]>={If:[1,2],While:[1],ForEach:[2],Try:[0,4],Scope:[0],Code:[0]};
function isBody(n:Shape,i:number){return bodyPositions[n.kind]?.includes(i)||(['Def','Lambda','Class','Struct','Init','For'].includes(n.kind)&&i===n.children.length-1);}
export function compactPlan(root:Shape):{rows:Row[];body:boolean}{
 const headers:Row[]=[],nested:Row[]=[];let parts:Part[]=[];
 const label=(text:string)=>parts.push({kind:'label',text});
 const flush=()=>{if(parts.length){headers.push({parts});parts=[];}};
 const slot=(path:Path)=>{const parent=at(root,path.slice(0,-1)),index=path.at(-1)!;const title=parent.kind==='list'?`参数 ${index+1}`:parent.kind==='Var'?'初值':parent.kind==='Return'?'返回值':parent.kind==='Assign'?(index?'值':'目标'):`表达式 ${index+1}`;nested.push({parts:[{kind:'label',text:title}],slot:path,statement:true,role:'expression'});};
 const list=(n:Shape,path:Path,asBody:boolean)=>{
  if(asBody){const parent=at(root,path.slice(0,-1));const title=parent.kind==='If'?(path.at(-1)===1?'条件成立':'否则'):parent.kind==='Try'?(path.at(-1)===0?'尝试':'捕获异常'):'正文';nested.push({parts:[{kind:'label',text:title},{kind:'list',path,body:true,parameters:false}]});n.children.forEach((_,i)=>nested.push({parts:[],slot:[...path,i],statement:true,role:'statement'}));return;}
  label(n.kind==='indices'?'[':'(');
  n.children.forEach((c,i)=>{if(i&&n.kind==='indices')label(',');value(c,[...path,i]);if(n.kind==='parameters'&&parts.length>10&&i<n.children.length-1&&i%2===1){flush();label('参数');}});
  parts.push({kind:'list',path,body:false,parameters:n.kind==='parameters'&&['Def','Lambda','Init'].includes(root.kind)&&path.at(-1)===(root.kind==='Lambda'?1:root.kind==='Def'?2:0)});label(n.kind==='indices'?']':')');
 };
 const value=(n:Shape,path:Path)=>{
  if(!n.children.length&&!['list','parameters','indices'].includes(n.kind)){parts.push({kind:'field',path});return;}
  if(['list','parameters','indices'].includes(n.kind)){list(n,path,false);return;}
  if(n.kind==='&'&&n.children[0]?.kind==='string'){label('&');parts.push({kind:'field',path:[...path,0]});return;}
  if(['From','Member'].includes(n.kind)){label(n.kind);n.children.forEach((c,i)=>value(c,[...path,i]));return;}
  if(at(root,path.slice(0,-1)).kind==='list')label(`参数${path.at(-1)!+1}`);
  slot(path);
 };
 const node=(n:Shape,path:Path)=>{
  if(n.kind==='Do'&&n.children[0]?.kind==='Call'){label('Do');node(n.children[0],[...path,0]);return;}
  if(['Public','Private','Protected','Override'].includes(n.kind)){label(n.kind);node(n.children[0],[...path,0]);return;}
  if(!n.children.length&&!['list','parameters','indices'].includes(n.kind)){parts.push({kind:'field',path});return;}
  if(['list','parameters','indices'].includes(n.kind)){list(n,path,false);return;}
  if(operators.includes(n.kind)&&n.children.length===2)parts.push({kind:'operator',path});else label(n.kind);
  n.children.forEach((c,i)=>isBody(n,i)?list(c,[...path,i],true):value(c,[...path,i]));
 };
 node(root,[]);flush();return {rows:[...headers,...nested],body:nested.length>0};
}
export function editField(root:Shape,path:Path,value:string){const node=at(root,path);if(text(node)===value)return;node.segments=[value];node.children=[];}
export function changeList(root:Shape,path:Path,add:boolean,parameters:boolean,body:boolean){const list=at(root,path);const count=parameters?2:1;
 for(let i=0;i<count;i++){
  if(add){const n=list.children.length;const value=body?'Nop':parameters?(i===0?'Int':'Arg'+Math.ceil((n+1)/2)):list.kind==='parameters'?'Value':'0';
   if(n===0){const original=list.segments[0],end=original.lastIndexOf(list.kind==='indices'?']':')');list.segments=[original.slice(0,end)+(body?'\n    ':' '),original.slice(end)];}
   else list.segments.splice(n,0,body?'\n    ':list.kind==='indices'?', ':' ');
   list.children.push({id:'new',kind:body||parameters?'symbol':'number',segments:[value],children:[],start:0,end:0});
  }else if(list.children.length){list.children.pop();const tail=list.segments.pop()!;list.segments[list.segments.length-1]+=tail;}
 }
}
