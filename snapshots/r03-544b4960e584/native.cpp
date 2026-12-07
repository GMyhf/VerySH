#include "native.h"
#include "package.h"
#include <cstring>
#include <limits>

HeaderSetting ReadHeader(const N_Read& source){
    HeaderSetting result;
    for(size_t i=0;i<source.Size();++i){
        N_Cursor in(source.CachedLine(i));std::string word;if(!(in>>word))continue;
        if(word=="##"){i=source.StatementEnd(i)-1;continue;}
        if(word=="#")continue;
        if(word!="Var")return result;
        std::string type,name,equal,value,extra;
        if(!(in>>type>>name)||type!="Bool"||name!="Compile")return result;
        if(!(in>>equal))return result; // Existing uninitialized variable syntax.
        if(equal!="="||!(in>>value)||(value!="True"&&value!="False")||(in>>extra))
            throw std::runtime_error("Compile header requires: Var Bool Compile = True or False");
        result.line=i;result.enabled=value=="True";return result;
    }
    return result;
}

namespace native {
struct ResultValue {N_Value value;N_Value* reference;ResultValue(const N_Value& v=N_Value(),N_Value* r=NULL):value(v),reference(r){}};
struct Frame {
    int expected;
    size_t base;
    funcstru function;
    Frame(int e,size_t b):expected(e),base(b){}
};
struct Loop {int current,finish,step;std::string variable;Loop():current(0),finish(0),step(1){}};
struct FunctionCache {unsigned long generation;funcstru function;FunctionCache():generation((unsigned long)-1){}};
struct State:public N_Poccess {
    const Program& program;
    std::vector<ResultValue> values;
    std::vector<Frame> frames;
    std::vector<Loop> loops;
    std::vector<FunctionCache> functions_cache;
    std::vector<N_Value> literals;
    std::vector<N_Value*> assignments;
    std::string error;
    int line;
    explicit State(const Program& p):program(p),functions_cache(p.expressions.size()),literals(p.expressions.size()),line(1){
        std::vector<int> none;Create_var("Compile",N_BOOL,0,none);GetVar("Compile",0,none)=N_Value::boolean(true);
        for(size_t i=0;i<p.expressions.size();++i){
            const Expr& e=p.expressions[i];
            if(e.kind==String)literals[i]=N_Value::string(e.text);
            if(e.kind==Number){std::istringstream input(e.text);
                if(e.text.find('.')!=std::string::npos){double v;if(!(input>>v))throw std::runtime_error("Invalid double literal");literals[i]=N_Value::real(v);}
                else{int v;if(!(input>>v))throw std::runtime_error("Invalid integer literal");literals[i]=N_Value::integer(v);}
            }
        }
    }
    void leave(){EraseSpace(get_num());level_delete();}
    bool skipped()const{return get_num()>0&&levels[get_num()].type==1&&get_f(get_num(),1);}
    void gap(bool is_break){
        int current=get_num(),loop=current;
        while(loop>=0&&levels[loop].type!=2){set_f(is_break?current:loop,1,true);--loop;}
        if(is_break&&loop>=0)set_f(loop,2,true);
    }
    Frame& frame(){if(frames.empty())throw std::runtime_error("Missing expression frame");return frames.back();}
    const Expr& expr(int i)const{return program.expressions.at(i);}
    void finish(const ResultValue& result){size_t base=frame().base;values.resize(base);values.push_back(result);frames.pop_back();}
    N_Value pop(){if(values.empty())throw std::runtime_error("Missing expression result");N_Value v=std::move(values.back().value);values.pop_back();return v;}
    N_Value& reference(const Expr& e){
        std::vector<int> indices;
        for(size_t i=frame().base;i<values.size();++i)indices.push_back((int)values[i].value.number());
        bool array=Is_array(e.text,get_num());
        if(array!=!e.children.empty())throw std::runtime_error(array?"Expected [":"Unexpected array index");
        return GetVar(e.text,get_num(),indices);
    }
};
// The API pointer is the first member of the bridge, independent of C++ object layout.
struct Bridge {const Helper* api;State* state;};
template<int (*F)(State&,int,int)> int __cdecl Guard(void* context,int a,int b){
    State& s=*static_cast<Bridge*>(context)->state;
    try{return F(s,a,b);}catch(const std::exception& e){s.error=e.what();return 0;}
    catch(...){s.error="Unknown runtime failure";return 0;}
}
static int begin_expr(State& s,int id,int expected){
    const Expr& e=s.expr(id);
    if(expected<0&&e.kind!=Name&&e.kind!=Array&&e.kind!=StringRef)throw std::runtime_error("Variable expected");
    if(expected==0&&(e.kind==String||e.kind==StringRef||e.kind==ToString))throw std::runtime_error("Numeric expression expected");
    Frame f(expected,s.values.size());
    if(e.kind==Call){
        FunctionCache& cache=s.functions_cache.at(id);
        if(cache.generation!=function_generation){auto it=functions.find(e.text);if(it==functions.end())throw std::runtime_error("Unknown value: "+e.text);
            cache.function=it->second;cache.generation=function_generation;}
        f.function=cache.function;
        size_t count=e.children.size();
        if(e.text=="Load"){if(count!=1&&count!=2)throw std::runtime_error("Load needs one or two arguments");}
        else if(count!=f.function.parameters->size())throw std::runtime_error("Function argument count: "+e.text);
    }
    if(expected==N_STRING&&e.kind!=String&&e.kind!=StringRef&&e.kind!=ToString&&!(e.kind==Binary&&e.aux==1)&&!(e.kind==Call&&f.function.result_type==N_STRING))
        throw std::runtime_error("String expression must begin with &, @, $, +, or a String-returning function");
    s.frames.push_back(std::move(f));return 1;
}
static int child_expected(State& s,int id,int child){
    const Expr& e=s.expr(id);int expected=0;
    if(e.kind==Cast)expected=e.aux==N_STRING?N_STRING:0;
    if(e.kind==Binary&&s.frame().expected==N_STRING)expected=N_STRING;
    if(e.kind==Call){
        if(e.text=="Load")expected=child==0?N_STRING:0;
        else {int t=s.frame().function.parameters->at(child);expected=t<0?t:t==N_STRING?N_STRING:0;}
    }
    // Encode expected values so success and false cannot be confused with errors.
    return expected+128;
}
static int argument_ready(State& s,int id,int child){
    const Expr& e=s.expr(id);
    if(e.text!="Load"){
        int type=s.frame().function.parameters->at(child);
        if(type>0)s.values.back().value=s.values.back().value.convert(type);
    }
    return 1;
}
static int literal(State& s,int id,int){s.finish(ResultValue(s.literals.at(id)));return 1;}
static int variable(State& s,int id,int){
    const Expr& e=s.expr(id);int expected=s.frame().expected;
    if(e.kind==Name&&!s.Is_var(e.text,s.get_num())&&expected>=0){
        auto c=constants.find(e.text);if(c!=constants.end()){s.finish(ResultValue(N_Value::integer(c->second)));return 1;}
        throw std::runtime_error("Unknown value: "+e.text);
    }
    N_Value& value=s.reference(e);
    if(expected<0&&expected!=-100&&value.type!=-expected)throw std::runtime_error("Reference parameter type mismatch");
    if(e.kind==StringRef&&expected>=0&&value.type!=N_STRING)throw std::runtime_error("String variable expected");
    s.finish(ResultValue(value,expected<0?&value:NULL));return 1;
}
static int convert(State& s,int id,int){N_Value v=s.values.back().value.convert(s.expr(id).aux);s.finish(ResultValue(v));return 1;}
static int stringify(State& s,int,int){N_Value v=N_Value::string(s.values.back().value.text());s.finish(ResultValue(v));return 1;}
static int negate(State& s,int,int){N_Value v=N_Value::boolean(s.values.back().value.number()==0);s.finish(ResultValue(v));return 1;}
static int random_value(State& s,int,int){s.finish(ResultValue(N_Value::integer(std::rand())));return 1;}
template<int Op> static int binary(State& s,int,int){
    size_t base=s.frame().base;if(s.values.size()!=base+2)throw std::runtime_error("Invalid binary operands");
    N_Value v;
    if(Op==1&&s.frame().expected==N_STRING)v=N_Value::string(s.values[base].value.s+s.values[base+1].value.s);
    else v=ApplyBinary(Op,s.values[base].value,s.values[base+1].value);
    s.finish(ResultValue(v));return 1;
}
static int invoke(State& s,int id,int){
    const Expr& e=s.expr(id);const Frame f=s.frame();size_t count=e.children.size();
    if(e.text=="Load"){
        N_Value name=s.values.at(f.base).value.convert(N_STRING);
        // Packing is a build setting resolved before any script side effects.
        struct Request {bool previous;Request(bool pack):previous(packed_library_request){packed_library_request=pack;}~Request(){packed_library_request=previous;}} request(e.aux!=0);
        void* args[]={name.pointer()};N_Value result(N_BOOL);LoadDll(args,result.pointer());s.finish(ResultValue(result));return 1;
    }
    std::vector<N_Value> storage(count);std::vector<void*> args(count);std::vector<N_Value*> refs(count,NULL);
    for(size_t i=0;i<count;++i){
        ResultValue& v=s.values.at(f.base+i);int t=f.function.parameters->at(i);
        storage[i]=std::move(v.value);refs[i]=t<0?v.reference:NULL;args[i]=storage[i].pointer();
    }
    N_Value result(f.function.result_type);f.function.function(args.empty()?NULL:&args[0],result.pointer());
    for(size_t i=0;i<count;++i)if(refs[i])*refs[i]=storage[i];
    s.finish(ResultValue(result));return 1;
}
static int begin_statement(State& s,int id,int){s.line=s.program.statements.at(id).line;return s.skipped()?1:2;}
static int enter_block(State& s,int,int){s.level_create(1,0);return 1;}
static int leave_scope(State& s,int,int){s.leave();return 1;}
static int declare_variable(State& s,int id,int){
    const Statement& st=s.program.statements.at(id);std::vector<int> dims;
    for(size_t i=s.values.size()-st.expressions.size();i<s.values.size();++i)dims.push_back((int)s.values[i].value.number());
    s.values.resize(s.values.size()-st.expressions.size());s.Create_var(st.name,st.type,s.get_num(),dims);return 1;
}
static int begin_assignment(State& s,int,int){
    if(s.values.empty()||!s.values.back().reference)throw std::runtime_error("Assignment target expected");
    N_Value* ref=s.values.back().reference;s.assignments.push_back(ref);s.values.pop_back();
    return ref->type==N_STRING?N_STRING+128:128;
}
static int assign_variable(State& s,int,int){
    N_Value value=s.pop();N_Value* target=s.assignments.back();s.assignments.pop_back();s.Change_var(*target,value);return 1;
}
static int discard(State& s,int,int){s.pop();return 1;}
static int test_if(State& s,int,int){bool execute=s.pop().number()!=0;s.set_f(s.get_num(),0,!execute);return execute?2:1;}
static int test_else(State& s,int,int){return s.get_f(s.get_num(),0)?2:1;}
static int begin_for(State& s,int id,int){Loop loop;loop.variable=s.program.statements.at(id).name;s.loops.push_back(loop);return 1;}
static int set_for_field(State& s,int field,int){int value=(int)s.pop().number();Loop& loop=s.loops.back();if(field==0)loop.current=value;else if(field==1)loop.finish=value;else loop.step=value;return 1;}
static int enter_loop(State& s,int,int){s.level_create(2,0);return 1;}
static int test_for(State& s,int,int){
    Loop& loop=s.loops.back();if(loop.step==0)throw std::runtime_error("For Step cannot be zero");
    bool execute=loop.step>0?loop.current<loop.finish:loop.current>loop.finish;
    if(execute&&!loop.variable.empty()){
        if(s.Is_array(loop.variable,s.get_num()))throw std::runtime_error("Expected [");
        s.Change_var(s.GetVar(loop.variable,s.get_num(),std::vector<int>()),N_Value::integer(loop.current));
    }
    return execute?2:1;
}
static int advance_for(State& s,int,int){if(s.get_f(s.get_num(),2))return 1;s.loops.back().current+=s.loops.back().step;return 2;}
static int end_for(State& s,int,int){s.loops.pop_back();s.leave();return 1;}
static int test_condition(State& s,int id,int){s.line=s.program.statements.at(id).line;return s.pop().number()!=0?2:1;}
static int test_break(State& s,int,int){return s.get_f(s.get_num(),2)?1:2;}
static int set_gap(State& s,int,int){s.gap(false);return 1;}
static int set_break(State& s,int,int){s.gap(true);return 1;}
static int set_line(State& s,int id,int){s.line=s.program.statements.at(id).line;return 1;}
#define H(f) &Guard<f>
static const Helper api[]={H(begin_expr),H(child_expected),H(literal),H(variable),H(variable),H(convert),
    H(stringify),H(negate),H(random_value),H(invoke),
    H(binary<1>),H(binary<2>),H(binary<3>),H(binary<4>),H(binary<5>),H(binary<6>),H(binary<7>),H(binary<8>),
    H(binary<9>),H(binary<10>),H(binary<11>),H(binary<12>),H(binary<13>),H(binary<14>),H(binary<15>),H(binary<16>),
    H(begin_statement),H(enter_block),H(leave_scope),H(declare_variable),H(assign_variable),H(discard),H(test_if),H(test_else),
    H(begin_for),H(set_for_field),H(enter_loop),H(test_for),H(advance_for),H(end_for),H(test_condition),H(test_break),H(set_gap),H(set_break),H(begin_assignment),H(argument_ready),H(set_line)};
#undef H
static_assert(sizeof(api)/sizeof(api[0])==ApiCount,"Native API table must match its named contract");

int Execute(Program& program){
    if(sizeof(void*)!=4)throw std::runtime_error("Compiled programs require x86 runtime");
    if(program.code.empty()||program.entry>=program.code.size())throw std::runtime_error("Invalid machine code entry");
    State state(program);Bridge bridge={api,&state};
    void* memory=VirtualAlloc(NULL,program.code.size(),MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);
    if(!memory)throw std::runtime_error("Cannot allocate native code");
    std::memcpy(memory,&program.code[0],program.code.size());DWORD previous=0;
    if(!VirtualProtect(memory,program.code.size(),PAGE_EXECUTE_READ,&previous)||!FlushInstructionCache(GetCurrentProcess(),memory,program.code.size())){
        VirtualFree(memory,0,MEM_RELEASE);throw std::runtime_error("Cannot make native code executable");
    }
    typedef int (__cdecl *Entry)(Bridge*,int);
    int result=reinterpret_cast<Entry>(static_cast<unsigned char*>(memory)+program.entry)(&bridge,0);
    VirtualFree(memory,0,MEM_RELEASE);
    if(result==0){std::cerr<<program.source<<":"<<state.line<<": "<<state.error<<"\n";return 1;}
    return 0;
}

// Explicit little-endian encoding; never deserialize native C++ object layouts.
class Writer {
public:
    std::vector<unsigned char> bytes;
    void u32(unsigned int n){for(int i=0;i<4;++i)bytes.push_back((unsigned char)(n>>(8*i)));}
    void text(const std::string& s){u32((unsigned int)s.size());bytes.insert(bytes.end(),s.begin(),s.end());}
    void ints(const std::vector<int>& v){u32((unsigned int)v.size());for(size_t i=0;i<v.size();++i)u32(v[i]);}
    void data(const std::vector<unsigned char>& v){u32((unsigned int)v.size());bytes.insert(bytes.end(),v.begin(),v.end());}
};
class Reader {
    const std::vector<unsigned char>& bytes;size_t p;
public:
    explicit Reader(const std::vector<unsigned char>& b):bytes(b),p(0){}
    unsigned int u32(){if(bytes.size()-p<4)throw std::runtime_error("Truncated native payload");unsigned int n=0;for(int i=0;i<4;++i)n|=(unsigned int)bytes[p++]<<(8*i);return n;}
    size_t count(size_t minimum){size_t n=u32();if(n>(bytes.size()-p)/minimum)throw std::runtime_error("Invalid payload length");return n;}
    std::string text(){size_t n=count(1);std::string s(bytes.begin()+p,bytes.begin()+p+n);p+=n;return s;}
    std::vector<int> ints(){size_t n=count(4);std::vector<int> v;v.reserve(n);for(size_t i=0;i<n;++i)v.push_back((int)u32());return v;}
    std::vector<unsigned char> data(){size_t n=count(1);std::vector<unsigned char> v(bytes.begin()+p,bytes.begin()+p+n);p+=n;return v;}
    bool done()const{return p==bytes.size();}
};
std::vector<unsigned char> Encode(const Program& p){
    Writer w;w.u32(1);w.text(p.source);w.text(p.origin);w.u32(p.entry);w.data(p.code);
    w.u32((unsigned int)p.expressions.size());for(const Expr& e:p.expressions){w.u32(e.kind);w.u32(e.aux);w.text(e.text);w.ints(e.children);}
    w.u32((unsigned int)p.statements.size());for(const Statement& s:p.statements){w.u32(s.kind);w.u32(s.line);w.u32(s.type);w.text(s.name);w.ints(s.expressions);w.ints(s.children);w.ints(s.fields);}
    w.ints(p.roots);w.u32((unsigned int)p.libraries.size());for(const PackedLibrary& l:p.libraries){w.text(l.name);w.data(l.bytes);}
    return w.bytes;
}
static void check_ids(const std::vector<int>& ids,size_t count){for(int id:ids)if(id<0||(size_t)id>=count)throw std::runtime_error("Invalid payload reference");}
Program Decode(const std::vector<unsigned char>& data){
    Reader r(data);if(r.u32()!=1)throw std::runtime_error("Unsupported native payload version");Program p;p.source=r.text();p.origin=r.text();p.entry=r.u32();p.code=r.data();
    size_t n=r.count(16);p.expressions.reserve(n);
    for(size_t i=0;i<n;++i){Expr e;e.kind=r.u32();e.aux=r.u32();e.text=r.text();e.children=r.ints();if(e.kind<Number||e.kind>Call)throw std::runtime_error("Invalid expression kind");p.expressions.push_back(std::move(e));}
    n=r.count(28);p.statements.reserve(n);
    for(size_t i=0;i<n;++i){Statement s;s.kind=r.u32();s.line=r.u32();s.type=r.u32();s.name=r.text();s.expressions=r.ints();s.children=r.ints();s.fields=r.ints();if(s.kind<Empty||s.kind>Exit||s.line<1)throw std::runtime_error("Invalid statement kind");p.statements.push_back(std::move(s));}
    p.roots=r.ints();n=r.count(8);p.libraries.reserve(n);
    for(size_t i=0;i<n;++i){PackedLibrary l;l.name=r.text();l.bytes=r.data();p.libraries.push_back(std::move(l));}
    if(!r.done())throw std::runtime_error("Trailing native payload data");
    for(const Expr& e:p.expressions)check_ids(e.children,p.expressions.size());
    for(const Statement& s:p.statements){check_ids(s.expressions,p.expressions.size());check_ids(s.children,p.statements.size());}
    check_ids(p.roots,p.statements.size());return p;
}
}
