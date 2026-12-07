import {cachedParser,derivedAnalysis} from './analysis_cache';
import {fileAnalysis,visibleBindings,projectAnalysis,resolveModuleSource,type Binding} from './semantics';
import type {SyntaxNode,SyntaxResult} from './model';
import {byteToChar} from './model';
import catalog from './generated/catalog.json';
import templates from '../../syntax/nodes.json';
import operators from '../../syntax/operators.json';
import type {PaletteEntry} from './library';
import {applySymbolChoice,genericApplication,spellingChoices,type SymbolKind,type SymbolChoice,type SourceFix} from './symbol_edits';
import {readDocument,walk,text as treeText} from './syntax_tree';
import {formatProblems} from './format_checks';
export const keywords=catalog.keywords;
export interface SymbolInfo{genericParameters?:string[];name:string;kind:string;type:string;params?:{type:string;name:string;ref?:boolean}[];doc?:string;file:string;start:number;from:number;to:number;library?:string}
export interface Issue{from:number;to:number;severity:'error'|'warning';message:string;fixes?:SourceFix[];nodeId?:string;nodeKind?:string;line?:number;column?:number}
export const builtinTypes='Int Long Double Bool Char String Any Error Func Code Artifact Module List Map PythonObject NativeObject'.split(' ');
export type Parser=(s:string)=>SyntaxResult;
export const defaultValue=(type:string,ref=false)=>ref?'Value':type==='String'?'& ""':type==='Bool'?'False':type==='List'?'List ()':type==='Map'?'Map ()':type==='Func'?'Function Handler':['Int','Long','Double','Char'].includes(type)?'0':'Null';
export const nativeSymbols:SymbolInfo[]=catalog.native.map(f=>({...f,kind:'function',type:f.result,file:'lib/'+f.library,start:0,from:0,to:Infinity}));
const builtin:SymbolInfo[]=[{name:'Load',params:[{type:'String',name:'Library'}],result:'Bool',doc:catalog.runtimeDocumentation.Load},...catalog.runtime].map(f=>({...f,type:f.result,kind:'function',file:'runtime',start:0,from:0,to:Infinity}));
function symbolInfo(b:Binding):SymbolInfo{return {genericParameters:b.genericParameters,name:b.name,kind:b.kind,type:b.type,params:b.params?.map(p=>({name:p.name,type:p.type,ref:p.ref})),file:b.file,start:b.node.start,from:b.scope.start,to:b.scope.end,doc:b.doc};}
export function declarations(source:string,file:string,parser:Parser):SymbolInfo[]{const data=fileAnalysis(source,file,parser);return derivedAnalysis(data.syntax,'declarations:'+file,()=>data.syntax.ok?data.bindings.map(symbolInfo):partialDeclarations(source,file,data.syntax,parser));}
// In-progress expressions must not erase symbols already typed in the file.
function partialDeclarations(source:string,file:string,r:SyntaxResult,parser:Parser):SymbolInfo[]{
 const chars=[...source.split('')];for(const t of r.tokens??[])if(t.trivia||t.quoted)for(let i=byteToChar(source,t.start);i<byteToChar(source,t.end);i++)if(chars[i]!=='\n')chars[i]=' ';const masked=chars.join('');const out:SymbolInfo[]=[];
 const add=(m:RegExpMatchArray,name:string,kind:string,type:string,params?:SymbolInfo['params'])=>out.push({name,kind,type,params,file,start:new TextEncoder().encode(source.slice(0,m.index)).length,from:0,to:Infinity});
 for(const m of masked.matchAll(/\b(?:Var|Field)\s+(\w+)\s+(\w+)/g))add(m,m[2],'variable',m[1]);
 for(const m of masked.matchAll(/\bDef\s+(\w+)\s+(\w+)\s*\(([^)]*)\)/g)){const words=m[3].trim().split(/\s+/).filter(Boolean),params=[];for(let i=0;i+1<words.length;i+=2)params.push({type:words[i],name:words[i+1]});add(m,m[2],'function',m[1],params);}
 for(const m of masked.matchAll(/\bImport\s+(\w+)\s+&/g)){const tail=source.slice(m.index!+m[0].length);const value=tail.match(/^\s*("(?:\$[^\n]|[^"\n])*")/);if(value)add(m,m[1],'namespace','& '+value[1]);}
 // Reparse only complete Generic declaration slices with the shared parser.
 // This keeps completion metadata while the final call in a file is unfinished.
 const endOfList=(start:number)=>{let depth=0;for(let i=start;i<masked.length;i++){if(masked[i]==='(')depth++;else if(masked[i]===')'&&!--depth)return i;}return -1;};
 for(const m of masked.matchAll(/\bGeneric\s*\(/g)){
  const start=m.index!,paramsEnd=endOfList(start+m[0].lastIndexOf('('));if(paramsEnd<0)continue;
  let body=paramsEnd+1;while(/\s/.test(masked[body]??'')&&body<masked.length)body++;if(masked[body]!=='(')continue;
  const end=endOfList(body);if(end<0)continue;const piece=cachedParser(parser)('Prefix\n'+source.slice(start,end+1)).nodes?.[1];if(piece?.kind!=='Generic')continue;
  const definition=piece.children[1].children[0];if(!definition)continue;const pi=definition.children.findIndex(n=>n.kind==='parameters'),nameNode=definition.children[definition.kind==='Def'?pi-1:0];if(!nameNode)continue;
  const from=new TextEncoder().encode(source.slice(0,start)).length,definitionAt=from+definition.start-7;for(let i=out.length-1;i>=0;i--)if(out[i].start===definitionAt&&['function','class'].includes(out[i].kind))out.splice(i,1);
  out.push({name:nameNode.text,kind:definition.kind==='Def'?'function':'class',type:definition.kind==='Def'?definition.children[0].text:definition.kind,params:definition.kind==='Def'?params(definition.children[pi]):undefined,genericParameters:piece.children[0].children.map(n=>n.text),file,start:definitionAt,from:0,to:Infinity});
 }
 return out;
}
function paramNodes(n?:SyntaxNode){const out:{type:string;name:SyntaxNode}[]=[];const c=n?.children??[];let i=0;const selector=(depth=0):string=>{if(depth>64||i>=c.length)return '';const head=c[i++].text;return head==='From'?'From '+selector(depth+1)+' '+(c[i++]?.text??''):head;};while(i<c.length){let type=c[i++]?.text;if(type==='From')type+=' '+selector()+' '+(c[i++]?.text??'');if(c[i])out.push({type,name:c[i++]});}return out;}

function params(n?:SyntaxNode){return paramNodes(n).map(p=>({type:p.type,name:p.name.text}));}
export const resolveModule=resolveModuleSource;
function exported(source:string,parser:Parser){return new Set((cachedParser(parser)(source).nodes??[]).filter(n=>n.kind==='Export').flatMap(n=>n.children[0]?.children.map(c=>c.text)??[]));}
export function resolveSelector(selector:string,source:string,file:string,files:Map<string,string>,parser:Parser){const analysis=projectAnalysis(files,parser,file,source),parsed=cachedParser(parser)(selector);if(!parsed.ok||parsed.nodes?.length!==1)return;const binding=analysis.resolve(file,parsed.nodes[0],['namespace']),module=binding&&analysis.imported(binding);return module?{file:module.file,source:module.source}:undefined;}
export function moduleSymbols(selector:string,source:string,file:string,files:Map<string,string>,parser:Parser){const module=resolveSelector(selector,source,file,files,parser);if(!module)return [];const names=exported(module.source,parser);return declarations(module.source,module.file,parser).filter(s=>s.from===0&&names.has(s.name));}
export function visible(source:string,file:string,at:number,parser:Parser){const b=new TextEncoder().encode(source.slice(0,at)).length;const data=fileAnalysis(source,file,parser);const local=data.syntax.ok?visibleBindings(data,b).map(symbolInfo):declarations(source,file,parser).filter(s=>s.from<=b&&b<=s.to);const loaded=data.syntax.ok?data.loads:new Set([...source.matchAll(/Call\s+Load\s*\(\s*&\s*"([^"]+)"/g)].map(m=>m[1]));const constants:SymbolInfo[]=catalog.constants.filter(c=>loaded.has(c.library)).map(c=>({...c,kind:'constant',type:'Int',file:'lib/'+c.library,start:0,from:0,to:Infinity}));return [...local,...constants,...builtin,...nativeSymbols.filter(s=>loaded.has(s.library!))];}
export function completionOptions(source:string,file:string,at:number,files:Map<string,string>,parser:Parser){const before=source.slice(0,at);const module=before.match(/(?:Call|Function)\s+From\s+([^()\n]*)$/);if(module){const parts=module[1].trim().split(/\s+/).filter(Boolean);let levels=0;while(parts[levels]==='From')levels++;const needed=levels*2+1;if(parts.length>=needed){const selector=parts.slice(0,needed).join(' ');return moduleSymbols(selector,source,file,files,parser).filter(s=>s.kind==='function').map(s=>({label:s.name,type:s.kind,detail:signature(s),info:s.doc??''}));}if(parts.length>levels){const known=parts.slice(levels),selector='From '.repeat(Math.max(0,known.length-1))+known.join(' ');return moduleSymbols(selector,source,file,files,parser).filter(s=>s.kind==='namespace').map(s=>({label:s.name,type:s.kind,detail:'子库',info:s.doc??''}));}}

 const typeTarget=/(?:Call|Function)\s+Type\s+\w*$/.test(before);const call=typeTarget||/(?:Call|Function)\s+\w*$/.test(before);const symbols=visible(source,file,at,parser).filter(s=>!call||s.kind==='function');const result=symbols.map(s=>({label:s.name,type:s.kind,detail:signature(s),info:s.doc??'',...(s.genericParameters?.length&&!typeTarget?{apply:genericApplication(s.name,s.genericParameters)}:{})}));if(!call)result.push(...keywords.map(label=>({label,type:'keyword',detail:'VerySh',info:templates.find(t=>t.source.startsWith(label+' '))?.source??''})));return [...new Map(result.map(s=>[s.label,s])).values()];}
export function signature(s:SymbolInfo){const prefix=s.genericParameters?.length?'Generic ( '+s.genericParameters.join(' ')+' ) · ':'';return prefix+( s.params?`${s.type} ${s.name} ( ${s.params.map(p=>p.type+' '+p.name).join(' ')} )`:s.type+' '+s.name);}
export function symbolChoices(source:string,file:string,at:number,files:Map<string,string>,parser:Parser,kind:SymbolKind,options:{selector?:string;declaration?:boolean;entries?:PaletteEntry[]}={}):SymbolChoice[]{
 parser=cachedParser(parser);const locals=visible(source,file,at,parser).sort((a,b)=>b.from-a.from||a.to-b.to),out:SymbolChoice[]=[];
 const add=(s:SymbolInfo,value=s.name,dependency?:SymbolChoice['dependency'])=>out.push({id:kind+':'+value+':'+(dependency?.path??dependency?.load??s.file),label:s.name,value,kind,detail:signature(s)+(s.library?' · '+s.library:''),help:s.doc,dependency,arity:s.params?.length,genericParameters:s.genericParameters});
 if(options.declaration){for(const s of locals.filter(s=>s.file===file&&(kind==='function'?s.kind==='function':kind==='type'?s.kind==='class':['variable','property'].includes(s.kind))))add(s);return out;}
 if(kind==='module'){for(const s of options.selector?moduleSymbols(options.selector,source,file,files,parser):locals)if(s.kind==='namespace')add(s);return out;}
 if(kind==='function'){
  if(options.selector)for(const s of moduleSymbols(options.selector,source,file,files,parser))if(s.kind==='function')add(s,'From '+options.selector+' '+s.name);
  for(const s of locals)if(s.kind==='function')add(s,s.name,s.library?{load:s.library}:undefined);
  const shadowed=new Set(locals.filter(s=>s.file===file&&s.kind==='function').map(s=>s.name));
  for(const entry of options.entries??palette(parser,files,file)){if(!/^(?:库\s*\/|运行时$|当前文件$|项目模块\s*\/)/.test(entry.category??''))continue;const parsed=parser(entry.source);let node=parsed.nodes?.[0];if(node?.kind==='Do')node=node.children[0];if(node?.kind!=='Call'||node.children[0]?.text==='Value'||shadowed.has(node.children[0]?.text)&&entry.dependency)continue;const head=node.children[0];out.push({id:'function:'+head.text+':'+(entry.dependency?.path??entry.dependency?.load??''),label:head.kind==='From'?head.children[1].text:head.text,value:head.text,kind,detail:(entry.category??'')+' · '+(entry.help?.split('\n')[0]??head.text),help:entry.help,dependency:entry.dependency,arity:node.children.at(-1)?.children.length});}
 }else if(kind==='variable'){
  for(const s of locals)if(['variable','property','constant','namespace'].includes(s.kind))add(s);
  for(const c of catalog.constants)out.push({id:'constant:'+c.library+':'+c.name,label:c.name,value:c.name,kind,detail:'Int · '+c.library,help:c.doc,dependency:{load:c.library}});
 }else{
  for(const name of builtinTypes)out.push({id:'type:'+name,label:name,value:name,kind,genericParameters:name==='List'?['T']:name==='Map'?['K','V']:undefined,detail:'基础类型',help:(catalog.syntaxDocumentation as Record<string,string>)[name]});
  for(const s of locals)if(s.kind==='class')add(s);
  const imported=(selector:string,depth=0)=>{if(depth>4)return;for(const s of moduleSymbols(selector,source,file,files,parser)){if(s.kind==='class')add(s,'From '+selector+' '+s.name);if(s.kind==='namespace')imported('From '+selector+' '+s.name,depth+1);}};
  for(const s of locals)if(s.kind==='namespace')imported(s.name);
  for(const [path,body]of files){if(path===file||!path.endsWith('.verysh'))continue;const exports=exported(body,parser),base=path.split('/').at(-1)!.replace(/\.verysh$/,'').replace(/[^\p{L}\p{N}_]/gu,'_').replace(/^[^\p{L}_]/u,'_')||'Module';const from=file.split('/').slice(0,-1),to=path.split('/');while(from[0]&&from[0]===to[0]){from.shift();to.shift();}const relative='../'.repeat(from.length)+to.join('/');for(const s of declarations(body,path,parser))if(s.kind==='class'&&s.from===0&&exports.has(s.name))add(s,'From '+base+' '+s.name,{path:relative,alias:base});}
 }
 const unique=new Map<string,SymbolChoice>();for(const choice of out){let key=choice.kind+':'+choice.value+':'+(choice.dependency?.load??choice.dependency?.path??'');if(choice.value.startsWith('From ')){const node=parser(choice.value).nodes?.[0];if(node?.kind==='From'){const module=choice.dependency?.path?resolveModule(choice.dependency.path,file,files):resolveSelector(node.children[0].text,source,file,files,parser);if(module)key=choice.kind+':'+module.file+':'+node.children[1].text;}}if(!unique.has(key))unique.set(key,choice);}return [...unique.values()];
}
export function issues(source:string,file:string,files:Map<string,string>,parser:Parser):Issue[]{return projectAnalysis(files,parser,file,source).memo('issues:'+file,()=>computeIssues(source,file,files,parser));}
function computeIssues(source:string,file:string,files:Map<string,string>,parser:Parser):Issue[]{parser=cachedParser(parser);const r=parser(source);if(!r.ok){if(r.diagnostics?.length)return r.diagnostics.map(d=>{const from=byteToChar(source,Math.max(0,d.start)),end=byteToChar(source,Math.max(d.start,d.end)),unit=(source.codePointAt(from)??0)>0xffff?2:1;return {from,to:Math.min(source.length,Math.max(end,from+unit)),severity:'error' as const,message:d.message,nodeId:d.node_id,nodeKind:d.kind,line:d.line,column:d.column};});const line=Number(r.error?.match(/^(\d+):/)?.[1]??0);let from=0;if(line)from=source.split('\n').slice(0,line-1).join('\n').length+(line>1?1:0);else{const stack:number[]=[];let quoted=false,comment=false,block=false;for(let i=0;i<source.length;i++){const ch=source[i];if(comment){if(ch==='\n')comment=false;continue;}if(quoted){if(ch==='$')i++;else if(ch==='"')quoted=false;continue;}if(source.slice(i,i+2)==='##'){block=!block;i++;continue;}if(block)continue;if(ch==='#'){comment=true;continue;}if(ch==='"'){quoted=true;continue;}if(ch==='('||ch==='[')stack.push(i);else if(ch===')'||ch===']'){if(!stack.length){from=i;break;}stack.pop();}}from=stack.at(-1)??(r.error?.includes('end')?byteToChar(source,r.tokens?.filter(t=>!t.trivia).at(-1)?.start??source.length):from);}return [{from,to:Math.min(source.length,from+1),severity:'error',message:r.error??'语法错误'}];}
 const semantic=projectAnalysis(files,parser,file,source);const result:Issue[]=[];const locals=declarations(source,file,parser);const external=visible(source,file,0,parser).filter(s=>s.file!==file);const issue=(n:SyntaxNode,message:string,severity:'error'|'warning'='error',fixes?:SourceFix[])=>result.push({from:byteToChar(source,n.start),to:byteToChar(source,n.end),message,severity,fixes});
 for(const diagnostic of r.generic_diagnostics??[])result.push({from:byteToChar(source,diagnostic.start),to:byteToChar(source,diagnostic.end),message:diagnostic.message,severity:'error'});
 let entries:PaletteEntry[]|undefined;const choiceCache=new Map<string,SymbolChoice[]>();
 const fixes=(n:{start:number;end:number;text:string},kind:SymbolKind,items?:SymbolChoice[])=>{const key=kind+'|'+locals.filter(s=>s.from<=n.start&&n.start<=s.to).map(s=>s.kind+':'+s.name+':'+s.start).join(','),choices=items??choiceCache.get(key)??symbolChoices(source,file,byteToChar(source,n.start),files,parser,kind,kind==='function'?{entries:entries??=palette(parser,files,file)}:{});if(!items)choiceCache.set(key,choices);const out:SourceFix[]=[];for(const c of spellingChoices(choices,n.text)){try{const next=applySymbolChoice(source,byteToChar(source,n.start),byteToChar(source,n.end),c,parser);if(next!==source)out.push({label:'改为 '+c.value+(c.dependency?.load?'，加载 '+c.dependency.load:c.dependency?.path?'，导入 '+c.dependency.path:''),source:next,expected:source,file});}catch{}}return out;};
 const visit=(nodes:SyntaxNode[],loop=0,fn=0)=>{for(const n of nodes){const c=n.children;const available=[...visibleBindings(fileAnalysis(source,file,parser),n.start).map(symbolInfo),...external];
  if((n.text==='Break'||n.text==='Gap')&&!loop)issue(n,'此控制语句必须位于循环内');
  if(n.kind==='Return'&&!fn)issue(n,'Return 必须位于函数或闭包内');
  if(n.kind==='Import'){const path=c[1]?.text.match(/^&\s*"(.*)"$/)?.[1];if(path&&!resolveModule(path,file,files))issue(c[1],'未找到项目模块：'+path,'warning');}
  if(n.kind==='Call'){let target:SymbolInfo|undefined;const head=c[0];if(head?.kind==='Type'){const binding=semantic.resolve(file,head,['function']);if(binding)target=symbolInfo(binding);}else if(head?.kind==='From'){const members=moduleSymbols(head.children[0].text,source,file,files,parser);target=members.find(s=>s.kind==='function'&&s.name===head.children[1].text);if(!target&&!['Any','Module'].includes(semantic.infer(file,head.children[0])?.name??'')){const member=head.children[1],choices=members.filter(s=>s.kind==='function').map(s=>({id:s.name,label:s.name,value:s.name,kind:'function' as const,detail:signature(s),help:s.doc}));issue(member,'未解析模块函数 '+member.text,'warning',fixes(member,'function',choices));}}else if(head?.kind==='symbol'&&head.text!=='Value'){target=available.find(s=>s.name===head.text&&s.kind==='function');if(!target){const matches=[...available.filter(s=>s.kind==='function'),...nativeSymbols].filter(s=>s.name.toLowerCase()===head.text.toLowerCase()),candidate=matches.find(s=>s.name===head.text)??matches[0];let message='未解析函数 '+head.text;if(candidate){if(candidate.name!==head.text)message+='；是否指 '+candidate.name+'？函数名区分大小写';if(candidate.library&&!available.some(s=>s.name===candidate.name&&s.library===candidate.library))message+='；先添加 Do Call Load ( & "'+candidate.library+'" )';}else message+='；请检查名称或加载对应库';const actions=fixes(head,'function');if(!candidate&&actions.length)message+='；建议 '+actions[0].label;issue(head,message,'warning',actions);}}const args=c.at(-1)?.children??[];if(target?.library==='io'&&['Format','FormatMap'].includes(target.name)){
    const typeOf=(value:SyntaxNode):string|undefined=>value.kind==='&'?'String':value.kind==='number'?(/[.eE]/.test(value.text)?'Double':'Int'):['List','Map'].includes(value.kind)?value.kind:['True','False'].includes(value.text)?'Bool':value.text==='Null'?'Null':value.kind==='symbol'?available.find(s=>s.name===value.text&&['variable','property','constant'].includes(s.kind))?.type:undefined;
    for(const problem of formatProblems(target.name,args,r,typeOf,false))issue(problem.node,problem.message);
   }}
  if(n.kind==='Assign'&&c[0]?.kind==='symbol'&&!available.some(s=>s.name===c[0].text))issue(c[0],'赋值目标未定义：'+c[0].text,'error',fixes(c[0],'variable'));
  if(n.kind==='Var'&&c[2]){const inferred=c[2].kind==='number'?'Int':c[2].kind==='&'&&c[2].children[0]?.kind==='string'?'String':['True','False'].includes(c[2].text)?'Bool':undefined;if(inferred&&['Int','Long','Double','Bool','String'].includes(c[0].text)&&((c[0].text==='String')!==(inferred==='String')))issue(c[2],`初始化值 ${inferred} 与 ${c[0].text} 不匹配`);}
  if(n.kind==='Code')continue;
  visit(c,['For','ForEach','While'].includes(n.kind)?loop+1:['Def','Lambda'].includes(n.kind)?0:loop,['Def','Lambda','Init'].includes(n.kind)?fn+1:fn);
 }};visit(r.nodes??[]);
 for(const problem of semantic.calls(file))issue(problem.node,problem.message);
 const codeRanges:{start:number;end:number}[]=[];const quoted=(nodes:SyntaxNode[])=>{for(const n of nodes){if(n.kind==='Code')codeRanges.push(n);else quoted(n.children);}};quoted(r.nodes??[]);
 try{walk(readDocument(r).root,(node,parent,index,context)=>{
  if(node.kind!=='symbol'||!parent||codeRanges.some(range=>range.start<=node.start&&node.end<=range.end))return;
  const name=treeText(node),from=byteToChar(source,node.start),to=byteToChar(source,node.end);if(result.some(d=>d.from===from&&d.to===to))return;
  const available=[...visibleBindings(fileAnalysis(source,file,parser),node.start).map(symbolInfo),...external];let kind:SymbolKind|undefined;
  if(context.role==='type'){if(builtinTypes.includes(name)||available.some(s=>s.kind==='class'&&s.name===name))return;kind='type';}
  else if(context.role==='expression'&&!['True','False','Null','Random','Self','Base'].includes(name)){if(available.some(s=>['variable','property','constant','namespace'].includes(s.kind)&&s.name===name))return;kind='variable';}
  else if(context.role==='selector'&&parent.kind==='Function'){if(available.some(s=>s.kind==='function'&&s.name===name))return;kind='function';}
  if(kind)issue({start:node.start,end:node.end,text:name,kind:'symbol',id:node.id,children:[]},'未解析'+(kind==='type'?'类型':kind==='function'?'函数':'变量')+' '+name,'warning',fixes({start:node.start,end:node.end,text:name},kind));
 });}catch{}
 for(const s of locals){if(locals.some(t=>t!==s&&t.name===s.name&&t.from===s.from&&t.start<s.start))result.push({from:byteToChar(source,s.start),to:byteToChar(source,s.start)+s.name.length,severity:'warning',message:'同一作用域重复定义：'+s.name});}return result;
}
export function palette(parser:Parser,files:Map<string,string>,active:string){return projectAnalysis(files,parser).memo('palette:'+active,()=>computePalette(parser,files,active));}
function computePalette(parser:Parser,files:Map<string,string>,active:string){parser=cachedParser(parser);const list:PaletteEntry[]=[...templates,...operators.map(op=>({label:op,source:`${op} 1 2`,category:'语言 / 运算符'})),...builtin.map(f=>({label:f.name,source:`Call ${f.name} ( ${f.params!.map(p=>defaultValue(p.type)).join(' ')} )`,category:'运行时',help:signature(f)+'\n'+(f.doc??'')}))];
 for(const lib of new Set(nativeSymbols.map(f=>f.library!)))list.push({label:'加载 '+lib,source:`Do Call Load ( & "${lib}" )`,category:'库 / 原生 / '+lib});
 for(const f of nativeSymbols)list.push({label:f.name,source:`Call ${f.name} ( ${f.params!.map(p=>defaultValue(p.type,p.ref)).join(' ')} )`,category:'库 / 原生 / '+f.library,help:signature(f)+'\n'+(f.doc??''),dependency:{load:f.library}});
 for(const [path,source]of Object.entries(catalog.modules)){const alias=(path.includes('sample_cpp')?'Cpp':(path.endsWith('/module.verysh')?path.split('/').at(-2)!:path.split('/').at(-1)!.replace('.verysh','')));const category='库 / '+path.replace('/module.verysh','').replace('.verysh','');list.push({label:'导入 '+alias,source:`Import ${alias} & "${path}"`,category});const exports=new Set((parser(source).nodes??[]).filter(n=>n.kind==='Export').flatMap(n=>n.children[0].children.map(c=>c.text)));for(const f of declarations(source,path,parser).filter(s=>s.params&&s.from===0&&exports.has(s.name)))list.push({label:f.name,source:`Call From ${alias} ${f.name} ( ${f.params!.map(p=>defaultValue(p.type)).join(' ')} )`,category,help:signature(f)+'\n'+(f.doc??''),dependency:{path,alias}});}
 // Exported submodules may live outside their parent directory (Python/OpenAI).
 for(const [path,source]of Object.entries(catalog.modules).filter(([path])=>path.endsWith('/module.verysh'))){
  const parent=path.slice(0,-'/module.verysh'.length),alias=parent.split('/').at(-1)!;
  const exportedNames=exported(source,parser);
  for(const child of declarations(source,path,parser).filter(s=>s.kind==='namespace'&&exportedNames.has(s.name))){
   const target=child.type.match(/^&\s*"(.*)"$/)?.[1],module=target?resolveModule(target,path,files):undefined;
   if(!module||module.file.startsWith(parent+'/'))continue;
   const names=exported(module.source,parser);
   for(const f of declarations(module.source,module.file,parser).filter(s=>s.params&&s.from===0&&names.has(s.name)))list.push({label:f.name,source:`Call From From ${alias} ${child.name} ${f.name} ( ${f.params!.map(p=>defaultValue(p.type)).join(' ')} )`,category:'库 / '+parent+' / '+child.name,help:signature(f)+'\n'+(f.doc??''),dependency:{path:parent,alias}});
  }
 }
 for(const f of declarations(files.get(active)??'',active,parser).filter(s=>s.params&&s.from===0))list.push({label:f.name,source:`Call ${genericApplication(f.name,f.genericParameters)} ( ${f.params!.map(p=>defaultValue(p.type)).join(' ')} )`,category:'当前文件'});
 for(const c of catalog.constants)list.push({label:c.name,source:c.name,category:'库 / 原生 / '+c.library,help:'Int '+c.name+'\n'+c.doc,dependency:{load:c.library}});
 const projectSource=files.get(active)??'';
 const addModule=(selector:string,title:string,depth=0)=>{if(depth>8)return;for(const f of moduleSymbols(selector,projectSource,active,files,parser)){if(f.params)list.push({label:f.name,source:`Call From ${selector} ${f.name} ( ${f.params.map(p=>defaultValue(p.type)).join(' ')} )`,category:'项目模块 / '+title,help:signature(f)+'\n'+(f.doc??'')});else if(f.kind==='namespace')addModule('From '+selector+' '+f.name,title+' / '+f.name,depth+1);}};
 for(const s of declarations(projectSource,active,parser).filter(s=>s.from===0&&!s.params)){if(s.kind==='variable')list.push({label:s.name,source:s.name,category:'当前文件'});if(s.kind==='class')list.push({label:'New '+s.name,source:`New ${genericApplication(s.name,s.genericParameters)} ()`,category:'当前文件'});if(s.kind==='namespace')addModule(s.name,s.name);}
 // A call has one palette entry. Its destination inserts a real Do parent
 // when used as a statement, so a second "execute" template is redundant.
 return [...new Map(list.map(t=>[t.category+':'+t.source,t])).values()];
}
