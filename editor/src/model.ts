import {cachedParser} from './analysis_cache';
// CodeMirror stores logical lines with LF. All live/baseline buffers use that
// same representation, including files not opened in a tab yet.
export const editorText=(source:string)=>source.replace(/\r\n?/g,'\n');
export class TextBuffers extends Map<string,string>{override set(file:string,source:string){return super.set(file,editorText(source));}}
export interface SyntaxNode {id:string;kind:string;text:string;start:number;end:number;children:SyntaxNode[]}
export interface SyntaxDiagnostic {message:string;line:number;column:number;start:number;end:number;node_id:string;kind:string}
export interface SyntaxResult {generic_error?:string;generic_diagnostics?:SyntaxDiagnostic[];diagnostics?:SyntaxDiagnostic[];ok:boolean;source:string;nodes?:SyntaxNode[];error?:string;tokens?:{text:string;start:number;end:number;line:number;quoted:boolean;trivia:boolean}[]}
export interface Shape {id:string;kind:string;segments:string[];children:Shape[];start:number;end:number;literalEncoded?:boolean}
const decoder=new TextDecoder(); const encoder=new TextEncoder();
export function shape(node:SyntaxNode,bytes:Uint8Array):Shape {
 let at=node.start;const segments:string[]=[];
 for(const child of node.children){segments.push(decoder.decode(bytes.slice(at,child.start)));at=child.end;}
 segments.push(decoder.decode(bytes.slice(at,node.end)));
 return {id:node.id,kind:node.kind,segments,children:node.children.map(n=>shape(n,bytes)),start:node.start,end:node.end};
}
export function documentShape(result:SyntaxResult):Shape {
 if(!result.ok)throw Error(result.error);const bytes=encoder.encode(result.source);
 return shape({id:'program',kind:'program',text:result.source,start:0,end:bytes.length,children:result.nodes??[]},bytes);
}
export function render(node:Shape,start=0):string {node.start=start;let at=start;let out='';for(let i=0;i<node.segments.length;++i){const s=node.segments[i];out+=s;at+=encoder.encode(s).length;if(node.children[i]){out+=render(node.children[i],at);at=node.children[i].end;}}node.end=at;return out;}
export function byteToChar(source:string,offset:number):number{return decoder.decode(encoder.encode(source).slice(0,offset)).length;}
type WasmExports=WebAssembly.Exports & {memory:WebAssembly.Memory;vsh_alloc:(n:number)=>number;vsh_free:(p:number,n:number)=>void;vsh_parse:(p:number,n:number)=>number;vsh_result_length:()=>number};
let wasm:WasmExports;
export async function initSyntax(){const response=await fetch(new URL('verysh_syntax.wasm',document.baseURI));if(!response.ok)throw Error('缺少语法 WASM，请先执行构建脚本。');const bytes=await response.arrayBuffer();const {instance}=await WebAssembly.instantiate(bytes,{});wasm=instance.exports as WasmExports;}
export const parse=cachedParser((source:string):SyntaxResult=>{const bytes=encoder.encode(source);const p=wasm.vsh_alloc(bytes.length);new Uint8Array(wasm.memory.buffer,p,bytes.length).set(bytes);let r=0,n=0;try{r=wasm.vsh_parse(p,bytes.length);n=wasm.vsh_result_length();return JSON.parse(decoder.decode(new Uint8Array(wasm.memory.buffer,r,n)));}finally{wasm.vsh_free(p,bytes.length);if(r)wasm.vsh_free(r,n);}});
