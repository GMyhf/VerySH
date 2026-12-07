"""Emit four inspectable, equivalent single-threaded benchmark programs.

This deliberately restricted Python-AST emitter is benchmark infrastructure,
not a new Python front end for VerySh. Unsupported constructs fail explicitly.
"""
import ast,json
from pathlib import Path

PY_SUPPORT=r'''
import sys,time,math,re,json
def ints(n): return [0]*n
def floats(n): return [0.0]*n
def length(v): return len(v)
def keys(v): return list(v)
def push(v,x): v.append(x)
def get(v,k): return v[k]
def put(v,k,x): v[k]=x
def has(v,k): return k in v
def slice_text(s,i,n): return s[i:i+n]
def byte_at(s,i): return ord(s[i])
def char_text(n): return chr(n)
def upper(s): return s.upper()
def lower(s): return s.lower()
def text(n): return str(n)
def fixed(n,p): return format(n,'.'+str(p)+'f')
def root(n): return math.sqrt(n)
def emit(s): sys.stdout.buffer.write((s+'\n').encode('ascii'))
def write(s): sys.stdout.buffer.write(s.encode('ascii'))
def write_byte(n): sys.stdout.buffer.write(bytes([n]))
_eof=False
def next_line():
 global _eof
 s=sys.stdin.readline();_eof=not s
 return s.rstrip('\n')
def line_eof(): return _eof
def read_all(): return sys.stdin.read()
def re_count(p,s): return len(re.findall(p,s))
def re_sub(p,r,s): return re.sub(p,r,s)
def big_mul(a,b): return str(int(a)*b)
def big_add(a,b): return str(int(a)+int(b))
def big_cmp(a,b): return (int(a)>int(b))-(int(a)<int(b))
def big_div(a,b): return int(a)//int(b)
def arg_int(): return int(sys.argv[1])
'''
JS_SUPPORT=r'''
const fs=require('node:fs'),{performance}=require('node:perf_hooks');
const ints=n=>Array(n).fill(0),floats=n=>Array(n).fill(0.0);
const keys=x=>Array.from(x.keys());
const length=x=>x instanceof Map?x.size:x.length,push=(a,v)=>a.push(v),get=(a,k)=>a instanceof Map?a.get(k):a[k],put=(a,k,v)=>a instanceof Map?a.set(k,v):(a[k]=v),has=(a,k)=>a.has(k);
const slice_text=(s,i,n)=>s.slice(i,i+n),byte_at=(s,i)=>s.charCodeAt(i),char_text=n=>String.fromCharCode(n),upper=s=>s.toUpperCase(),lower=s=>s.toLowerCase(),text=String,fixed=(n,p)=>n.toFixed(p),root=Math.sqrt;
function write(s){fs.writeSync(1,s);}function emit(s){write(s+'\n');}function write_byte(n){fs.writeSync(1,Buffer.from([n]));}
let input='',eof=false,ended=false;function next_line(){for(;;){let i=input.indexOf('\n');if(i>=0){let s=input.slice(0,i);input=input.slice(i+1);eof=false;return s;}if(ended){let s=input;input='';eof=s.length===0;return s;}let b=Buffer.allocUnsafe(4096),n=fs.readSync(0,b,0,b.length,null);if(!n)ended=true;else input+=b.toString('ascii',0,n);}}
const line_eof=()=>eof,read_all=()=>fs.readFileSync(0,'ascii');
const re_count=(p,s)=>[...s.matchAll(new RegExp(p,'g'))].length,re_sub=(p,r,s)=>s.replace(new RegExp(p,'g'),r);
const big_mul=(a,b)=>(BigInt(a)*BigInt(b)).toString(),big_add=(a,b)=>(BigInt(a)+BigInt(b)).toString(),big_cmp=(a,b)=>BigInt(a)>BigInt(b)?1:BigInt(a)<BigInt(b)?-1:0;
function big_div(a,b){let x=BigInt(a),y=BigInt(b),q=x/y;if(x%y!==0n&&(x<0n)!==(y<0n))q--;return Number(q);}
const arg_int=()=>Number(process.argv[2]);
'''
RETURNS={'keys':'list[str]','ints':'list[int]','floats':'list[float]','length':'int','get':'?','put':'int','push':'int','has':'bool','slice_text':'str','byte_at':'int','char_text':'str','upper':'str','lower':'str','text':'str','fixed':'str','root':'float','next_line':'str','line_eof':'bool','read_all':'str','re_count':'int','re_sub':'str','big_mul':'str','big_add':'str','big_cmp':'int','big_div':'int','arg_int':'int'}
VSH={'slice_text':'BSlice','byte_at':'BByte','upper':'BUpper','lower':'BLower','fixed':'BFixed','root':'sqrt','next_line':'BNextLine','line_eof':'BLineEOF','read_all':'BReadAll','re_count':'BReCount','re_sub':'BReSub','big_mul':'BBigMul','big_add':'BBigAdd','big_cmp':'BBigCmp','big_div':'BBigDiv'}
CPP={'keys':'Bench::keys','ints':'Bench::filled<int>','floats':'Bench::filled<double>','length':'Bench::length','get':'Bench::get','put':'Bench::set','push':'Bench::push','has':'Bench::has','slice_text':'Bench::slice','byte_at':'Bench::byte_at','upper':'Bench::upper','lower':'Bench::lower','fixed':'Bench::fixed','root':'std::sqrt','next_line':'Bench::next_line','line_eof':'Bench::line_eof','read_all':'Bench::read_all','re_count':'Bench::re_count','re_sub':'Bench::re_sub','big_mul':'Bench::big_mul','big_add':'Bench::big_add','big_cmp':'Bench::big_cmp','big_div':'Bench::big_div'}

