import * as Blockly from 'blockly';
import type {Shape,SyntaxResult} from './model';
import {documentShape,render} from './model';
export interface ProgramBlock extends Blockly.BlockSvg {header:string;suffix:string;count:number;rebuild:()=>void;grow:()=>void;shrink:()=>void;remove:(i:number)=>void;swap:(i:number,j:number)=>void;saveExtraState:()=>any;loadExtraState:(s:any)=>void}
const glyph=(s:string)=>'data:image/svg+xml,'+encodeURIComponent(`<svg xmlns="http://www.w3.org/2000/svg" width="18" height="18"><text x="2" y="14" fill="white" font-size="16">${s}</text></svg>`);
Blockly.Blocks['prefix_program']={
 init(this:ProgramBlock){this.header='Prefix';this.suffix='\n';this.count=1;this.setColour(165);this.setDeletable(false);this.setInputsInline(false);this.rebuild();this.setTooltip('本文件唯一的 Prefix 根。内部从上到下执行；＋增加位置，−优先删除末尾空位置，否则删除最后一棵子树。右键语句可删除或排序，所有操作均可撤销。');},
 saveExtraState(this:ProgramBlock){return {header:this.header,suffix:this.suffix,count:this.count};},
 loadExtraState(this:ProgramBlock,s:{header:string;suffix:string;count:number}){this.header=s.header;this.suffix=s.suffix;this.count=s.count;this.rebuild();},
 grow(this:ProgramBlock){const group=Blockly.Events.getGroup();Blockly.Events.setGroup(group||true);try{const old=JSON.stringify(this.saveExtraState());this.count++;this.rebuild();Blockly.Events.fire(new Blockly.Events.BlockChange(this,'mutation',null,old,JSON.stringify(this.saveExtraState())));}finally{Blockly.Events.setGroup(group||false);}},
 shrink(this:ProgramBlock){let index=this.count-1;for(let i=this.count-1;i>=0;i--)if(!this.getInputTargetBlock('item'+i)){index=i;break;}this.remove(index);},
 remove(this:ProgramBlock,index:number){if(index<0||index>=this.count)return;const group=Blockly.Events.getGroup();Blockly.Events.setGroup(group||true);try{
  const old=JSON.stringify(this.saveExtraState()),children=Array.from({length:this.count},(_,i)=>this.getInputTargetBlock('item'+i));
  for(let i=index;i<this.count;i++)if(children[i])this.getInput('item'+i)!.connection!.disconnect();
  children[index]?.dispose(false);children.splice(index,1);this.count=Math.max(1,this.count-1);this.rebuild();
  Blockly.Events.fire(new Blockly.Events.BlockChange(this,'mutation',null,old,JSON.stringify(this.saveExtraState())));
  for(let i=index;i<children.length;i++)if(children[i])this.getInput('item'+i)!.connection!.connect(children[i]!.previousConnection!);
 }finally{Blockly.Events.setGroup(group||false);}},
 swap(this:ProgramBlock,i:number,j:number){if(j<0||j>=this.count)return;const a=this.getInput('item'+i)!.connection!,b=this.getInput('item'+j)!.connection!,x=a.targetConnection,y=b.targetConnection;const group=Blockly.Events.getGroup();Blockly.Events.setGroup(group||true);try{if(x)a.disconnect();if(y)b.disconnect();if(y)a.connect(y);if(x)b.connect(x);}finally{Blockly.Events.setGroup(group||false);}},
 rebuild(this:ProgramBlock){const connections=new Map(this.inputList.map(i=>[i.name,i.connection?.targetConnection]));for(const i of [...this.inputList])this.removeInput(i.name);this.appendDummyInput('title').appendField('Prefix').appendField(new Blockly.FieldImage(glyph('+'),18,18,'增加语句位置',()=>this.grow())).appendField(new Blockly.FieldImage(glyph('−'),18,18,'删减子树（优先移除空位置，可撤销）',()=>this.shrink()));for(let i=0;i<this.count;i++){const input=this.appendStatementInput('item'+i).setCheck('VshStatement');input.appendField(String(i+1));const old=connections.get(input.name);if(old)input.connection!.connect(old);}}
};
export function programPosition(block:Blockly.Block):{root:ProgramBlock;index:number}|null{
 let child=block,parent=child.getParent();while(parent&&parent.type!=='prefix_program'){child=parent;parent=child.getParent();}
 if(!parent)return null;const root=parent as ProgramBlock;for(let index=0;index<root.count;index++)if(root.getInputTargetBlock('item'+index)===child)return {root,index};return null;
}
export function statementMenu(block:Blockly.Block,options:any[]){const position=programPosition(block);if(!position)return;const {root,index}=position;
 options.push({text:'语句上移  Alt+↑',enabled:index>0,callback:()=>root.swap(index,index-1)},{text:'语句下移  Alt+↓',enabled:index<root.count-1,callback:()=>root.swap(index,index+1)},{text:'删除整条语句及子树（可撤销）',enabled:true,callback:()=>root.remove(index)});
}
export function appendToProgram(block:Blockly.Block,root:ProgramBlock){
 const group=Blockly.Events.getGroup();Blockly.Events.setGroup(group||true);try{let index=0;for(let i=0;i<root.count;i++)if(root.getInputTargetBlock('item'+i))index=i+1;if(index>=root.count)root.grow();root.getInput('item'+index)!.connection!.connect(block.previousConnection!);if(index===root.count-1)root.grow();}finally{Blockly.Events.setGroup(group||false);}
}
export function programState(result:SyntaxResult,serialize:(s:Shape,ids?:boolean,statement?:boolean)=>any){
 const doc=documentShape(result);const index=doc.children.findIndex(n=>n.kind==='symbol'&&n.segments[0].trim()==='Prefix');
 if(doc.children.length&&(index<0||doc.children.slice(0,index).some(n=>n.kind!=='Compile'||!['True','False'].includes(n.children[0]?.segments[0].trim()))))throw Error('文件必须以 Prefix 开头（可带 Compile 文件头）');
 const statements=doc.children.slice(index+1);if(statements.some(n=>n.kind==='symbol'&&n.segments[0].trim()==='Prefix'))throw Error('每个文件只能有一个 Prefix');
 const header=index>=0?doc.children.slice(0,index+1).map((n,i)=>doc.segments[i]+render(n)).join(''):'Prefix';
 return {type:'prefix_program',id:'program',extraState:{header,suffix:index>=0?(doc.segments.at(-1)??''):'\n',count:statements.length+1},inputs:Object.fromEntries(statements.map((s,i)=>{const block=serialize(s,true,true);block.extraState.leading=doc.segments[i+index+1]||'\n';return ['item'+i,{block}];}))};

}
export function programSource(root:ProgramBlock,read:(b:any)=>Shape):string{
 const segments=[root.header],children:Shape[]=[];
 for(let i=0;i<root.count;i++){const child=root.getInputTargetBlock('item'+i) as (Blockly.Block&{leading?:string})|null;if(!child)continue;segments[segments.length-1]+=(child.leading||'\n');children.push(read(child));segments.push('');}
 segments[segments.length-1]+=root.suffix;
 return render({id:'program',kind:'program',segments,children,start:0,end:0});
}
export function isStatement(s:Shape):boolean{return ['Var','Assign','Def','Class','Struct','Import','Export','Document','Library','Do','Return','Throw','If','For','While','ForEach','Try','Scope','Field','Public','Private','Protected','Override','Init'].includes(s.kind)||['Nop','Break','Gap','Exit'].includes(s.segments[0].trim())||s.kind==='Compile'&&s.children[0]?.segments[0].trim().match(/^(True|False)$/)!==null;}
