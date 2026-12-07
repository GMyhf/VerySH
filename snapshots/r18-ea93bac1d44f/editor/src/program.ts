import * as Blockly from 'blockly';
import type {Shape,SyntaxResult} from './model';
import {documentShape,render} from './model';
export interface ProgramBlock extends Blockly.BlockSvg {header:string;suffix:string;count:number;rebuild:()=>void;grow:()=>void;swap:(i:number,j:number)=>void;saveExtraState:()=>any;loadExtraState:(s:any)=>void}
const glyph=(s:string)=>'data:image/svg+xml,'+encodeURIComponent(`<svg xmlns="http://www.w3.org/2000/svg" width="18" height="18"><text x="2" y="14" fill="white" font-size="16">${s}</text></svg>`);
Blockly.Blocks['prefix_program']={
 init(this:ProgramBlock){this.header='Prefix';this.suffix='\n';this.count=1;this.setColour(165);this.setDeletable(false);this.setInputsInline(false);this.rebuild();this.setTooltip('本文件唯一的 Prefix 根。内部槽位从上到下决定执行顺序；移动整个根只改变布局。');},
 saveExtraState(this:ProgramBlock){return {header:this.header,suffix:this.suffix,count:this.count};},
 loadExtraState(this:ProgramBlock,s:{header:string;suffix:string;count:number}){this.header=s.header;this.suffix=s.suffix;this.count=s.count;this.rebuild();},
 grow(this:ProgramBlock){const old=JSON.stringify(this.saveExtraState());this.count++;this.rebuild();Blockly.Events.fire(new Blockly.Events.BlockChange(this,'mutation',null,old,JSON.stringify(this.saveExtraState())));},
 swap(this:ProgramBlock,i:number,j:number){if(j<0||j>=this.count)return;const a=this.getInput('item'+i)!.connection!,b=this.getInput('item'+j)!.connection!,x=a.targetConnection,y=b.targetConnection;const group=Blockly.Events.getGroup();Blockly.Events.setGroup(group||true);try{if(x)a.disconnect();if(y)b.disconnect();if(y)a.connect(y);if(x)b.connect(x);}finally{Blockly.Events.setGroup(group||false);}},
 rebuild(this:ProgramBlock){const connections=new Map(this.inputList.map(i=>[i.name,i.connection?.targetConnection]));for(const i of [...this.inputList])this.removeInput(i.name);this.appendDummyInput('title').appendField('Prefix').appendField(new Blockly.FieldImage(glyph('+'),18,18,'增加语句位置',()=>this.grow()));for(let i=0;i<this.count;i++){const input=this.appendStatementInput('item'+i).setCheck('VshStatement');input.appendField(String(i+1)).appendField(new Blockly.FieldImage(glyph('↑'),18,18,'语句上移',()=>this.swap(i,i-1))).appendField(new Blockly.FieldImage(glyph('↓'),18,18,'语句下移',()=>this.swap(i,i+1)));const old=connections.get(input.name);if(old)input.connection!.connect(old);}}
};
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
