import type {SyntaxNode,SyntaxResult} from './model';

// This is deliberately a static subset: unknown expressions are left to io.
// Template grammar matches lib/io/format.h; shared fixtures verify both paths.
export function formatProblems(name:string,args:SyntaxNode[],parsed:SyntaxResult,typeOf:(n:SyntaxNode)=>string|undefined,checkTypes=true){
 const out:{node:SyntaxNode;message:string}[]=[];
 if(args.length!==2)return out;
 const named=name==='FormatMap',expected=named?'Map':'List';
 const report=(node:SyntaxNode,message:string)=>out.push({node,message:name+'：'+message});
 const string=(node?:SyntaxNode)=>node?.kind==='&'&&node.children[0]?.kind==='string'?parsed.tokens?.find(t=>t.quoted&&t.start===node.children[0].start)?.text:undefined;
 const pattern=string(args[0]),container=args[1];
 if(checkTypes)for(const [node,type]of [[args[0],'String'],[container,expected]] as const){const actual=typeOf(node);if(actual&&actual!=='Any'&&actual!==type)report(node,`需要 ${type}，实际 ${actual}`);}
 if(pattern===undefined)return out;
 const values=container.kind===expected?container.children[0]?.children:undefined;
 const keys=new Map<string,SyntaxNode>();let allKeysKnown=!!values;
 if(named&&values)for(const pair of values){const key=string(pair.children[0]);if(key===undefined)allKeysKnown=false;else keys.set(key,pair.children[1]);}
 let next=0,auto=false,indexed=false,count=0;
 for(let i=0;i<pattern.length;){const ch=pattern[i++];if(ch!=='{'&&ch!=='}')continue;if(pattern[i]===ch){i++;continue;}
  if(ch==='}'){report(args[0],'孤立的 }；输出花括号请写 }}');break;}
  const end=pattern.indexOf('}',i);if(end<0){report(args[0],'占位符缺少右花括号 }');break;}
  const body=pattern.slice(i,end);i=end+1;count++;
  const colon=body.indexOf(':'),key=colon<0?body:body.slice(0,colon),spec=colon<0?'':body.slice(colon+1);
  const bad=(message:string)=>report(args[0],`占位符 #${count} {${body}}：${message}`);
  const match=/^([<>]?)(0?)([0-9]*)(?:\.([0-9]+))?([dfxX]?)$/.exec(spec);
  if(!match||Number(match[3])>10000||(match[4]!==undefined&&(Number(match[4])>100||match[5]!=='f'))||(match[2]&&(!Number(match[3])||match[1]||!match[5]))){bad('无效格式；支持 .2f、04d、x、X、>8、<8；宽度 ≤ 10000，精度 ≤ 100');continue;}
  let value:SyntaxNode|undefined;
  if(named){if(!key||/[{}]/.test(key)){bad('需要 Map 键，例如 {name}');continue;}value=keys.get(key);if(allKeysKnown&&!value)bad('Map 缺少键：'+key);}
  else{let index=next;if(key===''){auto=true;next++;}else{indexed=true;if(!/^[0-9]+$/.test(key)||Number(key)>1000000){bad('位置占位符只能是 {} 或从 0 开始的索引，例如 {0}');continue;}index=Number(key);}
   if(auto&&indexed){bad('不能混用 {} 与 {0} 编号方式');continue;}
   if(values){value=values[index];if(!value)bad(`List 缺少索引 ${index}（实际 ${values.length} 项）`);}
  }
  if(value){const type=typeOf(value),format=match[5];if(type&&type!=='Any'&&((['d','x','X'].includes(format)&&!['Int','Long'].includes(type))||(format==='f'&&!['Int','Long','Double'].includes(type))))report(value,`占位符 #${count} {${body}}：${format} 不支持 ${type}`);}
 }
 return out;
}
