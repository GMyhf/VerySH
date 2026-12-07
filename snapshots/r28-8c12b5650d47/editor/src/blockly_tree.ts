import * as Blockly from 'blockly/core';
import {clone,text,makeTree,hole,listNode,leafNode,statement,expression,slot,accepts,insertChild,removeChild,type TreeNode,type Slot} from './syntax_tree';
import {fieldIcon} from './icons';

export interface NodeData {node:TreeNode;context:Slot;sequence:boolean;implicit?:boolean}
export interface TreeHost {
 validateLeaf(block:AstBlock,value:string):string|null;
 resizeList(block:AstBlock,delta:number):void;
 context(block:AstBlock,options:(Blockly.ContextMenuRegistry.LegacyContextMenuOption|Blockly.ContextMenuRegistry.ContextMenuOption)[]):void;
 tooltip(block:AstBlock):string;
 decorate(block:AstBlock):void;
}
export type AstBlock=Blockly.BlockSvg & {vsh?:NodeData};
export type AstWorkspace=Blockly.WorkspaceSvg & {treeHost?:TreeHost};
const sequence=(node:TreeNode,context:Slot)=>node.kind==='Prefix'||listNode(node)&&context.role==='body';
const roleColour:Record<string,string>={type:'#8661b1',name:'#3c82aa',selector:'#a77e36',string:'#a87d3e',keyword:'#a15b99',args:'#378e80',params:'#378e80',names:'#378e80',body:'#378e80',options:'#378e80',indices:'#378e80'};
export function colour(node:TreeNode,context:Slot){
 if(context.binding==='module')return '#ab724b';
 if(context.role==='type'||context.binding==='type')return '#8661b1';
 if(context.binding==='function')return '#a77e36';
 if(node.kind==='number')return /\./.test(text(node))?'#368a89':'#3f87a6';
 if(node.kind==='string'||node.kind==='&'&&node.children.length===1)return '#a1813f';
 if(['True','False'].includes(text(node)))return '#a35f86';
 if(node.kind==='Prefix'||listNode(node))return '#378e80';
 if(statement(node))return '#4c78a6';
 if(node.kind==='Call'||node.kind==='Function')return '#a77e36';
 if(node.kind==='From')return '#ab724b';
 if(node.kind==='symbol')return roleColour[context.role]??'#3c82aa';
 return '#8069ae';
}
export function buildInputs(block:AstBlock,data:NodeData){
 block.vsh=clone(data);const {node,context}=data;
 for(const input of [...block.inputList])block.removeInput(input.name);
 const host=(block.workspace as AstWorkspace).treeHost;
 const head=block.appendDummyInput('HEAD');
 if(leafNode(node)&&node.kind!=='empty'){
  head.appendField(new Blockly.FieldTextInput(text(node),(value)=>host?host.validateLeaf(block,value):value),'TEXT');
 }else{
  head.appendField(node.kind==='empty'?'待补全':listNode(node)&&node.kind!=='Prefix'?'( '+context.label+' )':node.kind,'TITLE');
  if(listNode(node)){
   head.appendField(new Blockly.FieldImage(fieldIcon('add'),17,17,'增加槽位',()=>host?.resizeList(block,1)),'ADD');
   head.appendField(new Blockly.FieldImage(fieldIcon('remove'),17,17,'减少槽位',()=>host?.resizeList(block,-1)),'REMOVE');
  }
 }
 if(data.sequence)block.appendStatementInput('BODY').setCheck('Statement');
 else node.children.forEach((_child,i)=>{const s=slot(node,i,context.role);(s.role==='statement'?block.appendStatementInput('P'+i).setCheck('Statement'):block.appendValueInput('P'+i)).appendField(s.label);});
 const isStatement=statement(node)||node.kind==='empty'&&context.role==='statement';
 if(node.kind==='Prefix'){block.setDeletable(false);block.setOutput(false);block.setPreviousStatement(false);block.setNextStatement(false);}
 else if(isStatement){block.setOutput(false);block.setPreviousStatement(true,'Statement');block.setNextStatement(context.label!=='成员定义','Statement');}
 else {block.setPreviousStatement(false);block.setNextStatement(false);block.setOutput(true);}
 block.setColour(colour(node,context));
 // Compact only a row of independent leaf blocks. Complex operands stay vertical.
 block.setInputsInline(!data.sequence&&node.children.every(leafNode));
 block.setTooltip(()=>host?.tooltip(block)??node.help??text(node));
 block.customContextMenu=(options)=>host?.context(block,options);
 host?.decorate(block);
}
Blockly.Blocks['verysh_node']={
 init(this:AstBlock){this.appendDummyInput('HEAD').appendField('节点');},
 saveExtraState(this:AstBlock){return clone(this.vsh);},
 loadExtraState(this:AstBlock,data:NodeData){buildInputs(this,data);},
};

