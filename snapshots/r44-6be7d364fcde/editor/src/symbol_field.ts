import * as Blockly from 'blockly/core';
import {searchChoices,type SymbolChoice} from './symbol_edits';
import type {AstBlock,AstWorkspace} from './blockly_tree';
export function shortNote(value:string,limit=14){let out='',width=0;for(const c of value.replace(/\s+/g,' ').trim()){const w=c.codePointAt(0)!>255?2:1;if(width+w>limit)return out+'…';out+=c;width+=w;}return out;}

/** A normal Blockly text editor with a searchable, optional selection list. */
export class SymbolField extends Blockly.FieldTextInput {
 private popup?:HTMLDivElement;private positionObserver?:MutationObserver;private events?:AbortController;private choices:SymbolChoice[]=[];private filtered:SymbolChoice[]=[];private active=-1;private all=false;
 protected override getDisplayText_(){return shortNote(super.getDisplayText_(),24);}
 private host(){return (this.getSourceBlock()?.workspace as AstWorkspace|undefined)?.treeHost;}
 openChoices(){this.all=true;this.showEditor_();}
 protected override showEditor_(event?:Event,quiet=false,manage=true){
  const all=this.all;super.showEditor_(event,quiet,manage);this.all=all;const block=this.getSourceBlock() as AstBlock|null;if(!this.htmlInput_||!block||block.isInFlyout)return;
  this.choices=this.host()?.choices(block)??[];if(!this.choices.length)return;
  this.events?.abort();this.events=new AbortController();const signal=this.events.signal;
  this.popup=document.createElement('div');this.popup.className='symbol-picker';this.popup.id='symbols-'+block.id;this.popup.setAttribute('role','listbox');this.popup.setAttribute('aria-label','符号补全');document.body.append(this.popup);
  this.htmlInput_.setAttribute('role','combobox');this.htmlInput_.setAttribute('aria-autocomplete','list');this.htmlInput_.setAttribute('aria-controls',this.popup.id);this.htmlInput_.setAttribute('aria-expanded','true');
  this.htmlInput_.addEventListener('input',()=>{this.all=false;this.active=-1;this.draw();},{signal});
  document.addEventListener('pointerdown',e=>{if(!this.popup?.contains(e.target as Node)&&e.target!==this.htmlInput_)this.closeList();},{capture:true,signal});
  window.addEventListener('resize',()=>this.position(),{signal});const widget=Blockly.WidgetDiv.getDiv();if(widget){this.positionObserver=new MutationObserver(()=>this.position());this.positionObserver.observe(widget,{attributes:true,attributeFilter:['style']});}this.draw();requestAnimationFrame(()=>this.position());
 }
 private position(){if(!this.popup||!this.htmlInput_)return;const r=this.htmlInput_.getBoundingClientRect(),width=Math.min(440,innerWidth-20);this.popup.style.width=width+'px';this.popup.style.left=Math.max(8,Math.min(r.left,innerWidth-width-8))+'px';this.popup.style.top=Math.min(r.bottom+5,Math.max(8,innerHeight-this.popup.offsetHeight-8))+'px';}
 override onLocationChange(){super.onLocationChange();this.position();}
 private draw(){
  if(!this.popup||!this.htmlInput_)return;const matches=searchChoices(this.choices,this.all?'':this.htmlInput_.value);this.filtered=matches.slice(0,80);this.popup.replaceChildren();
  const hint=document.createElement('div');hint.className='symbol-picker-hint';hint.textContent=(matches.length>80?'共 '+matches.length+' 项，显示前 80 项；':'')+'输入搜索 · ↑↓ 选择 · Enter 确认 · 未选中时保留手动输入';this.popup.append(hint);
  const list=document.createElement('div');list.className='symbol-picker-items';this.popup.append(list);
  for(const [i,choice]of this.filtered.entries()){
   const button=document.createElement('button');button.type='button';button.id=this.popup.id+'-'+i;button.className='symbol-option';button.classList.toggle('selected',i===this.active);button.setAttribute('role','option');button.setAttribute('aria-selected',String(i===this.active));
   const name=document.createElement('strong');name.textContent=choice.label;const detail=document.createElement('small');detail.textContent=choice.detail;button.append(name,detail);button.title=choice.value+'\n'+(choice.help??choice.detail);
   button.onpointerdown=e=>{e.preventDefault();e.stopPropagation();this.pick(choice);};list.append(button);
  }
  if(!this.filtered.length){const empty=document.createElement('div');empty.className='symbol-picker-hint';empty.textContent='无匹配项；仍可手动输入新名称。';list.append(empty);}
  if(this.active>=0){const choice=this.filtered[this.active];if(choice?.help){const help=document.createElement('button');help.type='button';help.className='symbol-picker-help';help.textContent='查看 '+choice.label+' 的完整帮助（F1）';help.onpointerdown=e=>{e.preventDefault();const host=this.host();Blockly.WidgetDiv.hideIfOwner(this);host?.choiceHelp(choice);};this.popup.append(help);}this.htmlInput_.setAttribute('aria-activedescendant',this.popup.id+'-'+this.active);this.popup.querySelector<HTMLElement>('.symbol-option.selected')?.scrollIntoView({block:'nearest'});}else this.htmlInput_.removeAttribute('aria-activedescendant');this.position();
 }
 private pick(choice:SymbolChoice){const block=this.getSourceBlock() as AstBlock|null,host=this.host();Blockly.WidgetDiv.hideIfOwner(this);if(block&&host)host.selectChoice(block,choice);}
 private closeList(){this.positionObserver?.disconnect();this.positionObserver=undefined;this.events?.abort();this.events=undefined;this.popup?.remove();this.popup=undefined;this.htmlInput_?.setAttribute('aria-expanded','false');this.htmlInput_?.removeAttribute('aria-activedescendant');this.active=-1;this.all=false;}
 protected override widgetDispose_(){this.closeList();super.widgetDispose_();}
 protected override onHtmlInputKeyDown_(event:KeyboardEvent){
  if(event.isComposing)return;
  if((event.ctrlKey&&event.code==='Space')||(event.altKey&&event.key==='ArrowDown')){event.preventDefault();event.stopPropagation();if(!this.popup){this.all=true;this.showEditor_();}else{this.all=true;this.draw();}return;}
  if(this.popup){
   if(event.key==='ArrowDown'||event.key==='ArrowUp'){event.preventDefault();event.stopPropagation();this.active=this.filtered.length?(this.active+(event.key==='ArrowDown'?1:-1)+this.filtered.length)%this.filtered.length:-1;this.draw();return;}
   if((event.key==='Enter'||event.key==='Tab')&&this.active>=0&&this.filtered[this.active]){event.preventDefault();event.stopPropagation();this.pick(this.filtered[this.active]);return;}
   if(event.key==='F1'&&this.active>=0){event.preventDefault();event.stopPropagation();const c=this.filtered[this.active],host=this.host();Blockly.WidgetDiv.hideIfOwner(this);host?.choiceHelp(c);return;}
   if(event.key==='Escape'){event.preventDefault();event.stopPropagation();this.closeList();return;}
  }
  super.onHtmlInputKeyDown_(event);
 }
}
