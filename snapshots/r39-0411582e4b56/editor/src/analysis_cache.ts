import type {SyntaxResult} from './model';
export type SyntaxParser=(source:string)=>SyntaxResult;
const wrappers=new WeakMap<SyntaxParser,SyntaxParser>();
const statistics={parses:0,hits:0,evictions:0,fileAnalyses:0};
export const analysisStatistics=()=>({...statistics});
export function cachedParser(raw:SyntaxParser):SyntaxParser{
 const known=wrappers.get(raw);if(known)return known;
 const values=new Map<string,SyntaxResult>();let chars=0;
 const parse:SyntaxParser=source=>{const hit=values.get(source);if(hit){statistics.hits++;values.delete(source);values.set(source,hit);return hit;}
  statistics.parses++;const result=raw(source);const freeze=(nodes:NonNullable<SyntaxResult['nodes']>)=>{for(const node of nodes){freeze(node.children);Object.freeze(node);}Object.freeze(nodes);};if(result.nodes)freeze(result.nodes);if(result.tokens){result.tokens.forEach(Object.freeze);Object.freeze(result.tokens);}Object.freeze(result);if(source.length>2_000_000)return result;
  values.set(source,result);chars+=source.length;while(values.size>2048||chars>2_000_000){const oldest=values.keys().next().value!;values.delete(oldest);chars-=oldest.length;statistics.evictions++;}return result;
 };wrappers.set(raw,parse);wrappers.set(parse,parse);return parse;
}
// Derived data follows the exact immutable parse result, not a pathname or a
// mutable project Map. Replacing a file can never reuse an older symbol table.
const derived=new WeakMap<SyntaxResult,Map<string,unknown>>();
export function derivedAnalysis<T>(result:SyntaxResult,key:string,build:()=>T):T{let entries=derived.get(result);if(!entries){entries=new Map();derived.set(result,entries);}if(entries.has(key))return entries.get(key) as T;statistics.fileAnalyses++;const value=build();entries.set(key,value);return value;}
