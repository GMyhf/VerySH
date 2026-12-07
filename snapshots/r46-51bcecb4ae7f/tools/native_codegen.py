"""Closed-region typed lowering of the real VerySh Program model.

There is no source-language parser here. Unsupported or ambiguous programs
produce a reason, leaving execution with the shared VM. No workload names or
answers participate in eligibility, lowering, or optimization.
"""
import json,math,sys
from pathlib import Path

class Unsupported(Exception):pass
class Type:
    def __init__(self,kind=None,child=None):self.parent=None;self.kind=kind;self.child=child
    def root(self):
        if self.parent:self.parent=self.parent.root();return self.parent
        return self
    def __repr__(self):
        r=self.root();return str(r.kind)+('['+repr(r.child)+']'if r.child else'')
def unify(a,b):
    a,b=a.root(),b.root()
    if a is b:return
    def occurs(needle,value,seen=None):
        value=value.root();seen=set()if seen is None else seen
        if value is needle:return True
        if id(value)in seen:return False
        seen.add(id(value));return bool(value.child and occurs(needle,value.child,seen))
    if a.kind is None:
        if occurs(a,b):raise Unsupported('recursive container shape')
        a.parent=b;return
    if b.kind is None:
        if occurs(b,a):raise Unsupported('recursive container shape')
        b.parent=a;return
    if a.kind!=b.kind:raise Unsupported('heterogeneous or incompatible types: '+repr(a)+' / '+repr(b))
    b.parent=a
    if a.child:unify(a.child,b.child)
def numeric(t):return t.root().kind in('b','c','i','d','l')
def reference(t):return t.root().kind in('list','map')or isinstance(t.root().kind,int)
def cpp(t):
    t=t.root();k=t.kind
    if k is None:k='i';t.kind=k
    if k in('list','map'):return ('List<'if k=='list'else'Map<')+cpp(t.child)+'>*'
    if isinstance(k,int):return 'C'+str(k)+'*'
    return {'b':'bool','c':'signed char','i':'int','d':'double','l':'long long','s':'std::string','n':'std::nullptr_t'}[k]
def tag(t):
    k=t.root().kind
    return {'b':1,'c':2,'i':3,'d':4,'s':5,'list':6,'map':7,'l':9,'n':0}.get(k,k)

class Binding:
    def __init__(self,name,t,scope,slot):self.name=name;self.type=t;self.scope=scope;self.slot=slot;self.root_slot=None
    @property
    def code(self):return 'v'+str(self.slot)
class Scope:
    def __init__(self,parent,number):self.parent=parent;self.number=number;self.names={}
    def find(self,name):
        if name in self.names:return self.names[name]
        return self.parent.find(name)if self.parent else None

