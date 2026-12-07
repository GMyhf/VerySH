import assert from 'node:assert/strict';
import fs from 'node:fs';
import {symbolChoices,issues,palette,nativeSymbols} from '../editor/src/language';
import {applySymbolChoice} from '../editor/src/symbol_edits';
import {documentShape,render} from '../editor/src/model';
const w=new WebAssembly.Instance(new WebAssembly.Module(fs.readFileSync('editor/public/verysh_syntax.wasm')),{}).exports as any;
function parse(source:string){const b=new TextEncoder().encode(source),p=w.vsh_alloc(b.length);new Uint8Array(w.memory.buffer,p,b.length).set(b);const r=w.vsh_parse(p,b.length),n=w.vsh_result_length();try{return JSON.parse(new TextDecoder().decode(new Uint8Array(w.memory.buffer,r,n)));}finally{w.vsh_free(p,b.length);w.vsh_free(r,n);}}
const header='Prefix\nDo Call Load ( & "io" )\n';
for(const c of JSON.parse(fs.readFileSync('tests/io_format_cases.json','utf8'))){const source=header+'Do Call EchoLine ( '+c.expression+' )\n';assert.ok(parse(source).ok);const problems=issues(source,'main.verysh',new Map(),parse).filter(p=>p.severity==='error');assert.equal(problems.length>0,!!c.error,c.expression+JSON.stringify(problems));}
for(const [name,type]of [['Format','List'],['FormatMap','Map']]){
 const symbol=nativeSymbols.find(s=>s.library==='io'&&s.name===name)!;assert.deepEqual(symbol.params?.map(p=>p.type),['String',type]);assert.ok(symbol.doc?.includes('完整示例'));
 const entry=palette(parse,new Map(),'main.verysh').find(p=>p.label===name&&p.dependency?.load==='io')!;assert.ok(entry.source.includes(type+' ()'));assert.ok(parse(entry.source).ok);assert.equal(render(documentShape(parse(entry.source))),entry.source);
 const source='Prefix\nDo Call '+name.toLowerCase()+' ( & "" '+type+' () )\n';
 const choice=symbolChoices(source,'main.verysh',source.length,new Map(),parse,'function').find(c=>c.label===name&&c.dependency?.load==='io')!;assert.ok(choice);
 const fixed=applySymbolChoice(source,source.indexOf(name.toLowerCase()),source.indexOf(name.toLowerCase())+name.length,choice,parse);assert.ok(fixed.includes('Call Load ( & "io" )'));assert.ok(fixed.includes('Call '+name));
 assert.ok(issues(source,'main.verysh',new Map(),parse).some(p=>p.fixes?.some(f=>f.source===fixed)));
}
const dynamic=header+'Var String Pattern & "{}"\nVar List Values List ( 1 )\nDo Call Format ( Pattern Values )\n';assert.equal(issues(dynamic,'main.verysh',new Map(),parse).filter(p=>p.severity==='error').length,0);
const shadow='Prefix\nDef Int Format ( Int X ) ( Return X )\nDo Call Format ( 1 )\n';assert.equal(issues(shadow,'main.verysh',new Map(),parse).filter(p=>p.severity==='error').length,0);
console.log('Formatter static diagnostics, typed palette, completion, Load, spelling fix and source roundtrip passed.');
