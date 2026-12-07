import assert from 'node:assert/strict';
import fs from 'node:fs';
import {readDocument,readNode,text,slot,walk,makeTree,leafNode,place,detach,insertChild,removeChild} from '../editor/src/syntax_tree';
import {documentShape} from '../editor/src/model';
import {palette} from '../editor/src/language';
const w=new WebAssembly.Instance(new WebAssembly.Module(fs.readFileSync('editor/public/verysh_syntax.wasm')),{}).exports as any;
function parse(source:string){const b=new TextEncoder().encode(source),p=w.vsh_alloc(b.length);new Uint8Array(w.memory.buffer,p,b.length).set(b);const r=w.vsh_parse(p,b.length),n=w.vsh_result_length();try{return JSON.parse(new TextDecoder().decode(new Uint8Array(w.memory.buffer,r,n)));}finally{w.vsh_free(p,b.length);w.vsh_free(r,n);}}
const expression={role:'expression' as const,label:'表达式'};
const src='## 开头😀 ##\nPrefix\n# 变量\nVar Int A + 1 2\nVar Int B + + A 3 4\nDo Call EchoLine ( & "你好" )\nDef Int F ( Int X ) ( Return + X A )\n# 文件结尾\n';
const state=readDocument(parse(src));assert.equal(text(state.root),src);
for(const entry of palette(parse,new Map(),'main.verysh')){const r=parse(entry.source);assert.equal(r.ok,true,entry.source);const s=readDocument(parse('Prefix\n'+entry.source));assert.equal(text(s.root),'Prefix\n'+entry.source);}
const a=state.root.children[0].children[2],b=state.root.children[1].children[2];assert.equal(a.kind,b.kind);assert.equal(a.children.length,b.children.length);assert.ok(a.children.every(leafNode));assert.ok(!leafNode(b.children[0]));assert.equal(text(readNode('+ + A B C',expression,parse)),'+ + A B C');
const call=state.root.children[2].children[0],args=call.children[1],str=args.children[0];assert.equal(str.kind,'&');assert.equal(str.children[0].kind,'string');assert.equal(text(readNode('"新文本"',{role:'string',label:'文本'},parse)),'"新文本"');
place(state,readNode('A',expression,parse),args,0,expression);assert.ok(text(state.root).includes('EchoLine ( A )'));assert.equal(state.loose[0].node.kind,'&');
const removed=detach(state,a.children[0].uid);assert.equal(a.children[0].kind,'empty');place(state,removed,b,1,expression);assert.equal(b.children[1].uid,removed.uid);
for(const content of ['Prefix','Prefix\n# end\n','Prefix\nScope ( # inside\n )\n']){const st=readDocument(parse(content)),parent=st.root.children[0]?.children[0]??st.root;const n=readNode('Nop',{role:'statement',label:'语句'},parse);insertChild(parent,0,n,'body');assert.ok(parse(text(st.root)).ok,text(st.root));removeChild(parent,0);assert.ok(parse(text(st.root)).ok);assert.ok(text(st.root).includes(content.includes('inside')?'# inside':content.includes('end')?'# end':'Prefix'));}
const array=readDocument(parse('Prefix\nVar Int @ Grid [ 8 , 6 ]\n')),dimensions=array.root.children[0].children[3];
insertChild(dimensions,2,readNode('4',expression,parse),'indices');assert.ok(parse(text(array.root)).ok,text(array.root));removeChild(dimensions,0);assert.ok(parse(text(array.root)).ok,text(array.root));removeChild(dimensions,1);assert.ok(parse(text(array.root)).ok,text(array.root));
console.log('Shared AST palette, canonical operators, independent operands, comments and list edits passed.');