/** Native connection safety plus the roles defined by the shared syntax tree. */
export class VeryShChecker extends Blockly.ConnectionChecker {
 override doTypeChecks(a:Blockly.Connection,b:Blockly.Connection){
  if(a.type===Blockly.ConnectionType.INPUT_VALUE||b.type===Blockly.ConnectionType.INPUT_VALUE){
   const input=a.type===Blockly.ConnectionType.INPUT_VALUE?a:b,output=input===a?b:a;
   const parent=input.getSourceBlock() as AstBlock,child=output.getSourceBlock() as AstBlock;
   if(!parent.vsh||!child.vsh)return false;
   const field=parent.inputList.find(i=>i.connection===input),index=Number(field?.name.slice(1));
   const fits=(s:Slot,n:TreeNode):boolean=>n.kind==='empty'||accepts(s,n)&&n.children.every((c,i)=>fits(slot(n,i,s.role),c));
   return !!field&&fits(slot(parent.vsh.node,index,parent.vsh.context.role),readBlock(child));
  }
  return super.doTypeChecks(a,b);
 }
}
Blockly.registry.register(Blockly.registry.Type.CONNECTION_CHECKER,'verysh',VeryShChecker,true);

export function blockState(node:TreeNode,context:Slot={role:node.originRole??'any',label:'节点'},ids=true):Blockly.serialization.blocks.State {
 if(context.role==='statement'&&expression(node)){
  const wrapper={...clone(node),uid:'frame-'+node.uid,kind:'Do',segments:['',''],children:[node]};
  const state=blockState(wrapper,context,ids);state.extraState.implicit=true;return state;
 }
 const seq=sequence(node,context),data:NodeData={node:clone(node),context,sequence:seq};
 const state:Blockly.serialization.blocks.State={type:'verysh_node',...(ids?{id:node.uid}:{}),extraState:data};
 if(leafNode(node)&&node.kind!=='empty')state.fields={TEXT:text(node)};
 if(seq){let chain:Blockly.serialization.blocks.State|undefined;for(let i=node.children.length-1;i>=0;i--){const next=blockState(node.children[i],slot(node,i,context.role),ids);if(chain)next.next={block:chain};chain=next;}if(chain)state.inputs={BODY:{block:chain}};}
 else {state.inputs={};node.children.forEach((child,i)=>{if(child.kind!=='empty')state.inputs!['P'+i]={block:blockState(child,slot(node,i,context.role),ids)};});}
 return state;
}
function childrenInOrder(node:TreeNode,children:TreeNode[],role:Slot['role']){
 // Preserve original gaps/comments when a child is removed or inserted.
 const ids=new Set(children.map(c=>c.uid));
 for(let i=node.children.length-1;i>=0;i--)if(!ids.has(node.children[i].uid))removeChild(node,i);
 for(let i=0;i<children.length;i++)if(!node.children.some(c=>c.uid===children[i].uid))insertChild(node,i,children[i],role);
 node.children=children;
}
export function readBlock(block:AstBlock):TreeNode{
 if(!block.vsh)throw Error('缺少 VerySh 节点');
 if(block.vsh.implicit){const child=block.getInputTargetBlock('P0') as AstBlock|null;return child?readBlock(child):hole();}
 const node=clone(block.vsh.node);node.uid=block.id;
 if(leafNode(node)&&node.kind!=='empty'){node.segments=[String(block.getFieldValue('TEXT')??text(node))];return node;}
 if(block.vsh.sequence){const children:TreeNode[]=[];let child=block.getInputTargetBlock('BODY') as AstBlock|null;while(child&&!child.isInsertionMarker()){children.push(readBlock(child));child=child.getNextBlock() as AstBlock|null;}childrenInOrder(node,children,'body');}
 else node.children=node.children.map((old,i)=>{const child=block.getInputTargetBlock('P'+i) as AstBlock|null;return child&&!child.isInsertionMarker()?readBlock(child):old.kind==='empty'?old:hole();});
 return node;
}
export function nodeData(node:TreeNode,context:Slot):NodeData{return {node,context,sequence:sequence(node,context)};}
export function isValue(node:TreeNode){return expression(node);}