class Function:
    def __init__(self,model,idx):
        self.model=model;self.idx=idx;self.f=model.p['functions'][idx];self.bindings=[];self.scopes={};self.expr_bindings={};self.expr_types={};self.members={};self.methods={};self.declared={};self.scope_count=0
        if self.f['captures']:raise Unsupported('closure capture')
        self.result=model.declared_type(self.f['type']);self.params=[]
        self.root=self.new_scope(None)
        for name,t in zip(self.f['names'],self.f['types']):self.params.append(self.bind(self.root,name,model.declared_type(t)))
        if self.f['owner']:model.ensure_class(self.f['owner'])
        self.collect(self.f['body'],self.root)
    def new_scope(self,parent):s=Scope(parent,self.scope_count);self.scope_count+=1;return s
    def bind(self,scope,name,t):
        if name in scope.names:raise Unsupported('redeclared binding in the same runtime scope: '+name)
        b=Binding(name,t,scope,len(self.bindings));scope.names[name]=b;self.bindings.append(b);return b
    def collect(self,id,scope):
        st=self.model.p['stmt'][id];k=st['k'];self.scopes[id]=scope
        if k=='declare':
            if st['e']or not st['name']:raise Unsupported('array/group declaration')
            self.declared[id]=self.bind(scope,st['name'],self.model.declared_type(st['type']))
        elif k in('for','while','scope','each'):
            if k=='for'and st['type']!=3:raise Unsupported('nonlocal For induction')
            inner=self.new_scope(scope);self.scopes[('body',id)]=inner
            if k=='for':self.bind(inner,st['name'],Type('i'))
            if k=='each':
                for name in st['bindings']:self.bind(inner,name,Type())
            for child in st['c']:self.collect(child,inner)
            return
        elif k not in('empty','seq','if','assign','eval','return','break','continue'):raise Unsupported('statement '+k)
        for child in st['c']:self.collect(child,scope)
    def expr(self,id,scope,definite):
        if id in self.expr_types:return self.expr_types[id]
        p=self.model.p;e=p['expr'][id];k=e['k'];a=e['a'];children=e['c'];m=self.model
        if k=='number':t=m.declared_type(e['type'])
        elif k=='string':t=Type('s')
        elif k in('name','svar'):
            binding=None if e['s']else scope.find(e['t'])
            if binding:
                if binding.slot not in definite:raise Unsupported('binding may be used before declaration: '+e['t'])
                self.expr_bindings[id]=binding;t=binding.type
            else:
                name=e['t'];kind='constant'if e['s']else'global'
                if kind=='constant':
                    if name not in p.get('constants',{}):raise Unsupported('unresolved module constant: '+name)
                    t=Type('i')
                elif name in p['globals']:t=m.declared_type(p['globals'][name])
                elif name in p.get('constants',{}):t=Type('i')
                else:raise Unsupported('unresolved name: '+name)
                if not(numeric(t)or t.root().kind=='s'):raise Unsupported('managed or dynamic global: '+name)
                key=(kind,name);m.globals.setdefault(key,(len(m.globals),t));self.expr_bindings[id]=key
        elif k=='self':
            if not self.f['owner']:raise Unsupported('Self outside a method')
            t=Type(self.f['owner'])
        elif k=='null':t=Type('n')
        elif k in('text','cast','not','isnull','isa'):
            source=self.expr(children[0],scope,definite)
            if k=='text':
                t=Type('s');m.constraints.append(lambda s=source:m.require_scalar(s,'object rendering'))
            elif k=='cast':
                t=m.declared_type(a)
                if reference(t):raise Unsupported('object cast')
                m.convert(t,source,children[0])
            else:
                t=Type('b')
                if k=='not':m.constraints.append(lambda s=source:m.require_numeric(s))
                else:m.constraints.append(lambda s=source:m.require_reference(s))
        elif k=='binary':
            left=self.expr(children[0],scope,definite);right=self.expr(children[1],scope,definite);t=Type()
            m.deferred.append(lambda t=t,l=left,r=right,op=a:m.binary_type(t,l,r,op))
        elif k=='call':
            target=m.ensure_function(a)
            if len(children)!=len(target.params):raise Unsupported('argument count')
            for child,param in zip(children,target.params):m.convert(param.type,self.expr(child,scope,definite),child)
            t=target.result
        elif k=='native':
            meta=p['natives'].get(e['t'])
            if not meta or not(meta['effects']&1):raise Unsupported('native function has no no-callback contract: '+e['t'])
            if e['t'] in m.resources:raise Unsupported('external resource result')
            if len(children)!=len(meta['params']):raise Unsupported('native argument count')
            m.natives.setdefault(e['t'],(len(m.natives),meta))
            for child,expected in zip(children,meta['params']):
                expected_t=m.declared_type(abs(expected));actual=self.expr(child,scope,definite);m.convert(expected_t,actual,child)
                if reference(expected_t):raise Unsupported('managed native argument')
                if expected<0:
                    if p['expr'][child]['k']not in('name','svar','member'):raise Unsupported('native reference target')
                    if isinstance(self.expr_bindings.get(child),tuple):raise Unsupported('native writes a global')
                    m.constraints.append(lambda l=expected_t,r=actual:m.require_equal(l,r))
            t=m.declared_type(meta['type'])
            if reference(t):raise Unsupported('managed native result')
        elif k=='new':
            c=m.ensure_class(a);t=Type(a)
            if c['constructor']<0:
                if children:raise Unsupported('constructor count')
            else:
                target=m.ensure_function(c['constructor'])
                if len(children)!=len(target.params):raise Unsupported('constructor count')
                for child,param in zip(children,target.params):m.convert(param.type,self.expr(child,scope,definite),child)
        elif k in('member','method'):
            receiver=self.expr(children[0],scope,definite);t=Type()
            argument_types=[self.expr(child,scope,definite)for child in children[1:]]
            m.deferred.append(lambda id=id,k=k,r=receiver,t=t,args=argument_types:m.member(self,id,k,r,t,args))
        elif k=='collection':
            if a in(0,1):
                t=Type('list'if a==0 else'map',Type())
                if a==1 and len(children)%2:raise Unsupported('Map pairs')
                for i,child in enumerate(children):
                    child_t=self.expr(child,scope,definite)
                    if a==1 and i%2==0:m.convert(Type('s'),child_t,child)
                    else:unify(t.child,child_t)
            elif 2<=a<=11:
                receiver=self.expr(children[0],scope,definite);item=Type();want=Type('list'if a<=6 else'map',item);unify(receiver,want)
                if a in(2,3,7,8,9,10):
                    index_t=self.expr(children[1],scope,definite)
                    if a<=6:m.constraints.append(lambda t=index_t:m.require_numeric(t))
                    else:m.convert(Type('s'),index_t,children[1])
                if a in(3,4,8):unify(item,self.expr(children[2 if a in(3,8)else 1],scope,definite))
                t=item if a in(2,5,7)else Type('i')if a in(4,6,11)else Type('b')
            else:raise Unsupported('collection operation')
        else:raise Unsupported('expression '+k)
        self.expr_types[id]=t;return t
    def analyze(self,id,definite):
        p=self.model.p;st=p['stmt'][id];scope=self.scopes[id];k=st['k'];m=self.model;d=set(definite)
        if k=='declare':d.add(self.declared[id].slot)
        elif k=='seq':
            for child in st['c']:d=self.analyze(child,d)
        elif k=='assign':
            target=self.expr(st['e'][0],scope,d);source=self.expr(st['e'][1],scope,d)
            if isinstance(self.expr_bindings.get(st['e'][0]),tuple):raise Unsupported('assignment to a global')
            if p['expr'][st['e'][0]]['k']not in('name','svar','member'):raise Unsupported('assignment target')
            m.convert(target,source,st['e'][1])
        elif k=='eval':self.expr(st['e'][0],scope,d)
        elif k=='return':m.convert(self.result,self.expr(st['e'][0],scope,d),st['e'][0])
        elif k=='if':
            condition=self.expr(st['e'][0],scope,d);m.constraints.append(lambda t=condition:m.require_numeric(t))
            yes=self.analyze(st['c'][0],d);no=self.analyze(st['c'][1],d);d=yes&no
        elif k in('for','while','scope','each'):
            inner=self.scopes[('body',id)];inside=set(d)
            if k=='for':
                for e in st['e']:t=self.expr(e,scope,d);m.constraints.append(lambda t=t:m.require_numeric(t))
                inside.add(inner.names[st['name']].slot)
            elif k=='while':
                t=self.expr(st['e'][0],scope,d);m.constraints.append(lambda t=t:m.require_numeric(t))
            elif k=='each':
                source=self.expr(st['e'][0],scope,d);m.deferred.append(lambda s=source,st=st,inner=inner:m.each_types(s,st,inner))
                inside.update(b.slot for b in inner.names.values()if b.name in st['bindings'])
            for child in st['c']:self.analyze(child,inside)
        return d

