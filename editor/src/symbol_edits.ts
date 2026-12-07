import type {SyntaxResult} from './model';
import {render,documentShape} from './model';
import {dependencyPlan,type Dependency} from './library';
import {readDocument,readNode,walk,text,makeTree,insertChild} from './syntax_tree';
export type SymbolKind='function'|'variable'|'type'|'module';
export interface SymbolChoice {genericParameters?:string[];id:string;label:string;value:string;kind:SymbolKind;detail:string;help?:string;dependency?:Dependency;arity?:number}
export function genericApplication(value:string,parameters?:string[]){return parameters?.length?'Type '+value+' ( '+parameters.map((_,i)=>value==='Map'&&i===0?'String':'Int').join(' ')+' )':value;}
export interface SourceFix {label:string;source:string;expected:string;file?:string}
export function distance(a:string,b:string){a=a.toLocaleLowerCase();b=b.toLocaleLowerCase();const rows:number[][]=Array.from({length:a.length+1},(_,i)=>[i]);for(let j=0;j<=b.length;j++)rows[0][j]=j;for(let i=1;i<=a.length;i++)for(let j=1;j<=b.length;j++){rows[i][j]=Math.min(rows[i-1][j]+1,rows[i][j-1]+1,rows[i-1][j-1]+(a[i-1]===b[j-1]?0:1));if(i>1&&j>1&&a[i-1]===b[j-2]&&a[i-2]===b[j-1])rows[i][j]=Math.min(rows[i][j],rows[i-2][j-2]+1);}return rows[a.length][b.length];}
export function searchChoices(items:SymbolChoice[],query:string){const q=query.trim().toLocaleLowerCase();const score=(c:SymbolChoice)=>!q?0:c.label.toLocaleLowerCase()===q?0:c.label.toLocaleLowerCase().startsWith(q)?1:(c.label+' '+c.value+' '+c.detail).toLocaleLowerCase().includes(q)?2:distance(c.label,q)<=Math.min(2,Math.floor(q.length/3))?3:Infinity;return items.map((c,i)=>({c,i,s:score(c)})).filter(x=>Number.isFinite(x.s)).sort((a,b)=>a.s-b.s||a.i-b.i).map(x=>x.c);}
export function spellingChoices(items:SymbolChoice[],name:string){const limit=name.length<4?0:name.length<7?1:2;const ranked=items.map((c,i)=>({c,i,d:distance(c.label,name)})).filter(x=>x.d<=limit).sort((a,b)=>a.d-b.d||a.i-b.i);return ranked.filter(x=>x.d===(ranked[0]?.d??-1)).slice(0,5).map(x=>x.c);}
export function applySymbolChoice(source:string,from:number,to:number,choice:SymbolChoice,parse:(s:string)=>SyntaxResult){
 const plan=choice.dependency?dependencyPlan(source,choice.dependency,parse):undefined;let value=choice.value;
 if(choice.genericParameters?.length){let constructor=false,declaration=false;const start=new TextEncoder().encode(source.slice(0,from)).length,end=new TextEncoder().encode(source.slice(0,to)).length;
  try{walk(readDocument(parse(source)).root,(node,parent,index)=>{if(node.start===start&&node.end===end&&parent){constructor=parent.kind==='Type'&&index===0;declaration=['Def','Struct','Class'].includes(parent.kind)&&parent.children[index].kind==='symbol'&&(parent.kind!=='Def'||index===1);}});}catch{constructor=/\bType\s*$/.test(source.slice(0,from));}
  if(!constructor&&!declaration)value=genericApplication(value,choice.genericParameters);
 }

 if(choice.dependency?.alias&&plan?.alias&&plan.alias!==choice.dependency.alias){const node=readNode(value,{role:choice.kind==='type'?'type':'selector',label:'选择'},parse);walk(node,(n,parent,i)=>{if(n.kind==='symbol'&&parent?.kind==='From'&&i===0&&text(n)===choice.dependency!.alias)n.segments=[plan.alias];});value=text(node);}
 let next=source.slice(0,from)+value+source.slice(to);
 if(plan?.source){const state=readDocument(parse(next));insertChild(state.root,0,makeTree(documentShape(parse(plan.source)).children[0]),'body');next=render(state.root);}
 return next;
}
