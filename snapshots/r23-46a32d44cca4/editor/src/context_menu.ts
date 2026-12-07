export interface ContextAction{label:string;icon?:string;shortcut?:string;enabled?:boolean;danger?:boolean;run:()=>unknown}

// One menu owns dismissal, keyboard movement and focus restoration.
export class ContextMenu {
 private menu:HTMLDivElement|null=null;private previous:HTMLElement|null=null;private cancel:AbortController|null=null;
 close(restore=false){this.cancel?.abort();this.cancel=null;this.menu?.remove();this.menu=null;if(restore&&this.previous?.isConnected)this.previous.focus();}
 show(x:number,y:number,actions:ContextAction[]){
  this.close();this.previous=document.activeElement as HTMLElement|null;const menu=document.createElement('div');menu.className='context-menu';menu.role='menu';menu.setAttribute('aria-label','资源操作菜单');
  for(const action of actions){const button=document.createElement('button');button.type='button';button.role='menuitem';button.disabled=action.enabled===false;if(action.danger)button.className='danger';
   if(action.icon){const icon=document.createElement('i');icon.className='codicon codicon-'+action.icon;icon.setAttribute('aria-hidden','true');button.append(icon);}const label=document.createElement('span');label.textContent=action.label;button.append(label);if(action.shortcut){const key=document.createElement('kbd');key.textContent=action.shortcut;button.append(key);}button.onclick=()=>{this.close(true);void Promise.resolve().then(action.run);};menu.append(button);
  }
  document.body.append(menu);this.menu=menu;const bounds=menu.getBoundingClientRect();menu.style.left=Math.max(4,Math.min(x,innerWidth-bounds.width-4))+'px';menu.style.top=Math.max(4,Math.min(y,innerHeight-bounds.height-4))+'px';const items=()=>[...menu.querySelectorAll<HTMLButtonElement>('button:not(:disabled)')];items()[0]?.focus();
  this.cancel=new AbortController();const options={signal:this.cancel.signal};document.addEventListener('pointerdown',e=>{if(!menu.contains(e.target as Node))this.close();},{...options,capture:true});window.addEventListener('blur',()=>this.close(),options);window.addEventListener('resize',()=>this.close(),options);document.addEventListener('scroll',e=>{if(!menu.contains(e.target as Node))this.close();},{...options,capture:true});
  menu.onkeydown=e=>{const list=items(),index=list.indexOf(document.activeElement as HTMLButtonElement);if(e.key==='Escape'){e.preventDefault();e.stopPropagation();this.close(true);}else if(['ArrowDown','ArrowUp','Home','End'].includes(e.key)){e.preventDefault();const next=e.key==='Home'?0:e.key==='End'?list.length-1:(index+(e.key==='ArrowDown'?1:-1)+list.length)%list.length;list[next]?.focus();}else if(e.key==='Tab')this.close();};
 }
}
