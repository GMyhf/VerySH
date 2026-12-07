import type {Shape,SyntaxResult} from './model';
import {documentShape,render} from './model';
import type {Dependency} from './library';
export type Role='any'|'expression'|'statement'|'type'|'name'|'string'|'keyword'|'selector'|'args'|'body'|'params'|'names'|'options'|'option'|'indices'|'types'|'typeparams';
export interface Slot {role:Role;label:string;binding?:'variable'|'function'|'module'|'type'|'member';words?:string[]}
export interface TreeNode extends Shape {uid:string;children:TreeNode[];help?:string;dependency?:Dependency;draft?:string;originRole?:Role}
export interface TreeState {root:TreeNode;loose:{node:TreeNode;x:number;y:number;width?:number}[];trash?:TreeNode[];x:number;y:number;compact:boolean}
let serial=Date.now();
export const clone=<T>(value:T):T=>JSON.parse(JSON.stringify(value));
export const text=(n:Shape)=>render(clone(n));
export const listNode=(n:Shape)=>['list','parameters','indices','Prefix'].includes(n.kind);
export const leafNode=(n:Shape)=>!n.children.length&&!listNode(n);
export function makeTree(shape:Shape):TreeNode{return {...clone(shape),uid:'tree-'+(++serial),children:shape.children.map(makeTree)};}
export const hole=()=>makeTree({id:'missing',kind:'empty',segments:[''],children:[],start:0,end:0});
const statementKinds=new Set('Generic Var Assign Def Class Struct Import Export Document Library Do Return Throw If For While ForEach Try Scope Field Public Private Protected Override Init'.split(' '));
export function statement(n:Shape){return statementKinds.has(n.kind)||['Nop','Break','Gap','Exit'].includes(text(n))||n.kind==='Compile'&&n.children.length===1;}
const special=new Set('Prefix Generic Type Def Init Lambda Class Struct Var Field For Try ForEach If While Scope Code Import Export Library Document Assign Do Return Throw Call From Member New IsA Function Native Compile List Map ParseCode Int Long Bool Char Double String Any Error'.split(' '));
export function expression(n:Shape){return n.kind!=='Type'&&!statement(n)&&!listNode(n)&&n.kind!=='string'&&!['Output','Target','Entry','Capture','empty','invalid'].includes(n.kind)&&!(n.kind==='symbol'&&special.has(text(n)));}
export function slot(parent:TreeNode,index:number,context:Role='any'):Slot{
 const e=(label='表达式'):Slot=>({role:'expression' as const,label}),name=(label:string,binding?:Slot['binding']):Slot=>({role:'name' as const,label,binding}),type:Slot={role:'type' as const,label:'类型'},body:Slot={role:'body' as const,label:'正文'},args:Slot={role:'args' as const,label:'实参列表'},params:Slot={role:'params' as const,label:'形参列表'},names:Slot={role:'names' as const,label:'名称列表'},word=(label:string,words:string[]):Slot=>({role:'keyword' as const,label,words});
 if(parent.kind==='Prefix'||context==='body')return {role:'statement' as const,label:'语句 '+(index+1)};
 if(listNode(parent)){if(context==='typeparams')return name('名称','type');if(context==='types')return type;if(context==='names'&&parent.originRole==='type')return name('类型参数','type');if(context==='params')return index%2?name('形参名称','variable'):type;if(context==='names')return name('名称');if(context==='options')return {role:'option' as const,label:'选项 '+(index+1)};return e('第 '+(index+1)+' 项');}
 switch(parent.kind){
  case 'Generic':return index===0?{role:'typeparams',label:'类型参数',binding:'type'}:body;
  case 'Type':return index===0?name(context==='selector'?'函数名称':'类型名称',context==='selector'?'function':'type'): {role:'types',label:'类型实参'};
  case 'Var':return index===0?type:parent.children[1]&&text(parent.children[1])==='@'?[type,word('数组声明',['@']),name('变量名称','variable'),{role:'indices' as const,label:'维度列表'}][index]??e():index===1?name('变量名称','variable'):e('初值');
  case 'Def':return index===0?type:index===parent.children.length-1?body:parent.children[index].kind==='parameters'||parent.children[index].kind==='list'?params:name('函数名称','function');
  case 'Lambda':return [type,params,{role:'names' as const,label:'捕获列表'},body][index]??e();
  case 'Init':return index===0?params:body;
  case 'Class':case 'Struct':return index===0?name('类型名称','type'):index===parent.children.length-1?body:index===1?word('继承',['Extends']):type;
  case 'Field':return index===0?type:name('字段名称','member');
  case 'Call':return text(parent.children[0])==='Value'?[word('调用方式',['Value']),e('函数值'),args][index]??e():index===0?{role:'selector' as const,label:'函数选择'}:args;
  case 'From':return index===0?{role:'selector' as const,label:'模块选择',binding:'module'}:name('模块成员',context==='type'?'type':context==='selector'?'function':undefined);
  case 'Member':return index===0?name('成员名称','member'):e('对象');
  case 'Function':return {role:'selector' as const,label:'函数选择'};
  case 'Import':return index===0?name('模块名称','module'):e('模块路径');
  case 'Document':return index===0?name('文档主题'):e('文档内容');
  case 'Export':return names;
  case 'For':if(index===0)return type;if(index===1)return name('循环变量','variable');if(index===parent.children.length-1)return body;return index===2?word('起点',['From']):index===4?word('终点',['To']):index===6?word('步长',['Step']):e('循环边界');
  case 'ForEach':return [names,e('容器'),body][index]??e();
  case 'If':return index===0?e('条件'):{role:'body' as const,label:index===1?'条件成立':'否则'};
  case 'While':return index===0?e('条件'):body;
  case 'Try':return [{role:'body' as const,label:'尝试'},word('捕获',['Catch']),type,name('异常变量','variable'),{role:'body' as const,label:'捕获正文'}][index]??e();
  case 'Scope':case 'Code':return body;
  case 'Public':case 'Private':case 'Protected':case 'Override':return {role:'statement' as const,label:'成员定义'};
  case 'New':return index===0?type:args;
  case 'IsA':return index===0?type:e('对象');
  case 'Native':return index===0?word('绑定后端',['Cpp','Python','System']):args;
  case 'Compile':return parent.children.length===1?word('编译头',['True','False']):[word('产物',['DLL','EXE']),e('代码值'),{role:'options' as const,label:'编译选项'}][index]??e();
  case 'Target':return word('目标',['X64','X86']);
  case 'Entry':return name('入口','function');
  case 'Capture':return args;
  case 'List':case 'Map':return args;
  case 'Index':return index===0?e('数组'):{role:'indices' as const,label:'索引列表'};
  case '&':return parent.children.length===1?{role:'string' as const,label:'字符串文本'}:e('操作数 '+(index+1));
  case 'Return':return e('返回值');
  case 'Assign':return e(index===0?'赋值目标':'值');
  default:return e('操作数 '+(index+1));
 }
}
export function accepts(s:Slot,n:TreeNode){if(n.kind==='empty'||n.kind==='invalid')return false;switch(s.role){case 'expression':return expression(n);case 'statement':return statement(n)||expression(n);case 'type':return ['symbol','From','Type'].includes(n.kind);case 'name':return n.kind==='symbol'&&/^[\p{L}_][\p{L}\p{N}_]*$/u.test(text(n));case 'selector':return ['symbol','From','Member','Type'].includes(n.kind);case 'string':return n.kind==='string';case 'keyword':return n.kind==='symbol'&&(!s.words||s.words.includes(text(n)));case 'args':case 'body':case 'params':case 'names':case 'options':case 'types':case 'typeparams':return ['list','parameters'].includes(n.kind);case 'indices':return n.kind==='indices';case 'option':return ['Output','Target','Entry','Capture'].includes(n.kind);default:return true;}}
export function asSlot(s:Slot,node:TreeNode){if(!accepts(s,node))throw Error(s.label+'不能接入此节点');if(s.role==='statement'&&!statement(node)){const wrapper=makeTree({id:'do',kind:'Do',segments:['Do ',''],children:[],start:0,end:0});wrapper.children=[node];return wrapper;}return node;}
export function readNode(source:string,s:Slot,parse:(source:string)=>SyntaxResult):TreeNode{
 let wrapper='Prefix\n',extract=(nodes:Shape[])=>nodes[1];
 if(s.role==='expression'){wrapper+='Do '+source;extract=ns=>ns[1]?.children[0];}
 else if(s.role==='type'){wrapper+='Var '+source+' __Name 0';extract=ns=>ns[1]?.children[0];}
 else if(s.role==='name'){wrapper+='Var Int '+source+' 0';extract=ns=>ns[1]?.children[1];}
 else if(s.role==='string'){wrapper+='Do & '+source;extract=ns=>ns[1]?.children[0]?.children[0];}
 else if(s.role==='selector'){wrapper+='Do Call '+source+' ()';extract=ns=>ns[1]?.children[0]?.children[0];}
 else if(s.role==='args'){wrapper+='Do Call __F '+source;extract=ns=>ns[1]?.children[0]?.children.at(-1)!;}
 else if(s.role==='params'){wrapper+='Def Int __F '+source+' ()';extract=ns=>ns[1]?.children[2];}
 else if(s.role==='types'){wrapper+='Var Type List '+source+' __Name List ()';extract=ns=>ns[1]?.children[0]?.children[1];}
 else if(s.role==='typeparams'){wrapper+='Generic '+source+' ( Struct __Type () )';extract=ns=>ns[1]?.children[0];}
 else if(s.role==='names'){wrapper+='Export '+source;extract=ns=>ns[1]?.children[0];}
 else if(s.role==='body'){wrapper+='Scope '+source;extract=ns=>ns[1]?.children[0];}
 else if(s.role==='options'){wrapper+='Do Compile DLL __Unit '+source;extract=ns=>ns[1]?.children[0]?.children[2];}
 else if(s.role==='option'){wrapper+='Do Compile DLL __Unit ( '+source+' )';extract=ns=>ns[1]?.children[0]?.children[2]?.children[0];}
 else if(s.role==='indices'){wrapper+='Do __Array '+source;extract=ns=>ns[1]?.children[0]?.children[1];}
 else wrapper+=source;
 let result=parse(wrapper);if(s.role==='keyword'||s.role==='any'&&!result.ok){const ts=result.tokens?.filter(t=>!t.trivia).slice(1);if(ts?.length===1&&!ts[0].quoted){const n=makeTree({id:'atom',kind:'symbol',segments:[source.trim()],children:[],start:0,end:0});if(accepts(s,n))return n;}}
 if(!result.ok)throw Error(result.error??'前缀语法不完整');const nodes=documentShape(result).children,n=extract(nodes);if(nodes.length!==2||!n||text(n).trim()!==source.trim())throw Error('请填写恰好一个'+s.label+'，不附加其它节点');const value=makeTree(n);if(!accepts(s,value))throw Error('此位置需要'+s.label);return asSlot(s,value);
}
// 工具箱片段必须在所属语法上下文解析，不能让编译选项变成全局保留字。
export function templateNode(source:string,parse:(source:string)=>SyntaxResult):TreeNode{
 let wrapped=source,extract=(nodes:Shape[])=>nodes[0];
 if(/^\s*Pair\s+\S/.test(source)){wrapped='Prefix\nDo Map ( '+source+' )';extract=ns=>ns[1]?.children[0]?.children[0]?.children[0];}
 else if(/^\s*(?:Output|Target|Entry|Capture)\s+\S/.test(source)){wrapped='Prefix\nDo Compile DLL __Unit ( '+source+' )';extract=ns=>ns[1]?.children[0]?.children[2]?.children[0];}
 const result=parse(wrapped);if(!result.ok)throw Error(result.error??'积木片段无效');const n=extract(documentShape(result).children);
 if(!n||text(n).trim()!==source.trim())throw Error('请选择恰好一个积木节点');return makeTree(n);
}
export function readDocument(result:SyntaxResult):TreeState{const doc=documentShape(result),prefix=doc.children.findIndex(n=>n.kind==='symbol'&&text(n)==='Prefix');if(prefix<0)throw Error('文件必须以 Prefix 开头');if(prefix>0&&doc.children.slice(0,prefix).some(n=>n.kind!=='Compile'))throw Error('Prefix 前存在不支持的内容');if(doc.children.slice(prefix+1).some(n=>n.kind==='symbol'&&text(n)==='Prefix'))throw Error('每个文件只能有一个 Prefix');const header=doc.children.slice(0,prefix+1).map((n,i)=>doc.segments[i]+text(n)).join('');const root=makeTree({id:'program',kind:'Prefix',segments:[header+(doc.segments[prefix+1]??'\n'),...doc.segments.slice(prefix+2)],children:doc.children.slice(prefix+1),start:0,end:0});if(!root.children.length)root.segments=[header+(doc.segments.at(-1)??'\n')];return {root,loose:[],x:20,y:20,compact:true};}
function withoutComma(gap:string){let block=false,line=false;for(let i=0;i<gap.length;i++){if(line){if(gap[i]==='\n')line=false;continue;}if(gap.slice(i,i+2)==='##'){block=!block;i++;continue;}if(block)continue;if(gap[i]==='#'){line=true;continue;}if(gap[i]===',')return gap.slice(0,i)+gap.slice(i+1);}return gap;}
export function removeChild(parent:TreeNode,index:number){const n=parent.children.splice(index,1)[0];let tail=parent.segments.splice(index+1,1)[0]??'';if(parent.kind==='indices'){if(index>0)parent.segments[index]=withoutComma(parent.segments[index]);else tail=withoutComma(tail);}parent.segments[index]+=tail;return n;}
export function insertChild(parent:TreeNode,index:number,node:TreeNode,role:Role){const gap=role==='body'||parent.kind==='Prefix'?'\n    ':parent.kind==='indices'?', ':' ';if(!parent.children.length){const original=parent.segments[0];if(listNode(parent)&&parent.kind!=='Prefix'){const close=parent.kind==='indices'?']':')',end=original.lastIndexOf(close);parent.segments=[original.slice(0,end)+(original.slice(0,end).match(/\s$/)?'':' '),original.slice(end)];}else parent.segments=[original+(original.match(/\s$/)?'':gap),'\n'];}else if(parent.kind==='indices'&&index===parent.children.length){const suffix=parent.segments[index];parent.segments[index]=gap;parent.segments.push(suffix);}else parent.segments.splice(index+1,0,gap);parent.children.splice(index,0,node);}
export function walk(root:TreeNode,visit:(node:TreeNode,parent:TreeNode|null,index:number,context:Slot)=>void,context:Slot={role:'body' as const,label:'文件'},parent:TreeNode|null=null,index=0){visit(root,parent,index,context);root.children.forEach((child,i)=>walk(child,visit,slot(root,i,context.role),root,i));}