class Model:
    resources=set('ThreadStart QueueCreate WsListen WsAccept WsConnect GetL GetFW GetCW initgraph initgraph_ex GetHWnd GetImageHDC ImageCreate ImageCopy CreatePoints CreateRect CreateMessage CreateMouseMessage CreateBuffer LineStyleBuffer FillStyleImage CreateRectRegion CreateEllipseRegion CreatePolygonRegion GetImageBuffer GetWorkingImage getlinestyle_obj getfillstyle_obj gettextstyle_obj'.split())
    def __init__(self,p,entry):
        self.p=p;self.functions={};self.classes={};self.globals={};self.natives={};self.deferred=[];self.constraints=[]
        f=p['functions'][entry]
        if f['names']or f['owner']or f['captures']or f['constructor']or f['type']not in(1,2,3,4,5,9):raise Unsupported('entry must be a closed no-argument scalar function')
        self.entry=entry;self.ensure_function(entry)
        previous=-1
        for iteration in range(128):
            pending=self.deferred;self.deferred=[];changed=False
            for job in pending:
                if job():changed=True
                else:self.deferred.append(job)
            for function in list(self.functions.values()):
                if not getattr(function,'analyzed',False):function.analyzed=True;function.analyze(function.f['body'],{b.slot for b in function.params});changed=True
            if not self.deferred and all(getattr(f,'analyzed',False)for f in self.functions.values()):break
            if not changed and previous==len(self.deferred):raise Unsupported('unresolved type/member constraints')
            previous=len(self.deferred)
        else:raise Unsupported('type analysis exceeds limit')
        for check in self.constraints:check()
        for f in self.functions.values():
            body=self.p['stmt'][f.f['body']]
            if body['k']=='seq'and len(body['c'])==1:body=self.p['stmt'][body['c'][0]]
            if len(f.params)==1 and body['k']=='return' and any(isinstance(b,tuple)for b in f.expr_bindings.values()):raise Unsupported('free name in legacy unary inline function')
        for f in self.functions.values():
            cpp(f.result)
            for b in f.bindings:cpp(b.type)
            for t in f.expr_types.values():cpp(t)
        allocating=set()
        for id,f in self.functions.items():
            if any(self.p['expr'][e]['k']=='new'or(self.p['expr'][e]['k']=='collection'and (self.p['expr'][e]['a']in(0,1,4,8)or(self.p['expr'][e]['a']==3 and f.expr_types[self.p['expr'][e]['c'][0]].root().child.root().kind=='s')))or(self.p['expr'][e]['k']=='native'and -5 in self.p['natives'][self.p['expr'][e]['t']]['params'])for e in f.expr_types)or any(self.p['stmt'][s]['k']=='each'or(self.p['stmt'][s]['k']=='assign'and f.expr_types[self.p['stmt'][s]['e'][0]].root().kind=='s')for s in f.scopes if isinstance(s,int)):allocating.add(id)
        for _ in range(len(self.functions)+1):
            before=len(allocating)
            for id,f in self.functions.items():
                calls={self.p['expr'][e]['a']for e in f.expr_types if self.p['expr'][e]['k']=='call'}|set(f.methods.values())
                if calls&allocating:allocating.add(id)
            if len(allocating)==before:break
        for id,f in self.functions.items():f.no_gc=id not in allocating
        if len(self.functions)>256:raise Unsupported('native call graph exceeds 256 functions')
        # Keep the worst native stack footprint below the Windows default stack.
        # Large/recursive frames remain on the heap-framed VM, not a wider stack.
        weights={id:256+64*(len(f.bindings)+len(f.expr_types))for id,f in self.functions.items()}
        if sum(weights.values())>256*1024:raise Unsupported('native graph exceeds conservative stack budget')
        graph={}
        for id,f in self.functions.items():
            edges={self.p['expr'][e]['a']for e in f.expr_types if self.p['expr'][e]['k']=='call'}|set(f.methods.values())
            for e in f.expr_types:
                if self.p['expr'][e]['k']=='new':
                    ctor=self.classes[self.p['expr'][e]['a']]['constructor']
                    if ctor>=0:edges.add(ctor)
            graph[id]=edges
        for start,weight in weights.items():
            if weight<=2048:continue
            pending=list(graph[start]);seen=set()
            while pending:
                id=pending.pop()
                if id==start:raise Unsupported('recursive native frame exceeds conservative stack budget')
                if id not in seen:seen.add(id);pending.extend(graph[id])
    def declared_type(self,type):
        if type in(1,2,3,4,5,9):return Type({1:'b',2:'c',3:'i',4:'d',5:'s',9:'l'}[type])
        if type in(6,7):return Type('list'if type==6 else'map',Type())
        if type>=16:
            self.ensure_class(type);return Type(type)
        raise Unsupported('dynamic, struct, external or unsupported type '+str(type))
    def ensure_class(self,type):
        if type in self.classes:return self.classes[type]
        c=self.p['objects'][type-6]
        if not c['class']or c['base']:raise Unsupported('value Struct or inheritance remains in the VM')
        self.classes[type]=c;c['field_types']=[self.declared_type(f['type'])for f in c['fields']];return c
    def ensure_function(self,id):
        if id not in self.functions:self.functions[id]=Function(self,id)
        return self.functions[id]
    def require_numeric(self,t):
        if not numeric(t):raise Unsupported('numeric expression required: '+repr(t))
    def require_scalar(self,t,why):
        if not(numeric(t)or t.root().kind=='s'):raise Unsupported(why)
    def require_reference(self,t):
        if not(reference(t)or t.root().kind=='n'):raise Unsupported('object expression required')
    def require_equal(self,a,b):
        if repr(a)!=repr(b):raise Unsupported('native reference type mismatch')
    def convert(self,dst,src,expression):
        d,s=dst.root(),src.root()
        if d.kind in('list','map')or isinstance(d.kind,int):
            if s.kind=='n':return
            unify(d,s)
        if d.kind is None or s.kind is None:
            def link():
                d,s=dst.root(),src.root()
                if d.kind is None or s.kind is None:return False
                if reference(d) and s.kind!='n':unify(d,s)
                return True
            self.deferred.append(link)
        def check():
            d,s=dst.root(),src.root()
            if numeric(d)and numeric(s):return
            if d.kind=='s'and s.kind=='s':
                if self.p['expr'][expression]['k']=='name':raise Unsupported('bare String name retains VM context rules')
                return
            if reference(d)and(s.kind=='n'or repr(d)==repr(s)):return
            raise Unsupported('unsupported conversion: '+repr(s)+' to '+repr(d))
        self.constraints.append(check)
    def binary_type(self,out,left,right,op):
        a,b=left.root().kind,right.root().kind
        if a is None or b is None:return False
        if op==1 and a==b=='s':unify(out,Type('s'));return True
        if op in(13,14)and(reference(left)or a=='n')and(reference(right)or b=='n'):unify(out,Type('b'));return True
        self.require_numeric(left);self.require_numeric(right)
        k='b'if op>=9 else ('l'if'l'in(a,b)and'd'not in(a,b)else'i')if 5<=op<=8 else'd'if'd'in(a,b)else'l'if'l'in(a,b)else max((a,b),key=lambda x:{'b':1,'c':2,'i':3}[x])
        unify(out,Type(k));return True
    def member(self,function,id,kind,receiver,out,args):
        type=receiver.root().kind
        if type is None:return False
        if not isinstance(type,int):raise Unsupported('member receiver type is not a known class')
        c=self.ensure_class(type);e=self.p['expr'][id]
        if kind=='member':
            field=next((i for i,f in enumerate(c['fields'])if f['name']==e['t']),None)
            if field is None:raise Unsupported('unknown field')
            f=c['fields'][field]
            if f['access']and function.f['owner']!=f['owner']:raise Unsupported('member access remains checked by VM')
            function.members[id]=(type,field);unify(out,c['field_types'][field])
        else:
            target=c['methods'].get(e['t'])
            if target is None:raise Unsupported('unknown method')
            f=self.ensure_function(target)
            if f.f.get('access',0)and function.f['owner']!=f.f['owner']:raise Unsupported('method access remains in VM')
            if len(args)!=len(f.params):raise Unsupported('method argument count')
            for t,b,expr in zip(args,f.params,e['c'][1:]):self.convert(b.type,t,expr)
            function.methods[id]=target;unify(out,f.result)
        return True
    def each_types(self,source,st,scope):
        k=source.root().kind
        if k is None:return False
        if k not in('list','map'):raise Unsupported('ForEach receiver')
        names=st['bindings'];key=Type('i'if k=='list'else's');value=source.root().child
        if len(names)==1:unify(scope.names[names[0]].type,key if k=='map'else value)
        else:unify(scope.names[names[0]].type,key);unify(scope.names[names[1]].type,value)
        return True

