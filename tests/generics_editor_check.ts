import assert from 'node:assert/strict';
import fs from 'node:fs';
import {documentShape,render,type SyntaxResult} from '../editor/src/model';
import {cachedParser} from '../editor/src/analysis_cache';
import {projectAnalysis,renameSymbol} from '../editor/src/semantics';
import {issues,palette,symbolChoices,completionOptions} from '../editor/src/language';
import {applySymbolChoice} from '../editor/src/symbol_edits';
import {readDocument,text,walk,accepts,readNode,slot} from '../editor/src/syntax_tree';
const w=new WebAssembly.Instance(new WebAssembly.Module(fs.readFileSync('editor/public/verysh_syntax.wasm')),{}).exports as any;
const parse=cachedParser((source:string):SyntaxResult=>{const b=new TextEncoder().encode(source),p=w.vsh_alloc(b.length);new Uint8Array(w.memory.buffer,p,b.length).set(b);const r=w.vsh_parse(p,b.length),n=w.vsh_result_length();try{return JSON.parse(new TextDecoder().decode(new Uint8Array(w.memory.buffer,r,n)));}finally{w.vsh_free(p,b.length);w.vsh_free(r,n);}});
const source=[
'Prefix',
'Generic ( T ) ( Struct Box ( Field T Value ) )',
'Generic ( T ) ( Def T Identity ( T X ) ( Return X ) )',
'Var Type Box ( Int ) B New Type Box ( Int ) ( 7 )',
'Var Type List ( Int ) Numbers List ( 1 2 )',
'Var Type Map ( String Int ) Values Map ( Pair & "answer" 42 )',
'Do ListPush Numbers Call Type Identity ( Int ) ( 3 )',
'Do MapSet Values & "other" 9',
''].join('\n');
const result=parse(source);assert.ok(result.ok,result.error);assert.equal(result.generic_error,undefined);
assert.equal(render(documentShape(result)),source);
const state=readDocument(result);assert.equal(text(state.root),source);
const ids=new Set<string>();let applications=0;
walk(state.root,(node,parent,index,context)=>{assert.ok(!ids.has(node.uid));ids.add(node.uid);if(node.kind==='Type'){applications++;assert.ok(accepts({role:'type',label:'类型'},node));assert.equal(slot(node,1,context.role).role,'types');}});
assert.ok(applications>=5);
const type=readNode('Type List ( String )',{role:'type',label:'类型'},parse);assert.equal(type.kind,'Type');assert.equal(text(type),'Type List ( String )');
assert.equal(readNode('( Int String )',{role:'types',label:'类型实参'},parse).children.length,2);
assert.equal(readNode('( T U )',{role:'typeparams',label:'类型参数'},parse).children.length,2);
const files=new Map([['main.verysh',source]]);const semantic=projectAnalysis(files,parse);
assert.deepEqual(semantic.calls('main.verysh').map(x=>x.message),[]);
const diagnostics=issues(source,'main.verysh',files,parse);assert.equal(diagnostics.filter(d=>d.severity==='error').length,0,JSON.stringify(diagnostics));
const calls=(s:string)=>projectAnalysis(new Map([['main.verysh',s]]),parse).calls('main.verysh');
assert.ok(calls(source.replace('List ( 1 2 )','List ( 1 & "bad" )')).some(x=>x.message.includes('泛型类型不匹配')));
assert.ok(calls(source.replace('( 3 )','( & "bad" )')).some(x=>x.message.includes('需要 Int')));
assert.ok(calls(source.replace('Do MapSet Values & "other" 9','Do MapSet Values & "other" & "bad"')).some(x=>x.message.includes('泛型类型不匹配')));
const bad='Prefix\nVar Type List ( Int String ) L List ()';assert.ok(issues(bad,'main.verysh',new Map([['main.verysh',bad]]),parse).some(x=>x.severity==='error'&&x.message.includes('requires 1 type arguments')));
const changed=renameSymbol(semantic,'main.verysh',source.indexOf('Struct Box')+7,'Crate');assert.ok(changed.edits[0].after.includes('Type Crate ( Int )'));
assert.ok(palette(parse,files,'main.verysh').some(e=>e.label==='泛型函数'));
console.log('Generic AST, independent type slots, text roundtrip, scoped symbols, calls and container diagnostics passed');

const targetSource=source+'Do Call Missing ( 3 )\n',targetFiles=new Map([['main.verysh',targetSource]]);
const idChoice=symbolChoices(targetSource,'main.verysh',targetSource.length,targetFiles,parse,'function').find(c=>c.label==='Identity')!;
assert.deepEqual(idChoice.genericParameters,['T']);
const start=targetSource.lastIndexOf('Missing'),completed=applySymbolChoice(targetSource,start,start+7,idChoice,parse);assert.ok(completed.includes('Call Type Identity ( Int ) ( 3 )'));
const partial=source+'Do Call Ide';const suggestion=completionOptions(partial,'main.verysh',partial.length,new Map([['main.verysh',partial]]),parse).find(c=>c.label==='Identity') as {apply?:string}|undefined;assert.equal(suggestion?.apply,'Type Identity ( Int )');
const renamedT=renameSymbol(semantic,'main.verysh',source.indexOf('Generic ( T')+10,'Element');assert.ok(renamedT.edits[0].after.includes('Field Element Value'));assert.ok(renamedT.edits[0].after.includes('Generic ( T ) ( Def T Identity'));
console.log('Generic completion in partial text and scoped type-parameter rename passed');
