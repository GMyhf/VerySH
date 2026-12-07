import type * as Blockly from 'blockly';
export const blockHelp=new WeakMap<Blockly.Workspace,(block:Blockly.Block)=>void>();
export function helpMenu(block:Blockly.Block,options:any[]){options.push({text:'查看帮助',enabled:!!blockHelp.get(block.workspace),callback:()=>blockHelp.get(block.workspace)?.(block)});}
