import type {SyntaxNode as Node,SyntaxResult} from './model';
import {byteToChar} from './model';
import {cachedParser,derivedAnalysis,type SyntaxParser} from './analysis_cache';
import catalog from './generated/catalog.json';

export const basicTypes=new Set('Int Long Double Bool Char String Any Error Func Code Artifact Module List Map PythonObject NativeObject'.split(' '));
type Kind='variable'|'function'|'class'|'namespace'|'property';
export interface Scope{start:number;end:number;parent?:Scope;kind:string;bindings:Binding[];owner?:Binding}
export interface Parameter{name:string;type:string;node:Node;typeNode?:Node;ref?:boolean}
export interface Binding{genericParameters?:string[];genericArguments?:string[];id:string;name:string;kind:Kind;type:string;file:string;node:Node;definition:Node;scope:Scope;typeNode?:Node;params?:Parameter[];body?:Scope;owner?:Binding;initializer?:Node;captureScope?:Scope;doc?:string;array?:boolean;library?:string}
export interface FileAnalysis{file:string;source:string;syntax:SyntaxResult;root:Scope;bindings:Binding[];scopes:Map<Node,Scope>;declarations:Map<Node,Binding>;exports:Set<string>;loads:Set<string>;quoted:Node[]}
export interface Reference{file:string;node:Node;symbol?:Binding;role:string;declaration?:boolean;dynamicMember?:boolean}
export interface TypeInfo{genericBase?:string;args?:TypeInfo[];name:string;symbol?:Binding;callable?:Binding}
export function typeText(node:Node):string{return node.kind==='Type'?'Type '+node.children[0].text+' ( '+node.children[1].children.map(typeText).join(' ')+' )':node.text;}
const substituteType=(value:string,parameters:string[],arguments_:string[])=>value.replace(/[\p{L}_][\p{L}\p{N}_]*/gu,word=>{const i=parameters.indexOf(word);return i<0?word:arguments_[i];});
const clean=(path:string)=>{const out:string[]=[];for(const p of path.replaceAll('\\','/').split('/')){if(p==='..')out.pop();else if(p&&p!=='.')out.push(p);}return out.join('/');};
export function resolveModuleSource(path:string,importer:string,files:Map<string,string>){const relative=clean(importer.split('/').slice(0,-1).join('/')+'/'+path),library=clean(path),candidates=(p:string)=>[p,p+'/module.verysh',p+'/index.verysh',p+'.verysh'];for(const base of [relative,library])for(const c of candidates(base)){const own=files.has(c)?c:[...files.keys()].find(k=>k.toLowerCase()===c.toLowerCase());if(own)return {file:own,source:files.get(own)!};}for(const base of [relative,library])for(const c of candidates(base))if(Object.hasOwn(catalog.modules,c))return {file:c,source:(catalog.modules as Record<string,string>)[c]};return;}
const dummy=(name:string):Node=>({id:name,kind:'symbol',text:name,start:0,end:0,children:[]});
function parameters(node:Node|undefined,known:Set<string>):Parameter[]{const tokens=node?.children??[],out:Parameter[]=[];let at=0;
 const select=():Node=>{const n=tokens[at++];if(n.text!=='From'||n.children.length)return n;const left=select(),right=tokens[at++];return {...n,kind:'From',text:'From '+left.text+' '+right.text,end:right.end,children:[left,right]};};
 while(at<tokens.length){let typeNode:Node|undefined;const first=tokens[at];if(first.kind==='Type'||first.kind==='From'||first.text==='From'||known.has(first.text)){typeNode=select();}const name=tokens[at++];if(!name)break;out.push({name:name.text,type:typeNode?typeText(typeNode):'Double',typeNode,node:name});}return out;
}
export function fileAnalysis(source:string,file:string,parser:SyntaxParser):FileAnalysis{const syntax=cachedParser(parser)(source);return derivedAnalysis(syntax,'semantic:'+file,()=>{
 const root:Scope={start:0,end:Infinity,kind:'file',bindings:[]};const result:FileAnalysis={file,source,syntax,root,bindings:[],scopes:new Map(),declarations:new Map(),exports:new Set(),loads:new Set(),quoted:[]};
 const genericContexts=new Map<Node,string[]>();const known=new Set(basicTypes),docs=new Map<string,string>();const scan=(nodes:Node[])=>{for(const n of nodes){if(n.kind==='Code')continue;if(['Class','Struct'].includes(n.kind))known.add(n.children[0].text);if(n.kind==='Document'){const value=syntax.tokens?.find(t=>t.quoted&&t.start===n.children[1]?.children[0]?.start)?.text;docs.set(n.children[0].text,value??'');}scan(n.children);}};scan(syntax.nodes??[]);
 const child=(parent:Scope,n:Node,kind:string,owner=parent.owner):Scope=>({start:n.start,end:n.end,parent,kind,owner,bindings:[]});
 const bind=(node:Node,definition:Node,scope:Scope,kind:Kind,type:string,typeNode?:Node):Binding=>{const b:Binding={id:file+':'+node.start+':'+kind,name:node.text,kind,type,file,node,definition,scope,typeNode,owner:scope.owner,doc:docs.get(node.text)};scope.bindings.push(b);result.bindings.push(b);result.declarations.set(node,b);return b;};
 const mark=(node:Node,scope:Scope)=>{result.scopes.set(node,scope);for(const c of node.children)mark(c,scope);};
 const visit=(node:Node,scope:Scope)=>{mark(node,scope);const c=node.children;
  if(node.kind==='Generic'){
   const params=c[0].children.map(n=>n.text),genericScope=child(scope,node,'generic');for(const n of c[0].children)bind(n,node,genericScope,'class','TypeParameter');
   const definition=c[1].children[0];if(!definition)return;const tag=(n:Node)=>{genericContexts.set(n,params);for(const child of n.children)tag(child);};tag(definition);visit(definition,scope);
   const index=definition.kind==='Def'?definition.children.findIndex(n=>n.kind==='parameters')-1:0,b=result.declarations.get(definition.children[index]);if(b){b.genericParameters=params;if(b.body)b.body.parent=genericScope;if(b.kind==='function'){mark(definition.children[0],genericScope);mark(definition.children[index+1],genericScope);}if(b.kind==='class')for(const method of result.bindings.filter(x=>x.owner===b&&x.body))method.body!.parent=genericScope;}
   for(const n of c[0].children)result.scopes.set(n,genericScope);return;
  }
  if(node.kind==='Code'){const inner=child(root,c[0],'code',undefined);result.quoted.push(node);for(const n of c[0].children)visit(n,inner);return;}
  if(node.kind==='Class'||node.kind==='Struct'){const b=bind(c[0],node,scope,'class',node.kind);const inner=child(scope,c.at(-1)!,'class',b);b.body=inner;for(const n of c.at(-1)!.children)visit(n,inner);return;}
  if(node.kind==='Def'||node.kind==='Init'||node.kind==='Lambda'){
   const p=node.kind==='Lambda'?1:c.findIndex(n=>n.kind==='parameters'),param=c[p];const b=node.kind==='Def'?bind(c[p-1],node,scope,'function',p>=2?typeText(c[0]):'Double',p>=2?c[0]:undefined):undefined;
   const inner=child(scope.kind==='class'?root:root,c.at(-1)!,'function',scope.owner);if(b){b.params=parameters(param,new Set([...known,...genericContexts.get(node)??[]]));b.body=inner;}for(const parameter of parameters(param,new Set([...known,...genericContexts.get(node)??[]])))bind(parameter.node,node,inner,'variable',parameter.type,parameter.typeNode);
   if(node.kind==='Lambda'){for(const capture of c[2].children){const b=bind(capture,node,inner,'variable','Any');b.captureScope=scope;}}
   for(const n of c.at(-1)!.children)visit(n,inner);return;
  }
  if(node.kind==='Var'||node.kind==='Field'){const array=c[1]?.text==='@',name=c[array?2:1];if(name){const b=bind(name,node,scope,node.kind==='Field'?'property':'variable',typeText(c[0]),c[0]);b.array=array;b.initializer=node.kind==='Var'&&!array?c[2]:undefined;}}
  if(node.kind==='Import'){bind(c[0],node,scope,'namespace',c[1].text);}
  if(node.kind==='Export'&&scope===root)for(const n of c[0].children)result.exports.add(n.text);
  if(node.kind==='Call'&&c[0]?.text==='Load'){const literal=c.at(-1)?.children[0];if(literal?.kind==='&'){const value=syntax.tokens?.find(t=>t.quoted&&t.start===literal.children[0]?.start)?.text;if(value)result.loads.add(value.toLowerCase());}}
  if(node.kind==='Scope'){const inner=child(scope,c[0],'block');for(const n of c[0].children)visit(n,inner);return;}
  if(['For','ForEach','While'].includes(node.kind)){const body=c.at(-1)!,inner=child(scope,body,'loop');if(node.kind==='For')bind(c[1],node,inner,'variable','Int',c[0]);if(node.kind==='ForEach')for(const n of c[0].children)bind(n,node,inner,'variable','Any');for(const n of c.slice(0,-1))visit(n,scope);for(const n of body.children)visit(n,inner);return;}
  if(node.kind==='Try'){visit(c[0],scope);const inner=child(scope,c[4],'catch');bind(c[3],node,inner,'variable','Error');for(const n of c[4].children)visit(n,inner);return;}
  for(const n of c)visit(n,scope);
 };for(const node of syntax.nodes??[])visit(node,root);
 // An unfinished call must not erase already complete file-level imports.
 // Tokens are from the shared lexer, including decoded string escapes.
 if(!syntax.ok){const tokens=syntax.tokens?.filter(t=>!t.trivia)??[];let depth=0;for(let i=0;i<tokens.length;i++){const token=tokens[i];if(token.quoted)continue;if(token.text==='('||token.text==='['){depth++;continue;}if(token.text===')'||token.text===']'){depth--;continue;}const alias=tokens[i+1],amp=tokens[i+2],literal=tokens[i+3];if(depth!==0||token.text!=='Import'||!alias||alias.quoted||amp?.text!=='&'||!literal?.quoted)continue;const node=(kind:string,t:typeof token):Node=>({id:kind+':'+t.start,kind,text:source.slice(byteToChar(source,t.start),byteToChar(source,t.end)),start:t.start,end:t.end,children:[]});const string=node('string',literal),value={...node('&',amp),end:literal.end,children:[string]},head=node('symbol',alias);const imported={...node('Import',token),end:literal.end,children:[head,value]};visit(imported,root);}}
 return result;
 });}

