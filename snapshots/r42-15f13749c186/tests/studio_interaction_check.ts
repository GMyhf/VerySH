import assert from 'node:assert/strict';
import {createRequire} from 'node:module';
import {installKeyboardScopes} from '../editor/src/keyboard_scope';
const require=createRequire(process.cwd()+'/editor/package.json'),{JSDOM}=require('jsdom');
const dom=new JSDOM('<body><button id="chrome">菜单</button><input id="field" value="Leaf"><div class="cm-editor"><div class="cm-content" contenteditable="true">source</div></div><div class="blockly-canvas" tabindex="0"><svg><g id="block"></g></svg></div><pre id="output" data-text-region="true" tabindex="0">log</pre><input id="repl"></body>',{url:'http://localhost'});
for(const name of ['window','document','Element','HTMLElement','HTMLInputElement','HTMLTextAreaElement','Node','AbortController'])Object.defineProperty(globalThis,name,{value:dom.window[name],configurable:true});
let code=0,blocks=0,saves=0,runs=0;
const stop=installKeyboardScopes(document,{selectCode:()=>code++,selectBlocks:()=>blocks++,save:()=>saves++,run:()=>runs++});
function key(selector:string,key:string){const e=new dom.window.KeyboardEvent('keydown',{key,ctrlKey:true,bubbles:true,cancelable:true});document.querySelector(selector)!.dispatchEvent(e);return e;}
const input=document.querySelector<HTMLInputElement>('#field')!;input.focus();key('#field','a');assert.equal(input.selectionStart,0);assert.equal(input.selectionEnd,4);
key('.cm-content','a');assert.equal(code,1);key('#block','a');assert.equal(blocks,1,'SVG target stays in block editor');
key('#chrome','a');assert.equal(document.getSelection()?.toString(),'');
key('.blockly-canvas','s');assert.equal(saves,1);key('#block','Enter');assert.equal(runs,1);key('#repl','Enter');assert.equal(runs,1);
key('#output','a');assert.equal(document.getSelection()?.toString(),'log');
stop();dom.window.close();console.log('Scoped Ctrl+A, native fields, SVG targets, text output, save/run and REPL isolation passed.');