export function locate(state:TreeState,uid:string){let found:{node:TreeNode;parent:TreeNode|null;index:number;context:Slot;loose:boolean}|undefined;walk(state.root,(node,parent,index,context)=>{if(node.uid===uid)found={node,parent,index,context,loose:false};});for(const item of state.loose)walk(item.node,(node,parent,index,context)=>{if(node.uid===uid)found={node,parent,index,context,loose:true};},{role:item.node.originRole??'any',label:'游离节点'});return found;}
export function detach(state:TreeState,uid:string){const at=locate(state,uid);if(!at||at.node===state.root)throw Error('Prefix 根不能移出文件');if(at.parent){if(listNode(at.parent))removeChild(at.parent,at.index);else at.parent.children[at.index]=hole();}else state.loose=state.loose.filter(n=>n.node.uid!==uid);at.node.originRole=at.context.role;return at.node;}
// Replace only the chosen slot. A displaced subtree remains editable in the
// loose area; a fixed-arity source keeps an explicit hole until it is filled.
export function place(state:TreeState,node:TreeNode,parent:TreeNode,index:number,context:Slot,insert=false){const value=asSlot(context,node);if(insert)insertChild(parent,index,value,context.role);else {const old=parent.children[index];parent.children[index]=value;if(old&&old.kind!=='empty'){old.originRole=context.role;state.loose.push({node:old,x:20,y:20});}}return value;}