def typename(node):
    return ast.unparse(node).replace(' ','')
def vtype(t):
    return {'int':'Int','float':'Double','str':'String','bool':'Bool'}.get(t,'List'if t.startswith('list[')else'Map'if t.startswith('dict[')else t.strip("'\""))
def ctype(t):
    if t.startswith('list['):return 'Bench::List<'+ctype(t[5:-1])+'>'
    if t.startswith('dict['):return 'Bench::Map'
    return {'int':'int','float':'double','str':'std::string','bool':'bool'}.get(t,'std::shared_ptr<'+t.strip("'\"")+'>')
def vstring(s):return '& "'+s.replace('$','$$').replace('"','$"').replace('\n','$n').replace('\t','$t').replace('\r','$r')+'"'

class Emitter:
    def __init__(self,tree,language):
        self.tree=tree;self.lang=language;self.env={};self.classes={n.name:[(x.target.id,typename(x.annotation))for x in n.body if isinstance(x,ast.AnnAssign)]for n in tree.body if isinstance(n,ast.ClassDef)}
        self.functions={n.name:typename(n.returns)for n in tree.body if isinstance(n,ast.FunctionDef)}
    def type(self,n):
        if isinstance(n,ast.Name):return self.env.get(n.id,'?')
        if isinstance(n,ast.Constant):return 'bool'if isinstance(n.value,bool)else'int'if isinstance(n.value,int)else'float'if isinstance(n.value,float)else'str'if isinstance(n.value,str)else'?'
        if isinstance(n,ast.Attribute):return dict(self.classes[self.type(n.value).strip("'\"")])[n.attr]
        if isinstance(n,ast.BinOp):
            a,b=self.type(n.left),self.type(n.right)
            return 'float'if isinstance(n.op,ast.Div)or'float'in(a,b)else'str'if'str'in(a,b)else'int'
        if isinstance(n,(ast.Compare,ast.BoolOp,ast.UnaryOp)):return 'bool'if not isinstance(n,ast.UnaryOp)or isinstance(n.op,ast.Not)else self.type(n.operand)
        if isinstance(n,ast.Call):
            name=n.func.id
            if name=='get':
                t=self.type(n.args[0]);return t[5:-1]if t.startswith('list[')else'int'
            return self.functions.get(name,RETURNS.get(name,name if name in self.classes else '?'))
        return '?'
    def expr(self,n,hint=None):
        L=self.lang;E=self.expr
        if isinstance(n,ast.Name):return ('@ '+n.id)if L=='vsh'and self.type(n)=='str'else n.id
        if isinstance(n,ast.Constant):
            if n.value is None:return 'Null'if L=='vsh'else'nullptr'if L=='cpp'else'null'
            if isinstance(n.value,str):return vstring(n.value)if L=='vsh'else ('std::string('+json.dumps(n.value)+')'if L=='cpp'else json.dumps(n.value))
            if isinstance(n.value,bool):return ('True'if n.value else'False')if L=='vsh'else str(n.value).lower()
            return repr(n.value)
        if isinstance(n,ast.Attribute):return 'Member '+n.attr+' '+E(n.value)if L=='vsh'else E(n.value)+('->'if L=='cpp'else'.')+n.attr
        if isinstance(n,ast.List):
            if L=='vsh':return 'List ( '+' '.join(E(x)for x in n.elts)+' )'
            if L=='cpp':
                t=hint[5:-1]if hint and hint.startswith('list[')else self.type(n.elts[0]);return 'Bench::list<'+ctype(t)+'>({'+','.join(E(x,t)for x in n.elts)+'})'
            return '['+','.join(E(x)for x in n.elts)+']'
        if isinstance(n,ast.Dict):assert not n.keys;return 'Map ()'if L=='vsh'else'Bench::map()'if L=='cpp'else'new Map()'
        if isinstance(n,ast.UnaryOp):
            if isinstance(n.op,ast.Not):return '! '+E(n.operand)if L=='vsh'else'(!'+E(n.operand)+')'
            return '- 0 '+E(n.operand)if L=='vsh'else'(-'+E(n.operand)+')'
        if isinstance(n,ast.BinOp):
            op={ast.Add:'+',ast.Sub:'-',ast.Mult:'*',ast.Div:'/',ast.Mod:'%',ast.BitAnd:'&',ast.BitOr:'|',ast.BitXor:'^',ast.FloorDiv:'//'}[type(n.op)];a,b=E(n.left),E(n.right)
            if op=='//':return 'Int / * 1.0 '+a+' '+b if L=='vsh'else'((int)std::floor((double)('+a+')/('+b+')))'if L=='cpp'else'Math.floor(('+a+')/('+b+'))'
            if op=='/'and L=='vsh'and self.type(n.left)!='float'and self.type(n.right)!='float':a='* 1.0 '+a
            return op+' '+a+' '+b if L=='vsh'else'('+a+' '+op+' '+b+')'
        if isinstance(n,ast.BoolOp):
            op='&&'if isinstance(n.op,ast.And)else'||';values=[E(x)for x in n.values]
            if L=='vsh':
                result=values[-1]
                for x in reversed(values[:-1]):result=op+' '+x+' '+result
                return result
            return '('+(' '+op+' ').join(values)+')'
        if isinstance(n,ast.Compare):
            assert len(n.ops)==1
            op={ast.Eq:'==',ast.NotEq:'!=',ast.Lt:'<',ast.LtE:'<=',ast.Gt:'>',ast.GtE:'>='}[type(n.ops[0])];a,b=E(n.left),E(n.comparators[0])
            if L=='vsh'and b=='Null':return ('! 'if op=='!='else'')+'IsNull '+a
            if L=='vsh'and self.type(n.left)=='str':
                if op in('==','!='):return ('! 'if op=='!='else'')+'Call TextEqual ( '+a+' '+b+' )'
                if op in('>','>='):a,b=b,a
                return ('! 'if op in('<=','>=')else'')+'Call BLess ( '+(b+' '+a if op in('<=','>=')else a+' '+b)+' )'
            return op+' '+a+' '+b if L=='vsh'else'('+a+' '+op+' '+b+')'
        if isinstance(n,ast.Call):
            name=n.func.id;args=[E(x)for x in n.args]
            if L=='vsh':
                if name in self.classes:return 'New '+name+' ( '+' '.join(args)+' )'
                if name=='get':return ('MapGet'if self.type(n.args[0]).startswith('dict[')else'ListGet')+' '+' '.join(args)
                if name=='put':return ('MapSet'if self.type(n.args[0]).startswith('dict[')else'ListSet')+' '+' '.join(args)
                if name=='push':return 'ListPush '+' '.join(args)
                if name=='has':return 'MapHas '+' '.join(args)
                if name=='length':return ('Call TextLength ( '+args[0]+' )')if self.type(n.args[0])=='str'else('MapSize 'if self.type(n.args[0]).startswith('dict[')else'ListSize ')+args[0]
                if name=='text':return '$ '+args[0]
                if name=='char_text':return '$ Char '+args[0]
                if name=='arg_int':return 'Call IntField ( Call Arg ( 0 ) 0 )'
                return 'Call '+VSH.get(name,{'emit':'BEmit','write':'BWrite','write_byte':'BWriteByte'}.get(name,name))+' ( '+' '.join(args)+' )'
            if L=='cpp':
                if name in self.classes:return 'std::make_shared<'+name+'>('+','.join(args)+')'
                if name in('ints','floats'):args+=['0'if name=='ints'else'0.0']
                if name=='text':return 'std::to_string('+args[0]+')'
                if name=='char_text':return 'std::string(1,(char)'+args[0]+')'
                if name=='arg_int':return 'std::stoi(bench_argv[1])'
                if name=='emit':return '(std::cout << '+args[0]+' << "\\n")'
                if name=='write':return '(std::cout << '+args[0]+')'
                if name=='write_byte':return 'std::cout.put((char)'+args[0]+')'
                return CPP.get(name,name)+'('+','.join(args)+')'
            return ('new '+name if name in self.classes else name)+'('+','.join(args)+')'
        raise ValueError(ast.dump(n))
    def block(self,nodes,indent=1):return '\n'.join(self.statement(n,indent)for n in nodes)
    def statement(self,n,indent):
        L=self.lang;pad='    '*indent;E=self.expr
        if isinstance(n,ast.AnnAssign):
            name=n.target.id;t=typename(n.annotation);self.env[name]=t;value=E(n.value,t)
            return pad+('Var '+vtype(t)+' '+name+' '+value if L=='vsh'else(ctype(t)if L=='cpp'else'let')+' '+name+' = '+value+';')
        if isinstance(n,(ast.Assign,ast.AugAssign)):
            target=n.targets[0]if isinstance(n,ast.Assign)else n.target
            value=E(n.value)if isinstance(n,ast.Assign)else E(ast.BinOp(left=target,op=n.op,right=n.value))
            return pad+('Assign '+E(target)+' '+value if L=='vsh'else E(target)+' = '+value+';')
        if isinstance(n,ast.Expr):return pad+('Do '+E(n.value)if L=='vsh'else E(n.value)+';')
        if isinstance(n,ast.Return):return pad+('Return '+E(n.value)if L=='vsh'else'return '+E(n.value)+';')
        if isinstance(n,(ast.Break,ast.Continue)):return pad+('Break'if isinstance(n,ast.Break)else'Gap')if L=='vsh'else pad+('break;'if isinstance(n,ast.Break)else'continue;')
        if isinstance(n,ast.If):
            cond=E(n.test);a=self.block(n.body,indent+1);b=self.block(n.orelse,indent+1)
            return pad+'If '+cond+' (\n'+a+'\n'+pad+') (\n'+b+'\n'+pad+')'if L=='vsh'else pad+'if ('+cond+') {\n'+a+'\n'+pad+'}'+(' else {\n'+b+'\n'+pad+'}'if b else'')
        if isinstance(n,ast.While):
            cond=E(n.test);body=self.block(n.body,indent+1)
            return pad+'While '+cond+' (\n'+body+'\n'+pad+')'if L=='vsh'else pad+'while ('+cond+') {\n'+body+'\n'+pad+'}'
        if isinstance(n,ast.For):
            assert isinstance(n.iter,ast.Call)and n.iter.func.id=='range'
            args=n.iter.args;start=E(args[0])if len(args)>1 else'0';end=E(args[1]if len(args)>1 else args[0]);step=E(args[2])if len(args)>2 else'1';self.env[n.target.id]='int';name=n.target.id;body=self.block(n.body,indent+1)
            if L=='vsh':return pad+'For Int '+name+' From '+start+' To '+end+' Step '+step+' (\n'+body+'\n'+pad+')'
            negative=len(args)>2 and isinstance(args[2],ast.UnaryOp)
            return pad+'for ('+('int'if L=='cpp'else'let')+' '+name+'='+start+'; '+name+('>'if negative else'<')+end+'; '+name+'+='+step+') {\n'+body+'\n'+pad+'}'
        raise ValueError(ast.dump(n))
    def emit(self):
        L=self.lang;parts=[]
        if L=='cpp':parts=['#include "support.h"','char** bench_argv;']
        if L=='js':parts=[JS_SUPPORT]
        if L=='vsh':parts=['Prefix','Do Call Load ( & "io" )','Do Call Load ( & "math" )','Do Call Load ( & "bench_support" )',
            'Def List ints ( Int n ) ( Var List result List () For Int i From 0 To n ( Do ListPush result 0 ) Return result )',
            'Def List floats ( Int n ) ( Var List result List () For Int i From 0 To n ( Do ListPush result 0.0 ) Return result )',
            'Def List keys ( Map input ) ( Var List result List () ForEach ( key value ) input ( Do ListPush result key ) Return result )']
        if L=='cpp':
            for name in self.classes:parts.append('struct '+name+';')
        for name,fields in self.classes.items():
            if L=='vsh':parts.append('Class '+name+' ( '+' '.join('Public Field '+vtype(t)+' '+k for k,t in fields)+' Public Init ( '+' '.join(vtype(t)+' p_'+k for k,t in fields)+' ) ( '+' '.join('Assign Member '+k+' Self p_'+k for k,t in fields)+' ) )')
            elif L=='cpp':parts.append('struct '+name+' { '+' '.join(ctype(t)+' '+k+';'for k,t in fields)+' '+name+'('+','.join(ctype(t)+' p_'+k for k,t in fields)+'): '+','.join(k+'(p_'+k+')'for k,t in fields)+' {} };')
            else:parts.append('class '+name+' { constructor('+','.join(k for k,t in fields)+') {'+' '.join('this.'+k+'='+k+';'for k,t in fields)+'} }')
        fs=[n for n in self.tree.body if isinstance(n,ast.FunctionDef)]
        if L=='cpp':
            for f in fs:parts.append(ctype(typename(f.returns))+' '+f.name+'('+','.join(ctype(typename(a.annotation))+' '+a.arg for a in f.args.args)+');')
        for f in fs:
            self.env={a.arg:typename(a.annotation)for a in f.args.args};body=self.block(f.body)
            if L=='vsh':parts.append('Def '+vtype(typename(f.returns))+' '+f.name+' ( '+' '.join(vtype(typename(a.annotation))+' '+a.arg for a in f.args.args)+' ) (\n'+body+'\n)')
            elif L=='cpp':parts.append(ctype(typename(f.returns))+' '+f.name+'('+','.join(ctype(typename(a.annotation))+' '+a.arg for a in f.args.args)+') {\n'+body+'\n}')
            else:parts.append('function '+f.name+'('+','.join(a.arg for a in f.args.args)+') {\n'+body+'\n}')
        if L=='vsh':parts+=['Do Call BBinary ()','Var Double bench_started Call BClock ()','Do Call Main ()','Do Call BReport ( bench_started )']
        elif L=='cpp':parts.append('int main(int argc,char** argv){bench_argv=argv;Bench::binary_output();double started=Bench::clock();Main();Bench::report(started);}')
        else:parts.append('let bench_started=performance.now();Main();fs.writeSync(2,JSON.stringify({body_ms:performance.now()-bench_started})+"\\n");')
        return '\n'.join(parts)+'\n'

def generate(source,destination):
    tree=ast.parse(source);destination=Path(destination);destination.mkdir(parents=True,exist_ok=True)
    # Python classes in the common source are field declarations; give them the
    # same positional constructors emitted for the other three languages.
    python=PY_SUPPORT
    for n in tree.body:
        if isinstance(n,ast.ClassDef):
            names=[x.target.id for x in n.body if isinstance(x,ast.AnnAssign)]
            python+='\nclass '+n.name+':\n def __init__(self,'+','.join(names)+'):\n'+''.join('  self.'+name+'='+name+'\n'for name in names)
        else:python+='\n'+ast.unparse(n)+'\n'
    python+='\nbench_started=time.perf_counter();Main();sys.stdout.flush();sys.stderr.write(json.dumps({"body_ms":(time.perf_counter()-bench_started)*1000})+"\\n")\n'
    (destination/'main.py').write_text(python,encoding='utf8')
    for language,suffix in [('vsh','verysh'),('js','cjs'),('cpp','cpp')]:
        (destination/('main.'+suffix)).write_text(Emitter(tree,language).emit(),encoding='utf8')
