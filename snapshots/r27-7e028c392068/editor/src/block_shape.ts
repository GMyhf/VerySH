export type ConnectorKind='root'|'statement'|'value'|'boolean'|'list';
export interface ShapeOptions {kind?:ConnectorKind;head?:number;sequence?:boolean;sockets?:number[]}
// Both halves use the same 5-pixel notch and 23/28/39/44 x coordinates.
// Connected statement rows overlap by 6px, so tabs actually meet sockets.
export function blockPath(width:number,height:number,branch:boolean,options:ShapeOptions={}){
 const w=Math.max(62,width),h=Math.max(28,height),kind=options.kind??'statement',sequence=options.sequence??true,head=Math.max(28,options.head??32),statement=kind==='statement';
 if(kind==='boolean'&&!branch)return `M 11 1 H ${w-11} L ${w-1} ${h/2} L ${w-11} ${h-1} H 11 L 1 ${h/2} Z`;
 const top=kind==='root'?`M 7 1 H 20 Q 36 -9 55 1 H ${w-7} Q ${w-1} 1 ${w-1} 7`:statement?`M 7 1 H 23 L 28 6 H 39 L 44 1 H ${w-7} Q ${w-1} 1 ${w-1} 7`:`M 12 1 H ${w-7} Q ${w-1} 1 ${w-1} 7`;
 const bottom=(right:number)=>statement?` H ${right} V ${h-6} H 44 L 39 ${h-1} H 28 L 23 ${h-6} H 7 Q 1 ${h-6} 1 ${h-12}`:` H ${right} V ${h-7} Q ${right} ${h-1} ${right-6} ${h-1} H 12 Q 8 ${h-1} 8 ${h-7}`;
 const anchor=branch?head/2:h/2,close=()=>kind==='root'||statement?' V 7 Q 1 1 7 1 Z':` V ${anchor+6} H 5 Q 1 ${anchor+6} 1 ${anchor} Q 1 ${anchor-6} 5 ${anchor-6} H 8 V 7 Q 8 1 12 1 Z`;
 if(!branch)return top+` V ${h-12}`+bottom(w-1)+close();
 let mouth=` V ${head}`+(sequence?` H 62 L 57 ${head+5} H 46 L 41 ${head} H 18`:' H 18');
 for(const y of [...new Set(options.sockets??[])].sort((a,b)=>a-b))if(y>head+8&&y<h-26)mouth+=` V ${y-6} Q 10 ${y-6} 10 ${y} Q 10 ${y+6} 18 ${y+6}`;
 mouth+=` V ${h-20}`+(sequence?` H 41 L 46 ${h-15} H 57 L 62 ${h-20}`:' H 62');
 return top+mouth+bottom(68)+close();
}