class Value:
    def __init__(self,type,code,raw=False,borrow=False):self.type=type;self.code=code;self.raw=raw;self.borrow=borrow

def string_literal(value):
    data=value.encode('utf8');return 'std::string("'+''.join('\\x%02x'%b for b in data)+'",'+str(len(data))+')'

class Emitter:
    def __init__(self,model):self.m=model;self.p=model.p;self.lines=[];self.indent=0;self.counter=0;self.fn=None;self.inline={};self.inline_path=set();self.leaf=None
    def default(self,t):
        return "nullptr" if reference(t) or t.root().kind=="n" else "std::string{}" if t.root().kind=="s" else "0.0" if t.root().kind=="d" else "false" if t.root().kind=="b" else "0"
    def line(self,text=''):self.lines.append('    '*self.indent+text)
    def unique(self,prefix='t'):self.counter+=1;return prefix+str(self.counter)
    def value(self,t,expression,raw=False,borrow=False,root=True):
        name=self.unique();decl='const auto&'if borrow else'auto'
        self.line(decl+' '+name+' = '+expression+';')
        if reference(t)and root and not self.fn.no_gc:self.line('frame.keep('+name+');')
        return Value(t,name,raw,borrow)
    def cast_code(self,value,target):
        source=value.type.root().kind;dest=target.root().kind;x=value.code
        if reference(target):return '('+cpp(target)+')'+x if source=='n'else x
        if dest=='s':
            if source=='s':return x
            if not numeric(value.type):raise Unsupported('String conversion')
            return 'text('+self.box(value).code+')'
        if source==dest and not value.raw:return x
        if dest=='b':return '('+x+' != 0)'
        if dest=='i':return 'integer((double)'+x+')'
        if dest=='c':return 'character((double)'+x+')'
        if dest=='l':return x if source=='l'else '_mm_cvttsd_si64(_mm_set_sd((double)'+x+'))'
        if dest=='d':return '(double)'+x
        raise Unsupported('conversion emission')
    def box(self,value):
        if not value.raw:return value
        return self.value(value.type,self.cast_code(value,value.type))
    def numeric_expr(self,id):return self.box(self.expr(id,True))if self.fused(self.fn,id)else self.expr(id)
    def convert(self,value,target):
        value=self.box(value)
        return self.value(target,self.cast_code(value,target),root=False)
    def pure(self,id):
        e=self.p['expr'][id];k=e['k']
        if k in('number','string','name','svar','self','null'):return True
        if k in('binary','text','cast','not','isnull','isa','member'):return all(self.pure(c)for c in e['c'])
        if k=='collection'and e['a']in(2,6,7,9,11):return all(self.pure(c)for c in e['c'])
        if k=='native':
            f=self.p['natives'][e['t']]
            return bool(f['effects']&4)and all(t>0 for t in f['params'])and all(self.pure(c)for c in e['c'])
        return False
    def managed_temporary(self,id):
        e=self.p['expr'][id]
        return (reference(self.fn.expr_types[id])and e['k']not in('name','svar','self','null'))or any(self.managed_temporary(c)for c in e['c'])
    def return_expr(self,function):
        st=self.p['stmt'][function.f['body']]
        if st['k']=='seq'and len(st['c'])==1:st=self.p['stmt'][st['c'][0]]
        return st['e'][0]if st['k']=='return'else None
    def fused(self,fn,id,seen=None):
        e=self.p['expr'][id];k=e['k'];seen=set()if seen is None else seen
        if not numeric(fn.expr_types[id]):return False
        if k in('number','name'):return True
        if k=='binary':return all(self.fused(fn,c,seen)for c in e['c'])
        if k=='call'and len(e['c'])==1:
            target=self.m.functions[e['a']];ret=self.return_expr(target)
            if e['a']in seen or target.f['owner']or ret is None:return False
            # The VM's inline environment has legacy free-name lookup rules.
            # Keep such functions on the VM rather than silently changing them.
            if any(isinstance(b,tuple)for b in target.expr_bindings.values()):raise Unsupported('free names in a legacy inline function')
            return self.fused(fn,e['c'][0],seen)and self.fused(target,ret,seen|{e['a']})
        return False
    def simple_constructor(self,target):
        if not target or not target.no_gc:return None
        assignments=[]
        def walk(id):
            st=self.p['stmt'][id]
            if st['k']=='seq':return all(walk(c)for c in st['c'])
            if st['k']=='empty':return True
            if st['k']!='assign':return False
            left,right=st['e'];e=self.p['expr'][left];r=self.p['expr'][right]
            binding=target.expr_bindings.get(right)
            if e['k']!='member'or self.p['expr'][e['c'][0]]['k']!='self'or r['k']!='name'or binding not in target.params:return False
            if tag(target.expr_types[left])!=tag(binding.type)or binding.type.root().kind=='s':return False
            assignments.append((target.members[left][1],target.params.index(binding)));return True
        return assignments if walk(target.f['body'])else None
    def lvalue(self,id):
        e=self.p['expr'][id]
        if e['k']in('name','svar'):
            binding=self.fn.expr_bindings[id]
            if not isinstance(binding,Binding):raise Unsupported('write to global')
            return binding.type,binding.code,binding
        if e['k']=='member':
            receiver=self.expr(e['c'][0]);_,field=self.fn.members[id]
            self.member_owner=receiver.code
            return self.fn.expr_types[id],'nonnull(ctx,'+str(id)+','+receiver.code+')->f'+str(field),None
        raise Unsupported('lvalue')
    def store(self,id,value):
        t,target,binding=self.lvalue(id);value=self.convert(value,t)
        self.line(target+' = '+('std::move('+value.code+')'if t.root().kind=='s'else value.code)+';')
        if binding and reference(t)and not self.fn.no_gc:self.line('roots['+str(binding.root_slot)+'] = '+target+';')
    def expr(self,id,raw=False,borrow=False):
        e=self.p['expr'][id];k=e['k'];t=self.fn.expr_types[id];a=e['a'];children=e['c'];numeric_raw=raw and numeric(t)
        if k=='number':
            n=e['value']
            if not math.isfinite(n):raise Unsupported('nonfinite literal')
            if t.root().kind=='l':code='(-9223372036854775807LL-1)'if n==-9223372036854775808 else str(n)+'LL'
            else:code=repr(float(n))if numeric_raw else '(int)('+str(n)+')'if t.root().kind=='i'else str(n)
            return self.value(t,code,raw=numeric_raw)
        if k=='string':return self.value(t,string_literal(e['t']))
        if k in('name','svar'):
            binding=self.fn.expr_bindings[id]
            if isinstance(binding,Binding):
                if binding in self.inline:return self.inline[binding]
                code=binding.code
            else:
                index,gt=self.m.globals[binding];member='real'if gt.root().kind=='d'else'integer'
                code='std::string(ctx.api.globals['+str(index)+'].data,ctx.api.globals['+str(index)+'].size)'if gt.root().kind=='s'else '('+cpp(gt)+')ctx.api.globals['+str(index)+'].'+member
            if numeric_raw and t.root().kind!='l':code='(double)('+code+')'
            return self.value(t,code,raw=numeric_raw,borrow=borrow and t.root().kind=='s',root=False)
        if k=='self':return self.value(t,'self',root=False)
        if k=='null':return self.value(t,'nullptr')
        if k=='text':
            value=self.expr(children[0],borrow=borrow)
            return self.value(t,value.code if value.type.root().kind=='s'else'text('+self.box(value).code+')',borrow=borrow and value.type.root().kind=='s')
        if k=='cast':return self.convert(self.expr(children[0]),t)
        if k=='not':return self.value(t,'!('+self.expr(children[0]).code+' != 0)')
        if k in('isnull','isa'):
            value=self.expr(children[0]);code='('+value.code+' == nullptr)'if k=='isnull'else '('+value.code+' != nullptr)'if tag(value.type)==a else'false'
            return self.value(t,code)
        if k=='binary':
            left=self.expr(children[0],numeric_raw);right=self.expr(children[1],numeric_raw)
            l,r=left.code,right.code;tk=t.root().kind
            if reference(left.type)or left.type.root().kind=='n':code='((const Cell*)'+l+(' == 'if a==13 else' != ')+'(const Cell*)'+r+')'
            elif tk=='s':code=l+' + '+r
            elif (left.type.root().kind=='l'or right.type.root().kind=='l')and'd'not in(left.type.root().kind,right.type.root().kind)and a<9:code='long_binary(ctx,'+str(id)+','+str(a)+','+l+','+r+')'
            elif a==4:code=('leaf_divide(ctx,'+str(self.leaf)+','if self.leaf is not None else'divide(ctx,')+str(id)+',(double)'+l+',(double)'+r+')'
            elif a==5:code='remainder(ctx,'+str(id)+','+l+','+r+')'
            elif a in(6,7,8):code='(integer((double)'+l+') '+{6:'&',7:'|',8:'^'}[a]+' integer((double)'+r+'))'
            else:
                op={1:'+',2:'-',3:'*',9:'>',10:'>=',11:'<',12:'<=',13:'==',14:'!=',15:'&&',16:'||'}[a]
                if a in(15,16):l='('+l+' != 0)';r='('+r+' != 0)'
                elif a<9 and tk!='l':l='(double)'+l;r='(double)'+r
                code='('+l+' '+op+' '+r+')'
            value=self.value(t,code,raw=numeric_raw)
            return value if numeric_raw or not numeric(t)else self.value(t,self.cast_code(Value(t,value.code,True),t))
        if k=='call':
            target=self.m.functions[a]
            if numeric_raw and self.fused(self.fn,id):
                argument=self.convert(self.expr(children[0],True),target.params[0].type);old_fn,old_inline=self.fn,self.inline
                self.fn=target;self.inline={target.params[0]:argument}
                result=self.expr(self.return_expr(target),True);self.fn,self.inline=old_fn,old_inline
                if tag(result.type)!=tag(target.result):result=self.convert(result,target.result);result.raw=True
                result.type=t;return result
            args=[self.convert(self.expr(c),b.type)for c,b in zip(children,target.params)]
            self.line('frame.touch('+str(id)+');')
            return self.value(t,'F'+str(a)+'(ctx'+''.join(',std::move('+v.code+')'for v in args)+')')
        if k=='native':
            self.line('frame.touch('+str(id)+');')
            index,meta=self.m.natives[e['t']];readonly=bool(meta['effects']&4)and all(self.pure(c)for c in children);args=[];writebacks=[]
            for child,expected in zip(children,meta['params']):
                expected_t=self.m.declared_type(abs(expected))
                if expected<0:
                    _,destination,_=self.lvalue(child);address=self.unique('ref');self.line('auto* '+address+' = &('+destination+');');v=self.value(expected_t,'*'+address);writebacks.append((address,v))
                else:
                    source=self.expr(child,borrow=readonly and expected==5)
                    v=source if readonly and expected==5 else self.convert(source,expected_t)
                args.append(v)
            if meta['effects']&2:
                result=self.value(t,'std::sqrt('+args[0].code+')')
            else:result=self.value(t,'invoke<'+cpp(t)+'>(ctx,'+str(id)+','+str(index)+''.join(','+v.code for v in args)+')')
            for address,value in writebacks:
                old=self.unique('capacity')
                if value.type.root().kind=='s':self.line('auto '+old+' = '+address+'->capacity();')
                self.line('*'+address+' = std::move('+value.code+');')
                if value.type.root().kind=='s':self.line('if('+address+'->capacity()>'+old+')ctx.charge('+address+'->capacity()-'+old+');')
            return result
        if k=='new':
            c=self.m.classes[a];target=self.m.functions.get(c['constructor']);args=[self.convert(self.expr(child),param.type)for child,param in zip(children,target.params if target else[])]
            result=self.value(t,'ctx.make<C'+str(a)+'>( '+str(id)+' )')
            assignments=self.simple_constructor(target)
            if assignments is not None:
                self.line('if(ctx.depth>=128)ctx.fail_leaf('+str(target.idx)+','+str(-target.f['body']-1)+',"Function recursion exceeds 128 calls");')
                for field,param in assignments:self.line(result.code+'->f'+str(field)+' = '+args[param].code+';')
            elif target:self.line('F'+str(target.idx)+'(ctx,'+result.code+''.join(',std::move('+v.code+')'for v in args)+');')
            return result
        if k=='member':
            receiver=self.expr(children[0]);_,field=self.fn.members[id]
            return self.value(t,'nonnull(ctx,'+str(id)+','+receiver.code+')->f'+str(field),borrow=borrow and t.root().kind=='s')
        if k=='method':
            receiver=self.expr(children[0]);self.line('if(!'+receiver.code+') ctx.fail('+str(id)+',"Method call on Null or primitive");');target=self.m.functions[self.fn.methods[id]]
            args=[self.convert(self.expr(c),b.type)for c,b in zip(children[1:],target.params)];self.line('frame.touch('+str(id)+');')
            return self.value(t,'F'+str(target.idx)+'(ctx,'+receiver.code+''.join(',std::move('+v.code+')'for v in args)+')')
        if k=='collection':
            if a in(0,1):
                values=[self.expr(c)for c in children];result=self.value(t,'ctx.make<'+cpp(t)[:-1]+'>( '+str(id)+' )')
                if a==0:
                    self.line(result.code+'->values.reserve('+str(len(values))+');')
                    for v in values:self.line('push(ctx,'+str(id)+','+result.code+',std::move('+v.code+'));')
                else:
                    for key,value in zip(values[::2],values[1::2]):self.line('set(ctx,'+str(id)+','+result.code+','+key.code+',std::move('+value.code+'));')
                return result
            receiver=self.expr(children[0]);args=[self.expr(c,borrow=borrow)for c in children[1:]]
            method={2:'get',3:'set',4:'push',5:'pop',6:'size',7:'get',8:'set',9:'has',10:'erase',11:'size'}[a]
            return self.value(t,method+'(ctx,'+str(id)+','+receiver.code+''.join(','+v.code for v in args)+')',borrow=borrow and t.root().kind=='s')
        raise Unsupported('emitting '+k)
    def enter_scope(self,scope,parameters=False):
        self.line('{');self.indent+=1
        refs=[]
        for b in scope.names.values():
            initial='std::move(a'+str(b.slot)+')'if parameters and b in self.fn.params else self.default(b.type)
            self.line(cpp(b.type)+' '+b.code+' = '+initial+';')
            if reference(b.type)and not self.fn.no_gc:refs.append(b.root_slot);self.line('roots['+str(b.root_slot)+'] = '+b.code+';')
        if parameters and self.fn.f['owner']and not self.fn.no_gc:refs.append(0);self.line('roots[0] = self;')
        if refs:self.line('ScopeRoots<'+str(len(refs))+'> '+self.unique('scope')+'{roots,{'+','.join(map(str,refs))+'}};')
    def leave_scope(self):self.indent-=1;self.line('}')
    def stmt(self,id):
        st=self.p['stmt'][id];k=st['k'];scope=self.fn.scopes[id];node=-id-1
        if k=='seq':
            for c in st['c']:self.stmt(c)
            return
        if k=='empty':return
        self.line('frame.touch('+str(node)+');')
        if k=='declare':
            b=self.fn.declared[id];self.line(b.code+' = '+self.default(b.type)+';')
            if reference(b.type)and not self.fn.no_gc:self.line('roots['+str(b.root_slot)+'] = nullptr;')
            return
        if k in('break','continue'):self.line(k+';');return
        if k=='scope':self.enter_scope(self.fn.scopes[('body',id)]);self.stmt(st['c'][0]);self.leave_scope();return
        self.line('{');self.indent+=1
        if not self.fn.no_gc and (k=='each'or any(self.managed_temporary(e)for e in st['e'])):self.line('Temps '+self.unique('temps')+'(frame);')
        if k=='assign':
            target_id,source_id=st['e'];target_type,target,binding=self.lvalue(target_id);owner=self.member_owner if binding is None else None;source=self.p['expr'][source_id]
            capacity=None
            if target_type.root().kind=='s':capacity=self.unique('capacity');self.line('auto '+capacity+' = '+target+'.capacity();')
            if target_type.root().kind=='s'and binding and source['k']=='binary'and source['a']==1 and self.fn.expr_bindings.get(source['c'][0])is binding and self.pure(source['c'][1]):
                value=self.expr(source['c'][1]);self.line(target+'.append('+value.code+');')
            else:
                raw=self.fused(self.fn,source_id)and numeric(target_type)and tag(target_type)==tag(self.fn.expr_types[source_id])
                value=self.expr(source_id,True)if self.fused(self.fn,source_id)else self.expr(source_id)
                if not raw:value=self.box(value)
                code=self.cast_code(value,target_type)if raw else self.cast_code(self.box(value),target_type)
                if owner and reference(target_type):self.line('ctx.remember(nonnull(ctx,'+str(target_id)+','+owner+'),'+code+');')
                self.line(target+' = '+('std::move('+code+')'if target_type.root().kind=='s'else code)+';')
                if binding and reference(target_type)and not self.fn.no_gc:self.line('roots['+str(binding.root_slot)+'] = '+target+';')
            if capacity:self.line('if('+target+'.capacity()>'+capacity+') ctx.charge('+target+'.capacity()-'+capacity+');')
        elif k=='eval':self.expr(st['e'][0])
        elif k=='return':
            value=self.convert(self.numeric_expr(st['e'][0]),self.fn.result);self.line('return '+value.code+';')
        elif k=='if':
            cond=self.unique('condition');self.line('bool '+cond+'; {');self.indent+=1;self.line('Temps condition_temps(frame);')if not self.fn.no_gc else None;condition=self.expr(st['e'][0],self.fused(self.fn,st['e'][0]));self.line(cond+' = '+condition.code+' != 0;');self.indent-=1;self.line('}');self.line('if('+cond+') {');self.indent+=1;self.stmt(st['c'][0]);self.indent-=1;self.line('} else {');self.indent+=1;self.stmt(st['c'][1]);self.indent-=1;self.line('}')
        elif k=='for':
            bounds=[]
            for e in st['e']:bounds.append(self.convert(self.expr(e),Type('i')))
            if len(bounds)==2:bounds.append(Value(Type('i'),'1'))
            start,end,step=[v.code for v in bounds];self.line('if(!'+step+') ctx.fail('+str(node)+',"For Step cannot be zero");')
            self.enter_scope(self.fn.scopes[('body',id)]);counter=self.unique('loop');b=self.fn.scopes[('body',id)].names[st['name']]
            self.line('for(int '+counter+'='+start+'; '+step+'>0?'+counter+'<'+end+':'+counter+'>'+end+'; '+counter+'=(int)((unsigned)'+counter+'+(unsigned)'+step+')) {');self.indent+=1
            self.line(b.code+' = '+counter+'; ctx.tick('+str(node)+');');self.stmt(st['c'][0]);self.indent-=1;self.line('}');self.leave_scope()
        elif k=='while':
            self.enter_scope(self.fn.scopes[('body',id)]);self.line('for(;;) {');self.indent+=1
            self.line('bool condition; {');self.indent+=1;self.line('Temps condition_temps(frame);')if not self.fn.no_gc else None;condition=self.expr(st['e'][0],self.fused(self.fn,st['e'][0]));self.line('condition = '+condition.code+' != 0;');self.indent-=1;self.line('}')
            self.line('if(!condition) break; ctx.tick('+str(node)+');');self.stmt(st['c'][0]);self.indent-=1;self.line('}');self.leave_scope()
        elif k=='each':
            source=self.expr(st['e'][0]);t=source.type.root();snapshot=self.value(Type('list',t.child),'ctx.make<List<'+cpp(t.child)+'>>( '+str(node)+',false )');keys=self.unique('keys')
            self.line('if(!'+source.code+') ctx.fail('+str(node)+',"ForEach requires a non-null List or Map");')
            if t.kind=='map':self.line('std::vector<std::string> '+keys+'; for(const auto& item:'+source.code+'->entries) if(item.live){'+keys+'.push_back(item.key);'+snapshot.code+'->values.push_back(item.value);}')
            else:self.line(snapshot.code+'->values = '+source.code+'->values;')
            inner=self.fn.scopes[('body',id)];self.enter_scope(inner);index=self.unique('index');self.line('for(std::size_t '+index+'=0;'+index+'<'+snapshot.code+'->values.size();++'+index+') {');self.indent+=1
            names=st['bindings']
            for i,name in enumerate(names):
                b=inner.names[name];key=keys+'['+index+']'if t.kind=='map'else'(int)'+index;value=snapshot.code+'->values['+index+']'
                expression=(key if t.kind=='map'else value)if len(names)==1 else key if i==0 else value
                self.line(b.code+' = '+expression+';')
                if reference(b.type):self.line('roots['+str(b.root_slot)+'] = '+b.code+';')
            self.line('ctx.tick('+str(node)+');');self.stmt(st['c'][0]);self.indent-=1;self.line('}');self.leave_scope()
        else:raise Unsupported('statement emission '+k)
        self.indent-=1;self.line('}')
    def signature(self,f):return cpp(f.result)+' F'+str(f.idx)+'(Context& ctx'+(',C'+str(f.f['owner'])+'* self'if f.f['owner']else'')+''.join(','+cpp(b.type)+' a'+str(b.slot)for b in f.params)+')'
    def emit(self):
        self.line('#include "native_kernel_runtime.h"');self.line('using namespace vsh_kernel;')
        for type in self.m.classes:self.line('struct C'+str(type)+';')
        managed={'C'+str(type)for type in self.m.classes}
        for f in self.m.functions.values():
            for t in list(f.expr_types.values())+[b.type for b in f.bindings]:
                if reference(t):managed.add(cpp(t)[:-1])
            for id in f.scopes:
                if isinstance(id,int)and self.p['stmt'][id]['k']=='each':managed.add(cpp(Type('list',f.expr_types[self.p['stmt'][id]['e'][0]].root().child))[:-1])
        if len(managed)>1024:raise Unsupported('too many native pool layouts')
        for i,name in enumerate(sorted(managed)):self.line('template<>struct vsh_kernel::PoolId<'+name+'>{static constexpr std::size_t value='+str(i)+';};')
        for type,c in self.m.classes.items():
            self.line('struct C'+str(type)+' final:Cell {');self.indent+=1
            for i,t in enumerate(c['field_types']):self.line(cpp(t)+' f'+str(i)+'{};')
            self.line('std::size_t bytes()const override{return sizeof(C'+str(type)+')'+''.join('+(f'+str(i)+'.size()>15?f'+str(i)+'.capacity():0)'for i,t in enumerate(c['field_types'])if t.root().kind=='s')+';}')
            self.line('void trace(Visitor,void*) override;');self.line('void destroy(Context& c)override{c.release(this);}');self.indent-=1;self.line('};')
        for type,c in self.m.classes.items():
            self.line('void C'+str(type)+'::trace(Visitor visit,void* data){')
            for i,t in enumerate(c['field_types']):
                if reference(t):self.line('if(f'+str(i)+') visit(f'+str(i)+',data);')
            self.line('}')
        for f in self.m.functions.values():self.line(self.signature(f)+';')
        for f in self.m.functions.values():
            self.fn=f;ref_count=1 if f.f['owner']else 0
            for b in f.bindings:
                if reference(b.type):b.root_slot=ref_count;ref_count+=1
            cap=ref_count+sum(reference(t)for t in f.expr_types.values())+4
            if f.no_gc:cap=1;ref_count=0
            if cap>1024:raise Unsupported('native frame has too many shadow roots')
            ret=self.return_expr(f)
            leaf=not(any(t.root().kind=='l'for t in f.expr_types.values())and any(self.p['expr'][id]['k']=='binary'and self.p['expr'][id]['a']in(4,5)for id in f.expr_types))and ret is not None and not f.f['owner']and numeric(f.result)and all(numeric(b.type)for b in f.params)and all(self.p['expr'][id]['k']in('number','name','binary','cast','not')for id in f.expr_types)and not any(isinstance(b,tuple)for b in f.expr_bindings.values())and not any(self.p['expr'][id]['k']=='binary'and self.p['expr'][id]['a']in(5,6,7,8)for id in f.expr_types)
            if leaf:
                self.leaf=f.idx;self.line(self.signature(f)+' {');self.indent+=1
                self.line('if(ctx.depth>=128)ctx.fail_leaf('+str(f.idx)+','+str(ret)+',"Function recursion exceeds 128 calls");')
                for b in f.params:self.line(cpp(b.type)+' '+b.code+' = a'+str(b.slot)+';')
                value=self.convert(self.numeric_expr(ret),f.result);self.line('return '+value.code+';');self.indent-=1;self.line('}');self.leaf=None;continue
            self.line(self.signature(f)+' {');self.indent+=1
            if f.no_gc:self.line('LightFrame frame(ctx,'+str(f.idx)+','+str(-f.f['body']-1)+');')
            else:self.line('Cell* roots['+str(cap)+']{}; Frame frame(ctx,'+str(f.idx)+','+str(-f.f['body']-1)+',roots,'+str(cap)+'); frame.temporary='+str(ref_count)+';')
            self.line('try {');self.indent+=1;self.enter_scope(f.root,True);self.stmt(f.f['body']);self.line('return '+('self'if f.f['constructor']else self.default(f.result))+';');self.leave_scope();self.indent-=1
            self.line('} catch(const std::exception& e){ctx.fail(frame.node,e.what());}');self.indent-=1;self.line('}')
        entry=self.m.functions[self.m.entry];tk=entry.result.root().kind
        self.line('extern "C" __declspec(dllexport) int __cdecl vsh_kernel_entry(const VshKernelContext* api,VshKernelResult* out){');self.indent+=1
        self.line('if(!api||!out||api->abi!=VeryShKernelAbi||api->msvc!=_MSC_VER||api->stl!=(sizeof(std::string)|(_ITERATOR_DEBUG_LEVEL<<16)))return -1;Context ctx(*api,*out,'+str(len(managed))+');')
        self.line('try {auto result=F'+str(entry.idx)+'(ctx);out->value.type='+str(tag(entry.result))+';')
        if tk=='s':self.line('out->value.size=result.size();out->value.data=copy_bytes(result.data(),result.size());')
        elif tk=='d':self.line('out->value.real=result;')
        else:self.line('out->value.integer=result;')
        self.line('out->status=1;}catch(const Signal&){out->status=0;}catch(const std::exception& e){try{ctx.fail(-1,e.what());}catch(...){out->status=0;}}return out->status;');self.indent-=1;self.line('}')
        self.line('extern "C" __declspec(dllexport) void __cdecl vsh_kernel_release(VshKernelResult* out){std::free((void*)out->value.data);std::free(out->error);out->value.data=nullptr;out->error=nullptr;}')
        return '\n'.join(self.lines)+'\n'

def main():
    request_path,source_path,manifest_path=map(Path,sys.argv[1:4]);p=json.loads(request_path.read_text(encoding='utf8'))
    try:
        model=Model(p,p['entry']);emitter=Emitter(model);source=emitter.emit()
        if emitter.counter>4096 or len(source)>1024*1024:raise Unsupported('expanded native graph exceeds stack/build budget')
        source_path.write_text(source,encoding='utf8')
        manifest={'supported':True,'entry':model.entry,'natives':[{'name':n,'type':meta['type'],'params':meta['params'],'effects':meta['effects']}for n,(index,meta)in sorted(model.natives.items(),key=lambda item:item[1][0])],
                  'globals':[{'kind':kind,'name':name,'type':tag(t)}for (kind,name),(index,t)in sorted(model.globals.items(),key=lambda item:item[1][0])],'functions':list(model.functions),'owners':{str(i):p.get('owners',{}).get(str(i),-1)for f in model.functions.values()for i in f.expr_types}}
    except Unsupported as error:manifest={'supported':False,'reason':str(error)}
    manifest_path.write_text(json.dumps(manifest,ensure_ascii=False,indent=2)+'\n',encoding='utf8')
if __name__=='__main__':main()
