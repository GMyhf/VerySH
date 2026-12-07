import fs from 'node:fs';import assert from 'node:assert/strict';
import {declarations} from '../editor/src/language';
import catalog from '../editor/src/generated/catalog.json';
import {helpHTML} from '../editor/src/help_view';import {blockPath} from '../editor/src/block_shape';
const w=new WebAssembly.Instance(new WebAssembly.Module(fs.readFileSync('editor/public/verysh_syntax.wasm')),{}).exports as any;
function parse(source:string){const b=new TextEncoder().encode(source),p=w.vsh_alloc(b.length);new Uint8Array(w.memory.buffer,p,b.length).set(b);const r=w.vsh_parse(p,b.length),n=w.vsh_result_length();try{return JSON.parse(new TextDecoder().decode(new Uint8Array(w.memory.buffer,r,n)));}finally{w.vsh_free(p,b.length);w.vsh_free(r,n);}}
let functions=0,examples=0;const corpus:{topic:string;source:string}[]=[];
function check(topic:string,doc:string,parameters:number){assert.ok(doc.includes('返回'),topic+' return');if(parameters){assert.ok(doc.includes('必填')&&doc.includes('默认值'),topic+' required/default');const rows=doc.match(/^\| [^|]+ \| [^|]+ \| 是 \|/gm)??[];assert.ok(rows.length>=parameters,topic+' parameters');}assert.ok(!/\bArg\d+\b|plugin signature|See Help for argument/.test(doc),topic+' placeholder');const snippets=[...doc.matchAll(/```verysh\n([\s\S]*?)```/g)];assert.ok(snippets.length,topic+' complete example');for(const snippet of snippets){const r=parse(snippet[1]);assert.ok(r.ok,topic+': '+r.error);assert.match(snippet[1],/^Prefix\n/);corpus.push({topic,source:snippet[1]});examples++;}functions++;}
for(const f of catalog.native)check(f.library+'/'+f.name,f.doc,f.params.length);
for(const f of catalog.runtime)check('runtime/'+f.name,f.doc,f.params.length);
check('runtime/Load',catalog.runtimeDocumentation.Load,1);
for(const constant of catalog.constants){const source=fs.readFileSync('lib/'+constant.library+'/documentation.verysh','utf8'),r=parse(source),node=r.nodes.find((n:any)=>n.kind==='Document'&&n.children[0].text===constant.name),literal=node?.children[1]?.children[0];assert.ok(literal,constant.name);const body=r.tokens.find((t:any)=>t.quoted&&t.start===literal.start).text;assert.ok(body.includes('默认值'),constant.name);check('constant/'+constant.name,body,0);}
for(const [file,source]of Object.entries(catalog.modules)){const r=parse(source),names=new Set(r.nodes.filter((n:any)=>n.kind==='Export').flatMap((n:any)=>n.children[0].children.map((n:any)=>n.text)));for(const f of declarations(source,file,parse).filter(f=>f.params&&f.from===0&&names.has(f.name)))check(file+'/'+f.name,f.doc??'',f.params!.length);}
for(const [topic,body]of Object.entries(catalog.syntaxDocumentation)){assert.ok(body.includes('必填')||body.includes('没有操作数'),topic);check('syntax/'+topic,body,0);}
assert.ok(helpHTML(catalog.syntaxDocumentation.Var).includes('<table>'));assert.ok(helpHTML(catalog.native.find(f=>f.name==='EchoLine')!.doc).includes('复制示例'));
assert.ok(blockPath(200,180,true).includes('H 23'));assert.ok(blockPath(200,30,false).endsWith('Z'));
fs.writeFileSync('.cache/documentation-examples.json',JSON.stringify(corpus,null,2));
console.log(`Documentation: ${functions} topics/functions, ${examples} complete parsed examples, parameter/default/return coverage, table rendering and puzzle silhouettes passed.`);