export class ProjectAnalysis{
 private memoized=new Map<string,unknown>();
 memo<T>(key:string,build:()=>T):T{if(this.memoized.has(key))return this.memoized.get(key) as T;const result=build();this.memoized.set(key,result);return result;}
 readonly parser:SyntaxParser;readonly files:Map<string,string>;private data=new Map<string,FileAnalysis>();private refs=new Map<string,Reference[]>();private types=new Map<string,Map<Node,TypeInfo|undefined>>();private callChecks=new Map<string,{node:Node;message:string}[]>();
 constructor(files:Map<string,string>,parser:SyntaxParser){this.files=new Map(files);this.parser=cachedParser(parser);}
 file(file:string){let data=this.data.get(file);if(!data){const source=this.files.get(file)??(catalog.modules as Record<string,string>)[file];if(source===undefined)return;data=fileAnalysis(source,file,this.parser);this.data.set(file,data);}return data;}
 module(path:string,importer:string){const resolved=resolveModuleSource(path,importer,this.files);return resolved?this.file(resolved.file):undefined;}
 scope(file:string,node:Node){return this.file(file)?.scopes.get(node)??this.file(file)!.root;}
 lookup(file:string,node:Node,kinds:Kind[],override?:Scope):Binding|undefined{let scope:Scope|undefined=override??this.scope(file,node);while(scope){const candidates=scope.bindings.filter(b=>b.name===node.text&&kinds.includes(b.kind)&&(scope!.kind==='file'||scope!.kind==='code'||b.kind!=='variable'||b.definition.kind==='Def'||b.definition.kind==='Lambda'||b.definition.kind==='Init'||b.node.start<=node.start));if(candidates.length)return candidates.at(-1);scope=scope.parent;}return;}
 external(file:string,name:string):Binding|undefined{const data=this.file(file)!;const native=catalog.native.find(f=>f.name===name&&data.loads.has(f.library));const builtin=catalog.runtime.find(f=>f.name===name)??(name==='Load'?{name:'Load',params:[{type:'String',name:'Library'}],result:'Bool',doc:''}:undefined);const f=native??builtin;if(f)return {id:'native:'+(native?.library??'runtime')+':'+name,name,kind:'function',type:f.result,params:f.params.map(p=>({...p,node:dummy(p.name)})),scope:data.root,file:'lib/'+(native?.library??'runtime'),node:dummy(name),definition:dummy(name),library:native?.library,doc:f.doc};return;}
 imported(binding:Binding,depth=0):FileAnalysis|undefined{if(depth>40||binding.kind!=='namespace')return;const data=this.file(binding.file)!,string=binding.definition.children[1]?.children[0];const path=data.syntax.tokens?.find(t=>t.quoted&&t.start===string?.start)?.text;return path===undefined?undefined:this.module(path,binding.file);}
 resolve(file:string,node:Node,kinds:Kind[],depth=0):Binding|undefined{if(!node||depth>40)return;
  if(node.kind==='Type'){
   const target=this.resolve(file,node.children[0],kinds,depth+1),args=node.children[1].children.map(typeText);if(!target?.genericParameters||target.genericParameters.length!==args.length)return;
   const sub=(t:string)=>substituteType(t,target.genericParameters!,args);
   return {...target,genericArguments:args,type:sub(target.type),typeNode:undefined,params:target.params?.map(p=>({...p,type:sub(p.type),typeNode:undefined}))};
  }
  if(node.kind==='From'){const left=this.resolve(file,node.children[0],['namespace'],depth+1),module=left&&this.imported(left,depth+1);if(!module||!module.exports.has(node.children[1].text))return;return module.root.bindings.find(b=>b.name===node.children[1].text&&kinds.includes(b.kind));}
  if(node.kind==='Member'){const receiver=this.infer(file,node.children[1],depth+1);return receiver?.symbol?this.member(receiver.symbol,node.children[0].text,kinds,depth+1):undefined;}
  const own=this.lookup(file,node,kinds);return own??(kinds.includes('function')?this.external(file,node.text):undefined);
 }
 base(type:Binding,depth=0):Binding|undefined{const c=type.definition.children;return depth<40&&c[1]?.text==='Extends'?this.resolve(type.file,c[2],['class'],depth+1):undefined;}
 member(type:Binding,name:string,kinds:Kind[],depth=0):Binding|undefined{if(depth>40)return;const own=type.body?.bindings.find(b=>b.name===name&&kinds.includes(b.kind));if(own&&type.genericParameters&&type.genericArguments)return {...own,type:substituteType(own.type,type.genericParameters,type.genericArguments),typeNode:undefined,params:own.params?.map(p=>({...p,type:substituteType(p.type,type.genericParameters!,type.genericArguments!),typeNode:undefined}))};return own??(this.base(type,depth)?this.member(this.base(type,depth)!,name,kinds,depth+1):undefined);}
 identity(binding:Binding,depth=0):Binding{if(depth>40)return binding;if(binding.captureScope){const outer=this.lookup(binding.file,binding.node,['variable'],binding.captureScope);if(outer&&outer!==binding)return this.identity(outer,depth+1);}if(binding.kind==='function'&&binding.owner){const base=this.base(binding.owner),ancestor=base&&this.member(base,binding.name,['function']);if(ancestor)return this.identity(ancestor,depth+1);}return binding;}
 applied(file:string,node:Node,depth=0):TypeInfo{
  if(depth>40)return {name:'Any'};if(node.kind!=='Type'){const symbol=this.resolve(file,node,['class'],depth+1);return {name:typeText(node),symbol};}
  return {name:typeText(node),genericBase:node.children[0].text,args:node.children[1].children.map(n=>this.applied(file,n,depth+1)),symbol:this.resolve(file,node,['class'],depth+1)};
 }
 textType(file:string,value:string,depth=0):TypeInfo{if(value.startsWith('Type ')||value.startsWith('From ')){const result=this.parser('Prefix\nVar '+value+' __generic 0');const n=result.nodes?.[1]?.children[0];if(n)return this.applied(file,n,depth+1);}const b=this.file(file)?.root.bindings.find(b=>b.kind==='class'&&b.name===value);return {name:value,symbol:b};}
 type(binding:Binding,depth=0):TypeInfo{if(depth>40)return {name:'Any'};if(binding.captureScope){const original=this.identity(binding);if(original!==binding)return this.type(original,depth+1);}if(binding.typeNode?.kind==='Type')return this.applied(binding.file,binding.typeNode,depth+1);if(!binding.typeNode&&binding.type.startsWith('Type '))return this.textType(binding.file,binding.type,depth+1);if(binding.typeNode){const own=this.resolve(binding.file,binding.typeNode,['class'],depth+1);if(own)return {name:own.name,symbol:own};}return this.textType(binding.file,binding.type,depth+1);}
 infer(file:string,node:Node|undefined,depth=0):TypeInfo|undefined{if(!node||depth>40)return;const data=this.file(file);if(!data)return;const c=node.children;
  let cached=this.types.get(file);if(!cached){cached=new Map();this.types.set(file,cached);}if(cached.has(node))return cached.get(node);cached.set(node,undefined);
  let result:TypeInfo|undefined;const name=(n:string):TypeInfo=>({name:n});
  if(node.kind==='number'){result=name(/[.eE]/.test(node.text)?'Double':BigInt(node.text)<-2147483648n||BigInt(node.text)>2147483647n?'Long':'Int');}
  else if(node.kind==='&'&&c[0]?.kind==='string'||node.kind==='$'||node.kind==='@')result=name('String');
  else if(basicTypes.has(node.kind))result=name(node.kind);
  else if(['True','False'].includes(node.text)||['!','==','!=','<','>','<=','>=','&&','||','IsNull','IsA','MapHas','MapRemove'].includes(node.kind))result=name('Bool');
  else if(node.text==='Null')result=name('Null');
  else if(['ListSize','MapSize','Random'].includes(node.kind)||node.text==='Random')result=name('Int');
  else if(node.kind==='New'&&c[0].kind==='Type')result=this.applied(file,c[0],depth+1);
  else if(['ListGet','ListPop','MapGet'].includes(node.kind)){const collection=this.infer(file,c[0],depth+1);result=collection?.args?.[node.kind==='MapGet'?1:0]??name('Any');}
  else if(node.kind==='List'||node.kind==='Map')result=name(node.kind);
  else if(node.kind==='New'){const type=this.resolve(file,c[0],['class'],depth+1);if(type)result={name:type.name,symbol:type};}
  else if(node.text==='Self'||node.text==='Base'){let type=this.scope(file,node).owner;if(type&&node.text==='Base')type=this.base(type);if(type)result={name:type.name,symbol:type};}
  else if(node.kind==='Lambda'){result={name:'Func',callable:{id:file+':lambda:'+node.start,name:'Lambda',kind:'function',file,node,definition:node,scope:this.scope(file,node),type:typeText(c[0]),typeNode:c[0],params:parameters(c[1],new Set([...basicTypes,...data.bindings.filter(b=>b.kind==='class').map(b=>b.name)]))}};}
  else if(node.kind==='Function')result={name:'Func',callable:this.resolve(file,c[0],['function'],depth+1)};
  else if(node.kind==='Call'){const callable=c[0]?.text==='Value'?this.infer(file,c[1],depth+1)?.callable:this.resolve(file,c[0],['function'],depth+1);if(callable)result=this.type(callable,depth+1);}
  else if(node.kind==='Code'||node.kind==='ParseCode')result=name('Code');
  else if(node.kind==='Compile')result=name('Artifact');
  else if(node.kind==='LoadArtifact')result=name('Module');
  else if(['+','-','*','/','%','&','|','^'].includes(node.kind)){const a=this.infer(file,c[0],depth+1),b=this.infer(file,c[1],depth+1);if(node.kind==='+'&&a?.name==='String'&&b?.name==='String')result=name('String');else if(a&&b&&numeric(a.name)&&numeric(b.name))result=name(a.name==='Double'||b.name==='Double'?'Double':a.name==='Long'||b.name==='Long'?'Long':'Int');}
  else if(['symbol','From','Member','Index'].includes(node.kind)){const binding=this.resolve(file,node.kind==='Index'?c[0]:node,['variable','property','namespace'],depth+1);if(binding){result=this.type(binding,depth+1);if(result.name==='Func'&&binding.initializer&&!this.assigned(binding))result={...result,callable:this.infer(binding.file,binding.initializer,depth+1)?.callable};}else if(node.kind==='symbol'&&catalog.constants.some(k=>k.name===node.text&&data.loads.has(k.library)))result=name('Int');}
  cached.set(node,result);return result;
 }
 private assigned(binding:Binding){let found=false;const visit=(nodes:Node[])=>{for(const n of nodes){if(n.kind==='Assign'&&n.children[0]?.text===binding.name)found=true;visit(n.children);}};visit(this.file(binding.file)?.syntax.nodes??[]);return found;}
 compatible(expected:TypeInfo,actual:TypeInfo,reference=false){if(expected.name==='Any'||actual.name==='Any')return true;if(expected.args){if(actual.name==='Null')return true;if(actual.name===expected.genericBase)return true;if(!actual.args||actual.genericBase!==expected.genericBase||actual.args.length!==expected.args.length)return false;return expected.args.every((arg,i)=>arg.name===actual.args![i].name);}if(expected.name===actual.name&&(expected.symbol?.type==='TypeParameter'||actual.symbol?.type==='TypeParameter'))return true;if(expected.symbol){if(actual.name==='Null')return expected.symbol.type==='Class';let type=actual.symbol;if(expected.symbol.type==='Struct')return type?.id===expected.symbol.id;for(let depth=0;type&&depth<40;depth++,type=this.base(type))if(type.id===expected.symbol.id)return true;return false;}if(actual.symbol)return false;if(expected.name===actual.name)return true;if(reference)return false;if(numeric(expected.name)&&numeric(actual.name))return true;return actual.name==='Null'&&!['String',...numericTypes].includes(expected.name);}
 references(file:string):Reference[]{const cached=this.refs.get(file);if(cached)return cached;const data=this.file(file);if(!data)return [];const out:Reference[]=[];
  const ref=(node:Node|undefined,role:string,kinds:Kind[])=>{if(!node)return;if(node.kind==='Type'){ref(node.children[0],role,kinds);for(const t of node.children[1].children)type(t);return;}if(node.kind==='From'){selector(node.children[0]);const binding=this.resolve(file,node,kinds);out.push({file,node:node.children[1],symbol:binding,role,dynamicMember:!binding});return;}if(node.kind==='Member'){expr(node.children[1]);const binding=this.resolve(file,node,kinds);out.push({file,node:node.children[0],symbol:binding,role,dynamicMember:!binding});return;}if(node.kind==='symbol'&&!basicTypes.has(node.text)&&!['True','False','Null','Self','Base','Random','Compile'].includes(node.text))out.push({file,node,symbol:this.resolve(file,node,kinds),role});};
  const selector=(node:Node)=>ref(node,'module',['namespace','variable']);
  const type=(node:Node|undefined)=>ref(node,'type',['class']);
  const decl=(binding:Binding)=>out.push({file,node:binding.node,symbol:binding,role:'declaration',declaration:true});
  const expr=(node:Node)=>{const c=node.children;if(data.declarations.has(node))return;
   if(node.kind==='Generic'){expr(c[1]);return;}
   if(node.kind==='Call'){if(c[0]?.text==='Value')expr(c[1]);else ref(c[0],'function',['function']);for(const a of c.at(-1)?.children??[])expr(a);return;}
   if(node.kind==='Function'){ref(c[0],'function',['function']);return;}
   if(node.kind==='New'||node.kind==='IsA'){type(c[0]);for(const n of c.slice(1))expr(n);return;}
   if(node.kind==='Var'||node.kind==='Field'){type(c[0]);for(const n of c.slice(node.kind==='Field'?2:c[1]?.text==='@'?3:2))expr(n);return;}
   if(['Def','Init','Lambda'].includes(node.kind)){const p=node.kind==='Lambda'?1:c.findIndex(n=>n.kind==='parameters');if(node.kind==='Lambda'||node.kind==='Def'&&p>=2)type(c[0]);for(const parameter of parameters(c[p],new Set([...basicTypes,...data.bindings.filter(b=>b.kind==='class').map(b=>b.name)])))type(parameter.typeNode);expr(c.at(-1)!);return;}
   if(node.kind==='Class'||node.kind==='Struct'){if(c[1]?.text==='Extends')type(c[2]);expr(c.at(-1)!);return;}
   if(node.kind==='Export'){for(const n of c[0].children)ref(n,'export',['function','variable','class','namespace']);return;}
   if(node.kind==='Document'){ref(c[0],'document',['function','class','variable','namespace','property']);return;}
   if(node.kind==='Import')return;
   if(node.kind==='For'){for(const i of [3,5])if(c[i])expr(c[i]);if(c[6]?.text==='Step')expr(c[7]);expr(c.at(-1)!);return;}
   if(node.kind==='ForEach'){expr(c[1]);expr(c[2]);return;}
   if(node.kind==='Try'){expr(c[0]);expr(c[4]);return;}
   if(node.kind==='Capture'){for(const pair of c[0].children){ref(pair.children[0],'capture',['variable']);if(pair.children[1])expr(pair.children[1]);}return;}
   if(node.kind==='Target'||node.kind==='Entry')return;
   if(node.kind==='Native'){for(const n of c.at(-1)?.children??[])expr(n);return;}
   if(node.kind==='Compile'){for(const n of c.slice(1))expr(n);return;}
   if(node.kind==='Member'||node.kind==='From'){ref(node,'value',['variable','property','namespace']);return;}
   if(node.kind==='symbol'){if(!['Prefix','Nop','Break','Gap','Exit'].includes(node.text))ref(node,'value',['variable','namespace']);return;}
   for(const n of c)expr(n);
  };
  for(const b of data.bindings)decl(b);for(const n of data.syntax.nodes??[])expr(n);
  this.refs.set(file,out);return out;
 }
 calls(file:string){const hit=this.callChecks.get(file);if(hit)return hit;const data=this.file(file);const out:{node:Node;message:string}[]=[];if(!data?.syntax.ok)return out;
  const check=(call:Node,target:Binding|undefined,args:Node[],constructor=false)=>{if(!target?.params)return;if(target.genericParameters?.length&&!target.genericArguments){out.push({node:call,message:'泛型函数 '+target.name+' 必须用 Call Type '+target.name+' ( 类型实参 ... ) ( 值实参 ... ) 显式实例化'});return;}const params=target.params;if(params.length!==args.length){if(!(target.name==='Load'&&args.length===2)&&!(constructor&&target.type==='Struct'&&args.length===0))out.push({node:call,message:`${target.name} 需要 ${params.length} 个参数，实际 ${args.length} 个`});return;}
   params.forEach((p,i)=>{const actual=this.infer(file,args[i]);const typeSymbol=p.typeNode?this.resolve(target.file,p.typeNode,['class']):undefined;const expected:TypeInfo=p.typeNode?.kind==='Type'?this.applied(target.file,p.typeNode):{...this.textType(target.file,p.type),symbol:typeSymbol??this.textType(target.file,p.type).symbol};if(p.ref){const variable=args[i].kind==='@'?args[i].children[0]:args[i].kind==='Index'?args[i].children[0]:args[i];if(!this.resolve(file,variable,['variable','property'])&&!['Member','Index'].includes(variable.kind)){out.push({node:args[i],message:`${target.name} 参数 ${i+1}（${p.name}）需要可写的 ${p.type} 变量，不能传入常量或计算结果`});return;}}
    if(actual&&!this.compatible(expected,actual,!!p.ref))out.push({node:args[i],message:`${target.name} 参数 ${i+1}（${p.name}）需要 ${p.type}${p.ref?' 引用':''}，实际为 ${actual.name}${p.type==='String'?'；数值转字符串请使用 $':''}`});});
  };
  const typedValue=(expected:TypeInfo,node:Node,exact=false)=>{
   if(expected.genericBase==='List'&&node.kind==='List'){for(const item of node.children[0].children)typedValue(expected.args![0],item,true);return;}
   if(expected.genericBase==='Map'&&node.kind==='Map'){for(const pair of node.children[0].children){typedValue({name:'String'},pair.children[0],true);typedValue(expected.args![1],pair.children[1],true);}return;}
   const actual=this.infer(file,node);if(!actual||actual.name==='Any'||expected.name==='Any')return;
   if(exact&&numeric(expected.name)&&numeric(actual.name)?expected.name!==actual.name:!this.compatible(expected,actual))out.push({node,message:'泛型类型不匹配：需要 '+expected.name+'，实际为 '+actual.name});
  };
  const visit=(nodes:Node[])=>{for(const n of nodes){const c=n.children;
   if(n.kind==='Var'&&c[0]?.kind==='Type'&&c[2])typedValue(this.applied(file,c[0]),c[2]);
   if(n.kind==='Assign'&&c[1]){const type=this.infer(file,c[0]);if(type?.args)typedValue(type,c[1]);}
   if(['MapGet','MapSet','MapHas','MapRemove'].includes(n.kind)){const type=this.infer(file,c[0]);if(type?.genericBase==='Map')typedValue({name:'String'},c[1],true);}
   if(['ListPush','ListSet','MapSet'].includes(n.kind)){const type=this.infer(file,c[0]);const expected=type?.args?.[n.kind==='MapSet'?1:0];const value=c[n.kind==='ListPush'?1:2];if(expected&&value)typedValue(expected,value,true);}
   if(n.kind==='New'&&c[0]?.kind==='Type'){const type=this.applied(file,c[0]);if(type.genericBase==='List')for(const arg of c[1].children)typedValue(type.args![0],arg,true);if(type.genericBase==='Map'&&c[1].children.length)out.push({node:n,message:'带类型的 Map 请使用 Map ( Pair ... ) 初始化'});}
   if(n.kind==='Call'){check(n,c[0]?.text==='Value'?this.infer(file,c[1])?.callable:this.resolve(file,c[0],['function']),c.at(-1)?.children??[]);}if(n.kind==='New'){const t=this.resolve(file,c[0],['class']);if(t){if(t.type==='Struct'){const params=t.body?.bindings.filter(b=>b.kind==='property').map(b=>({name:b.name,type:t.genericParameters&&t.genericArguments?substituteType(b.type,t.genericParameters,t.genericArguments):b.type,typeNode:t.genericArguments?undefined:b.typeNode,node:b.node}))??[];check(n,{...t,params},c[1]?.children??[],true);}else{const init=t.definition.children.at(-1)?.children.map(unwrap).find(n=>n.kind==='Init');check(n,{...t,params:init?parameters(init.children[0],new Set([...basicTypes,...data.bindings.filter(b=>b.kind==='class').map(b=>b.name)])):[]},c[1]?.children??[],true);}}}if(n.kind!=='Code')visit(c);}};visit(data.syntax.nodes??[]);this.callChecks.set(file,out);return out;
 }
}
function unwrap(node:Node):Node{return ['Public','Private','Protected','Override'].includes(node.kind)?unwrap(node.children[0]):node;}
export function visibleBindings(data:FileAnalysis,offset:number){const scopes=[data.root,...data.scopes.values(),...data.bindings.map(b=>b.scope)];let scope:Scope|undefined=scopes.filter(s=>s.start<=offset&&offset<=s.end).sort((a,b)=>(a.end-a.start)-(b.end-b.start))[0]??data.root;const result:Binding[]=[],seen=new Set<string>();while(scope){for(const binding of [...scope.bindings].reverse()){const key=binding.kind+':'+binding.name;if(!seen.has(key)){result.push(binding);seen.add(key);}}scope=scope.parent;}return result;}
const numericTypes=['Int','Long','Double','Bool','Char'];const numeric=(type:string)=>numericTypes.includes(type);
const projects=new WeakMap<SyntaxParser,WeakMap<Map<string,string>,{sources:[string,string][];override:string;project:ProjectAnalysis}>>();
export function projectAnalysis(files:Map<string,string>,parser:SyntaxParser,file?:string,source?:string){parser=cachedParser(parser);let group=projects.get(parser);if(!group){group=new WeakMap();projects.set(parser,group);}const prior=group.get(files),sources=[...files],override=file&&source!==files.get(file)?file+'\0'+source:'';
 if(prior&&prior.override===override&&prior.sources.length===sources.length&&prior.sources.every(([f,s],i)=>sources[i][0]===f&&sources[i][1]===s))return prior.project;
 const content=new Map(sources);if(file&&source!==undefined)content.set(file,source);const project=new ProjectAnalysis(content,parser);group.set(files,{sources,override,project});return project;
}
export interface RenameEdit{file:string;before:string;after:string;count:number}
export function renameTarget(project:ProjectAnalysis,file:string,position:number,end?:number):Binding{
 const source=project.files.get(file);if(source===undefined)throw Error('只能重命名当前项目中的符号');let byte=new TextEncoder().encode(source.slice(0,position)).length;
 if(end!==undefined){const bound=new TextEncoder().encode(source.slice(0,end)).length;let matched:Node|undefined;const find=(nodes:Node[])=>{for(const n of nodes){if(n.start===byte&&n.end===bound)matched=n;find(n.children);}};find(project.file(file)?.syntax.nodes??[]);
  const name=(n:Node):Node|undefined=>{const c=n.children;if(n.kind==='Do')return name(c[0]);if(n.kind==='Var')return c[c[1]?.text==='@'?2:1];if(n.kind==='Def')return c[c.findIndex(n=>n.kind==='parameters')-1];if(['Class','Struct','Import','Member'].includes(n.kind))return c[0];if(n.kind==='Field')return c[1];if(n.kind==='From')return c[1];if(n.kind==='Call')return name(c[c[0]?.text==='Value'?1:0]);if(n.kind==='Function'||n.kind==='New')return name(c[0]);return n.kind==='symbol'?n:undefined;};const token=matched&&name(matched);if(token)byte=token.start;
 }
 const refs=project.references(file),selected=refs.find(r=>r.node.start<=byte&&byte<r.node.end)??refs.find(r=>r.node.end===byte);if(!selected?.symbol)throw Error('请选择可静态解析的变量、函数、类型、模块别名或成员名称');const symbol=project.identity(selected.symbol);if(!project.files.has(symbol.file))throw Error('系统库和运行时符号不能通过项目重命名修改');return symbol;
}
export function renameSymbol(project:ProjectAnalysis,file:string,position:number,name:string,end?:number):{symbol:Binding;edits:RenameEdit[]}{
 if(!/^[\p{L}_][\p{L}\p{N}\p{M}_]*$/u.test(name)||basicTypes.has(name)||catalog.keywords.filter(k=>!['Value','X64','X86','EXE','DLL','To','Step'].includes(k)).includes(name)||['True','False','Null','Self','Base','Random','Compile'].includes(name))throw Error('请输入有效且非关键字的标识符');
 for(const [path]of project.files)if(/\.verysh$/i.test(path)&&!project.file(path)?.syntax.ok)throw Error('请先修复语法，再执行跨文件重命名：'+path);
 const symbol=renameTarget(project,file,position,end);if(symbol.kind==='function'&&!symbol.owner&&(name==='Value'||name==='Load'||[...catalog.native,...catalog.runtime].some(f=>f.name===name)))throw Error('函数新名称与调用语法或库函数冲突');if(symbol.name===name)return {symbol,edits:[]};
 const all=[...project.files.keys()].filter(f=>/\.verysh$/i.test(f)).flatMap(f=>project.references(f));const affected=all.filter(r=>r.symbol&&project.identity(r.symbol).id===symbol.id);const edits:RenameEdit[]=[];const changes=new Map<string,{start:number;end:number}[]>();
 if(['function','property'].includes(symbol.kind)&&all.some(r=>r.dynamicMember&&r.node.text===symbol.name))throw Error('存在无法确定模块或接收者类型的同名成员引用；请先补充类型或使用静态 Import，再重命名');
 for(const [path,text]of project.files){const spans=[...new Map(affected.filter(r=>r.file===path).map(r=>[r.node.start,{start:r.node.start,end:r.node.end}])).values()].sort((a,b)=>a.start-b.start);if(!spans.length)continue;changes.set(path,spans);let after=text;for(const span of [...spans].reverse()){const from=byteToChar(text,span.start),to=byteToChar(text,span.end);after=after.slice(0,from)+name+after.slice(to);}edits.push({file:path,before:text,after,count:spans.length});}
 const content=new Map(project.files);for(const edit of edits)content.set(edit.file,edit.after);const next=new ProjectAnalysis(content,project.parser);const nameBytes=new TextEncoder().encode(name).length;const moved=(path:string,at:number)=>at+(changes.get(path)??[]).filter(c=>c.end<=at).reduce((n,c)=>n+nameBytes-(c.end-c.start),0);
 const ids=new Map<string,string>();for(const path of project.files.keys()){const before=project.file(path);if(!before)continue;for(const b of before.bindings){const after=next.file(path)?.bindings.find(x=>x.node.start===moved(path,b.node.start)&&x.kind===b.kind);if(after)ids.set(b.id,after.id);}}
 for(const path of project.files.keys()){const data=next.file(path);if(!data)continue;for(const b of data.bindings)if(data.bindings.some(other=>other!==b&&other.scope===b.scope&&other.kind===b.kind&&other.name===b.name))throw Error('重命名会造成同一作用域名称冲突：'+path+' / '+b.name);}
 for(const ref of all){const after=next.references(ref.file).find(r=>r.node.start===moved(ref.file,ref.node.start)&&r.role===ref.role);const oldId=ref.symbol?project.identity(ref.symbol).id:undefined,newId=after?.symbol?next.identity(after.symbol).id:undefined;if((oldId?(ids.get(oldId)??oldId):undefined)!==newId)throw Error('新名称会改变其他引用的绑定或产生遮蔽：'+ref.file+' / '+ref.node.text);}
 return {symbol,edits};
}
