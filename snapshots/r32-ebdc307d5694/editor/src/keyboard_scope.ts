export interface WorkbenchKeys {selectCode:()=>void;selectBlocks:()=>void;save:()=>void;run:()=>void}
const editable='input,textarea,[contenteditable="true"]';
// The workbench owns application keys; text widgets retain their native editing
// keys. Never let a browser Select All escape into the surrounding IDE chrome.
export function installKeyboardScopes(doc:Document,keys:WorkbenchKeys){
 const controller=new AbortController(),options={capture:true,signal:controller.signal};
 doc.addEventListener('keydown',event=>{if(event.isComposing||event.keyCode===229||event.altKey||!(event.ctrlKey||event.metaKey))return;const target=event.target instanceof Element?event.target:doc.activeElement as HTMLElement|null,key=event.key.toLowerCase();
  if(key==='s'||key==='enter'){if(key==='enter'&&!target?.closest('.cm-editor,.blockly-canvas,#editorPanel,#blocksPanel,#run'))return;event.preventDefault();event.stopPropagation();if(doc.querySelector('dialog[open]'))return;if(target instanceof HTMLElement&&target.matches('.blocklyHtmlInput'))target.blur();if(key==='s')keys.save();else keys.run();return;}
  if(key!=='a')return;event.preventDefault();event.stopPropagation();
  if(target instanceof HTMLInputElement||target instanceof HTMLTextAreaElement){doc.getSelection()?.removeAllRanges();if(target.type!=='checkbox'&&target.type!=='radio')target.select();return;}
  if(target?.closest('.cm-editor')){keys.selectCode();return;}
  const panel=target?.closest('.dock-group')?.querySelector<HTMLElement>('.dock-body > section');if(panel?.id==='editorPanel'&&!panel.querySelector<HTMLElement>('#text')?.hidden){keys.selectCode();return;}
  const region=target?.closest<HTMLElement>('[data-text-region],.function-help,.statement-help');
  if(region){const range=doc.createRange();range.selectNodeContents(region);doc.getSelection()?.removeAllRanges();doc.getSelection()?.addRange(range);return;}
  const rich=target?.closest<HTMLElement>('[contenteditable="true"]');if(rich){const range=doc.createRange();range.selectNodeContents(rich);doc.getSelection()?.removeAllRanges();doc.getSelection()?.addRange(range);return;}
  if(target?.closest('.blockly-canvas')||panel?.id==='blocksPanel'&&!panel.querySelector<HTMLElement>('#blocks')?.hidden)keys.selectBlocks();else doc.getSelection()?.removeAllRanges();
 },options);
 doc.addEventListener('pointerdown',event=>{const target=event.target instanceof Element?event.target:null;if(!target)return;const region=target.closest<HTMLElement>('#output,#replOutput,#messages,#filePreview,.function-help,.statement-help');if(region){region.dataset.textRegion='true';region.tabIndex=0;if(!target.closest(editable))region.focus({preventScroll:true});}else if(!target.closest(editable+',.cm-editor'))doc.getSelection()?.removeAllRanges();},options);
 for(const kind of ['dragover','drop'])doc.addEventListener(kind,event=>{const target=event.target instanceof Element?event.target:null;if(!target?.closest(editable+',.cm-editor'))event.preventDefault();},options);
 return ()=>controller.abort();
}
