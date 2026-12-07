import assert from 'node:assert/strict';
import fs from 'node:fs';
import {performance} from 'node:perf_hooks';
import {execFileSync} from 'node:child_process';
import path from 'node:path';
import {cachedParser,analysisStatistics} from '../editor/src/analysis_cache';
import {fileAnalysis,projectAnalysis,renameSymbol,ProjectAnalysis} from '../editor/src/semantics';
import {issues,declarations,palette,completionOptions} from '../editor/src/language';
import {documentShape,render,TextBuffers} from '../editor/src/model';
const w=new WebAssembly.Instance(new WebAssembly.Module(fs.readFileSync('editor/public/verysh_syntax.wasm')),{}).exports as any;
let rawCalls=0;
function raw(source:string){rawCalls++;const b=new TextEncoder().encode(source),p=w.vsh_alloc(b.length);new Uint8Array(w.memory.buffer,p,b.length).set(b);const r=w.vsh_parse(p,b.length),n=w.vsh_result_length();try{return JSON.parse(new TextDecoder().decode(new Uint8Array(w.memory.buffer,r,n)));}finally{w.vsh_free(p,b.length);w.vsh_free(r,n);}}
const parse=cachedParser(raw);
const incomplete='Prefix\nImport M & "cash$$module"\nDo Call From M ';const escapedModules=new Map([['main.verysh',incomplete],['cash$module.verysh','Prefix\nDef Int Run () ( Return 1 )\nExport ( Run )\n']]);assert.ok(completionOptions(incomplete,'main.verysh',incomplete.length,escapedModules,parse).some(c=>c.label==='Run'),'partial source and escaped import paths share the module resolver');
const buffers=new TextBuffers([['a.verysh','Prefix\r\nVar Int A 1\r\n']]);assert.equal(buffers.get('a.verysh'),'Prefix\nVar Int A 1\n');buffers.set('b.verysh','Prefix\rNop\r');assert.equal(buffers.get('b.verysh'),'Prefix\nNop\n');
const check=(source:string,expected:number,extra:[string,string][]=[])=>{const files=new Map([['main.verysh',source],...extra]);assert.ok(parse(source).ok,parse(source).error);const diagnostics=projectAnalysis(files,parse).calls('main.verysh');assert.equal(diagnostics.length,expected,source+'\n'+JSON.stringify(diagnostics.map(d=>d.message)));return diagnostics;};
check('Prefix\nDef Int F ( Int X String S ) ( Return X )\nDo Call F ( & "wrong" 1 )\n',2);
check('Prefix\nDef Int F ( Int X ) ( Return X )\nDo Call F ( 1.5 )\n',0);
check('Prefix\nDef Int F ( String X ) ( Return 1 )\nVar Any X 1\nDo Call F ( X )\n',0);
check('Prefix\nDo Call Load ( & "io" )\nDo Call EchoLine ( 42 )\nDo Call TryReadInt ( 1 )\nVar Double X 1.5\nDo Call TryReadInt ( X )\n',3);
check('Prefix\nDef Int F ( String X ) ( Return 1 )\nVar Func H Function F\nDo Call Value H ( 1 )\nDo Call Value Lambda Int ( Int X ) () ( Return X ) ( & "bad" )\n',2);
check('Prefix\nStruct P ( Field Int X )\nDo New P ( & "bad" )\nDo New P ()\nClass Box ( Public Init ( String Name ) ( Nop ) Public Def Int Run ( Int X ) ( Return X ) )\nVar Box B New Box ( 1 )\nDo Call Member Run B ( & "bad" )\n',3);
check('Prefix\nClass Base ()\nClass Child Extends Base ()\nDef Int F ( Base X ) ( Return 1 )\nDo Call F ( New Child () )\nDo Call F ( Null )\n',0);
check('Prefix\nImport A & "a"\nImport B & "b"\nDo Call From A F ( New From B Item () )\n',1,[['a.verysh','Prefix\nStruct Item ()\nDef Int F ( Item X ) ( Return 1 )\nExport ( Item F )\n'],['b.verysh','Prefix\nStruct Item ()\nExport ( Item )\n']]);
check('Prefix\nVar Module M LoadArtifact Built\nDo Call From M Unknown ( 1 )\n',0);
const files=new Map([
 ['math.verysh','Prefix\nDocument Add & "Add stays in documentation text"\nDef Int Add ( Int X Int Y ) ( Return + X Y )\nExport ( Add )\n'],
 ['pkg/module.verysh','Prefix\nImport Math & "../math"\nExport ( Math )\n'],
 ['main.verysh','Prefix\n# Add remains in comments\nImport P & "pkg"\nVar String S & "Add"\nDo Call From From P Math Add ( 1 2 )\nVar Func F Function From From P Math Add\n'],
 ['other.verysh','Prefix\nDef Int Add ( Int X ) ( Return X )\nDo Call Add ( 3 )\n']
]);
const project=projectAnalysis(files,parse),main=files.get('main.verysh')!;
const plan=renameSymbol(project,'main.verysh',main.indexOf('Math Add')+5,'Sum');
assert.equal(plan.edits.length,2);assert.ok(plan.edits.find(e=>e.file==='math.verysh')!.after.includes('Document Sum & "Add stays'));
assert.ok(plan.edits.find(e=>e.file==='math.verysh')!.after.includes('Export ( Sum )'));
assert.ok(plan.edits.find(e=>e.file==='main.verysh')!.after.includes('Math Sum'));assert.ok(plan.edits.find(e=>e.file==='main.verysh')!.after.includes('# Add remains'));assert.ok(!plan.edits.some(e=>e.file==='other.verysh'));
const local='Prefix\nVar Int Count 1\nDef Int F ( Int Count ) ( Return Count )\nVar Func G Lambda Int ( Int X ) ( Count ) ( Return + X Count )\nScope ( Var Int Count 3 Do $ Count )\nDo $ Count\n';
const localMap=new Map([['local.verysh',local]]);const renamed=renameSymbol(projectAnalysis(localMap,parse),'local.verysh',local.indexOf('Count'),'Total').edits[0].after;
assert.ok(renameSymbol(projectAnalysis(localMap,parse),'local.verysh',local.indexOf('Count'),'总数').edits[0].after.includes('( 总数 ) ( Return + X 总数 )'));
assert.ok(renamed.includes('Var Int Total'));assert.ok(renamed.includes('( Total ) ( Return + X Total )'));assert.ok(renamed.includes('Def Int F ( Int Count ) ( Return Count )'));assert.ok(renamed.includes('Scope ( Var Int Count 3 Do $ Count )'));assert.ok(renamed.endsWith('Do $ Total\n'));
assert.throws(()=>renameSymbol(projectAnalysis(localMap,parse),'local.verysh',local.indexOf('Count'),'X'),/遮蔽|绑定|冲突/);
const aliasPlan=renameSymbol(project,'pkg/module.verysh',files.get('pkg/module.verysh')!.indexOf('Math'),'Arithmetic');assert.equal(aliasPlan.edits.length,2);assert.ok(aliasPlan.edits.find(e=>e.file==='main.verysh')!.after.includes('P Arithmetic Add'));
const objects='Prefix\nClass A ( Public Field Int X Public Def Int Read () ( Return Member X Self ) )\nClass B ( Public Field Int X )\nVar A First New A ()\nVar B Second New B ()\nDo Member X First\nDo Member X Second\n';const objectMap=new Map([['o.verysh',objects]]);
const fields=renameSymbol(projectAnalysis(objectMap,parse),'o.verysh',objects.indexOf('Int X')+4,'Value').edits[0].after;assert.ok(fields.includes('Member Value Self'));assert.ok(fields.includes('Member Value First'));assert.ok(fields.includes('Member X Second'));
const inheritance='Prefix\nClass Parent ( Public Def Int Run () ( Return 1 ) )\nClass Child Extends Parent ( Public Override Def Int Run () ( Return 2 ) )\nVar Parent P New Child ()\nDo Call Member Run P ()\n';const inherited=new Map([['i.verysh',inheritance]]);assert.equal(renameSymbol(projectAnalysis(inherited,parse),'i.verysh',inheritance.indexOf('Run'),'Execute').edits[0].after.match(/Execute/g)?.length,3);
const dynamic=objects+'Def Int Read ( Any V ) ( Return Member X V )\n';assert.throws(()=>renameSymbol(projectAnalysis(new Map([['o.verysh',dynamic]]),parse),'o.verysh',dynamic.indexOf('Int X')+4,'Value'),/无法确定/);
const invalid=new Map(files);invalid.set('bad.verysh','Prefix\nVar Int X (');assert.throws(()=>renameSymbol(projectAnalysis(invalid,parse),'main.verysh',main.indexOf('Math Add')+5,'Sum'),/修复语法/);
// Editing an import's signature in the same mutable Map invalidates dependents.
const dependent=new Map([['dep.verysh','Prefix\nDef Int F ( Int X ) ( Return X )\nExport ( F )\n'],['main.verysh','Prefix\nImport D & "dep"\nDo Call From D F ( 1 )\n']]);
assert.equal(projectAnalysis(dependent,parse).calls('main.verysh').length,0);dependent.set('dep.verysh','Prefix\nDef Int F ( String X ) ( Return 1 )\nExport ( F )\n');assert.equal(projectAnalysis(dependent,parse).calls('main.verysh').length,1);
// Text, block shapes, completion and diagnostics reuse exact parse snapshots.
const source=files.get('main.verysh')!,start=performance.now();issues(source,'main.verysh',files,parse);palette(parse,files,'main.verysh');completionOptions(source,'main.verysh',source.length,files,parse);const warm=rawCalls;
for(let i=0;i<20;i++){issues(source,'main.verysh',files,parse);palette(parse,files,'main.verysh');completionOptions(source,'main.verysh',source.length,files,parse);assert.equal(render(documentShape(parse(source))),source);assert.strictEqual(fileAnalysis(source,'main.verysh',parse),fileAnalysis(source,'main.verysh',parse));}
assert.equal(rawCalls,warm,'warm consumers must not re-enter WASM');const warmParses=rawCalls-warm,warmElapsed=Math.round(performance.now()-start);
const shape=documentShape(parse(source));shape.segments[0]='changed';assert.equal(parse(source).source,source,'mutable block views do not change the shared AST');assert.ok(Object.isFrozen(parse(source).nodes?.[0]));
if(process.platform==='win32'){
 const dir=path.resolve('.cache/analysis0716/runtime');fs.mkdirSync(dir,{recursive:true});const sample=new Map(['main.verysh','math.verysh'].map(file=>[file,fs.readFileSync('samples/analysis/'+file,'utf8')]));for(const [file,text]of sample)fs.writeFileSync(path.join(dir,file),text);
 const run=()=>execFileSync(path.resolve('dist/portable/runtime/vwtcc.exe'),[path.join(dir,'main.verysh')],{encoding:'utf8',timeout:10000}).replaceAll('\r\n','\n');const before=run();assert.equal(before.trim(),'5\n9');
 const main=sample.get('main.verysh')!;for(const edit of renameSymbol(projectAnalysis(sample,parse),'main.verysh',main.indexOf('Math Add')+5,'AddChecked').edits)fs.writeFileSync(path.join(dir,edit.file),edit.after);
 assert.equal(run(),before,'real runtime result unchanged after cross-file refactor');
}
console.log(JSON.stringify({ok:true,checks:['parameter/ref/value/method/constructor types','module dependency invalidation','qualified exports, aliases, captures and shadowing','typed members, collisions and invalid-input rejection','shared text/block snapshots'],warmConsumerPasses:20,warmWasmParses:warmParses,analysisElapsedMs:warmElapsed,cache:analysisStatistics()},null,2));
