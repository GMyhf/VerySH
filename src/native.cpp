#include "native.h"
#include "package.h"
#include "docs.h"
#include "objects.h"
#include "escape_analysis.h"
#include "../third_party/json.hpp"
#include <cstring>
#include <limits>
#include <climits>
#include "process_rpc.h"
#include "../include/abi.h"
#include <filesystem>
#include <set>
#include <condition_variable>
#include <atomic>
#include <mutex>
#include <charconv>
#include <cfloat>
#include "../include/native_kernel_abi.h"
#include "../include/regex_engine.h"
#include "pcre2_license.h"
#ifdef _WIN32
#include <wincrypt.h>
#endif

HeaderSetting ReadHeader(const N_Read& source){
    HeaderSetting result;bool prefix=false;
    for(size_t i=0;i<source.Size();++i){
        N_Cursor in(source.CachedLine(i));std::string word;if(!(in>>word))continue;
        if(word=="##"){i=source.StatementEnd(i)-1;continue;}
        if(!word.empty()&&word[0]=='#')continue;
        if(word=="Prefix"&&!prefix){std::string extra;if((in>>extra)&&extra[0]!='#')throw std::runtime_error("Prefix header must occupy its own line");prefix=true;continue;}
        if(prefix){if(word!="Compile")return result;std::string value,extra;if(!(in>>value)||(value!="True"&&value!="False")||((in>>extra)&&extra[0]!='#'))throw std::runtime_error("Prefix Compile header requires: Compile True or Compile False");result.line=i;result.enabled=value=="True";return result;}
        throw std::runtime_error("Scripts must start with Prefix");
    }
    return result;
}

namespace {
std::vector<std::string> script_arguments;
bool __cdecl arg_count(void*[],void* r){*static_cast<int*>(r)=(int)script_arguments.size();return false;}
bool __cdecl arg_value(void* a[],void* r){int i=*static_cast<int*>(a[0]);*static_cast<std::string*>(r)=i>=0&&(size_t)i<script_arguments.size()?script_arguments[i]:"";return false;}
bool __cdecl text_equal(void* a[],void* r){*static_cast<bool*>(r)=*static_cast<std::string*>(a[0])==*static_cast<std::string*>(a[1]);return false;}
bool __cdecl text_length(void* a[],void* r){*static_cast<int*>(r)=(int)static_cast<std::string*>(a[0])->size();return false;}
std::string field(const std::string& text,int index){if(index<0)throw std::runtime_error("Field index must be nonnegative");size_t start=0;for(int i=0;i<index;++i){size_t at=text.find('|',start);if(at==std::string::npos)return "";start=at+1;}size_t at=text.find('|',start);return text.substr(start,at==std::string::npos?at:at-start);}
bool __cdecl text_field(void* a[],void* r){*static_cast<std::string*>(r)=field(*static_cast<std::string*>(a[0]),*static_cast<int*>(a[1]));return false;}
bool __cdecl int_field(void* a[],void* r){std::string value=field(*static_cast<std::string*>(a[0]),*static_cast<int*>(a[1]));std::istringstream in(value);int n;char c;if(!(in>>n)||(in>>c))throw std::runtime_error("Expected integer field");*static_cast<int*>(r)=n;return false;}
bool __cdecl try_int_field(void* a[],void* r){std::string value=field(*static_cast<std::string*>(a[0]),*static_cast<int*>(a[1]));std::istringstream in(value);int n;char c;bool ok=bool(in>>n)&&!(in>>c);if(ok)*static_cast<int*>(a[2])=n;*static_cast<bool*>(r)=ok;return false;}
bool __cdecl tick_ms(void*[],void* r){*static_cast<int*>(r)=(int)(vsh::ticks()&0x7fffffff);return false;}
bool __cdecl require_value(void* a[],void* r){if(!*static_cast<bool*>(a[0]))throw std::runtime_error(*static_cast<std::string*>(a[1]));*static_cast<bool*>(r)=true;return false;}
bool __cdecl regex_count(void* a[],void* r){*static_cast<int*>(r)=verysh_regex::count(*static_cast<std::string*>(a[0]),*static_cast<std::string*>(a[1]));return false;}
bool __cdecl regex_replace(void* a[],void* r){*static_cast<std::string*>(r)=verysh_regex::replace(*static_cast<std::string*>(a[0]),*static_cast<std::string*>(a[1]),*static_cast<std::string*>(a[2]));return false;}
bool __cdecl regex_version(void*[],void* r){*static_cast<std::string*>(r)=verysh_regex::version();return false;}
bool __cdecl regex_jit(void*[],void* r){*static_cast<bool*>(r)=verysh_regex::has_jit();return false;}
}
void SetRuntimeArguments(int argc,char** argv,int start){script_arguments.clear();for(int i=start;i<argc;++i)script_arguments.push_back(argv[i]);}
const std::vector<std::string>& RuntimeArguments(){return script_arguments;}
void RegisterRuntimeFunctions(){
    native::RegisterThreadFunctions();const PluginFunction entries[]={
        {"ArgCount","i",arg_count,"ArgCount() returns the number of script command-line arguments."},
        {"Arg","si",arg_value,"Arg(index) returns a zero-based command-line argument, or an empty String."},
        {"TextEqual","bss",text_equal,"TextEqual(a,b) compares two Strings."},
        {"TextLength","is",text_length,"TextLength(text) returns its byte length (UTF-8 byte length)."},
        {"Field","ssi",text_field,"Field(text,index) returns a zero-based | separated field, or an empty String."},
        {"IntField","isi",int_field,"IntField(text,index) parses a strict Int field; malformed input raises an error."},
        {"TryIntField","bsiI",try_int_field,"TryIntField(text,index,Int destination) parses an integer and returns False without changing destination on malformed input."},
        {"TickMs","i",tick_ms,"TickMs() is the monotonic tick counter modulo 2^31 milliseconds."},
        {"Require","bbs",require_value,"Require(condition,message) raises a script error when the condition is False."},
        {"RegexCount","iss",regex_count,"RegexCount(pattern,text): count non-overlapping PCRE2 UTF-8 matches."},
        {"RegexReplace","ssss",regex_replace,"RegexReplace(pattern,replacement,text): global PCRE2 replacement."},
        {"RegexVersion","s",regex_version,"RegexVersion(): bundled PCRE2 version."},
        {"RegexJITSupported","b",regex_jit,"RegexJITSupported(): whether the bundled engine supports JIT."}
    };RegisterFunctions(Create_func,entries,sizeof(entries)/sizeof(entries[0]));RegisterDocuments(RegisterDocument,entries,sizeof(entries)/sizeof(entries[0]));
    for(const auto& entry:entries)RegisterFunctionEffects(entry.name,VSH_EFFECT_NO_HOST_CALLBACKS|VSH_EFFECT_VALUE_INPUTS_READONLY);
    RegisterDocument("license.pcre2",VeryShPcre2License);
    Setdoc set=RegisterDocument;
#include "../.cache/library-docs/runtime.inc"
}

namespace native {
struct Session;
struct Worker;
struct State;
struct NumericLoopPlan;
struct NativeUnit;
static void native_prepare(State&);
static bool try_native_cpp(State&,int,N_Value&);
static thread_local State* current_state=nullptr;
struct ResultValue {N_Value value;N_Value* reference;std::shared_ptr<N_Object> pin;bool base_view;ResultValue(N_Value v=N_Value(),N_Value* r=NULL):value(std::move(v)),reference(r),base_view(false){}};
struct Frame {
    int debug_id=-1;
    int expected;
    size_t base;
    funcstru function;
    int script_function;
    Frame(int e,size_t b):expected(e),base(b),script_function(-1){}
};
struct Loop {int current,finish,step;std::string variable;bool local,initialized;Loop():current(0),finish(0),step(1),local(false),initialized(false){}};
struct FunctionCache {unsigned long generation;funcstru function;FunctionCache():generation((unsigned long)-1){}};
struct UserFrame {int level,type,line,statement,owner,function;N_Value result,receiver;UserFrame(int l,int t):level(l),type(t),line(1),statement(-1),owner(0),function(-1),result(t){}};
struct CatchFrame {size_t users,frames,values,loops,each,assignments,pins;int level,line,statement;};
struct EachFrame {std::vector<N_Value> keys,values;size_t position;bool map;EachFrame():position(0),map(false){}};
struct State:public N_Poccess {
    const Program& program;
    ObjectHeap heap;
    EscapePlan escape;
    std::vector<ResultValue> values;
    std::vector<Frame> frames;
    std::vector<Loop> loops;
    std::vector<FunctionCache> functions_cache;
    std::vector<int> inline_returns;
    std::map<int,std::shared_ptr<NumericLoopPlan>> numeric_loops;
    std::map<int,std::shared_ptr<NativeUnit>> native_units;
    unsigned long native_prepared_generation=(unsigned long)-1;
    std::vector<N_Value> literals;
    struct SlotCache {unsigned long revision=0;N_Value* address=nullptr;};
    std::vector<SlotCache> slot_cache;
    struct MemberCache {int type=-1;size_t index=0;};
    std::vector<MemberCache> member_cache;
    std::vector<N_Value*> assignments;
    std::vector<std::shared_ptr<N_Object> > assignment_pins;
    std::vector<UserFrame> users;
    std::vector<CatchFrame> catches;
    std::vector<EachFrame> each;
    N_Value fault;
    std::shared_ptr<ProcessRpc> python;
    std::map<std::string,std::shared_ptr<void>> native_libraries;
    std::vector<N_Value> callbacks;
    std::vector<N_Value> external_objects;
    std::vector<int> index_scratch;
    std::set<std::string> frozen_bindings;
    VshHost incoming_host={};
    std::thread::id owner_thread=std::this_thread::get_id();
    Session* session;
    Worker* worker;
    bool repl;
    std::string error;
    int line,statement_id,debug_expression=-1,fast_status=1;
    explicit State(const Program& p):program(p),heap(p.object_types),escape(p),functions_cache(p.expressions.size()),inline_returns(p.user_functions.size(),-2),literals(p.expressions.size()),slot_cache(p.expressions.size()),member_cache(p.expressions.size()),session(NULL),worker(NULL),repl(false),line(1),statement_id(-1){
        std::vector<int> none;Create_var("Compile",N_BOOL,0,none);GetVar("Compile",0,none)=N_Value::boolean(initial_compile_mode);
        for(size_t i=0;i<p.expressions.size();++i){
            const Expr& e=p.expressions[i];
            if(e.kind==String)literals[i]=N_Value::string(e.text);
            if(e.kind==Number){std::istringstream input(e.text);
                if(e.text.find('.')!=std::string::npos||(p.prefix&&e.text.find_first_of("eE")!=std::string::npos)){double v;if(!(input>>v))throw std::runtime_error("Invalid double literal");literals[i]=N_Value::real(v);}
                else{long long v;if(!(input>>v))throw std::runtime_error("Invalid integer literal");literals[i]=(v<INT_MIN||v>INT_MAX)?N_Value::long_integer(v):N_Value::integer((int)v);}
                if(p.prefix){input>>std::ws;if(!input.eof())throw std::runtime_error("Invalid numeric literal: "+e.text);}
            }
        }
    }
    bool local_site(const std::vector<int>& sites,int id)const {
        return EscapeOptimizationsEnabled()&&!DebugRequested()&&!users.empty()&&id>=0&&(size_t)id<sites.size()&&sites[id]==users.back().function;
    }
    N_Value make_object(int type,int expression){return heap.make(type,0,local_site(escape.allocations,expression));}
    bool move_local_return(int id,const Expr& expression,const N_Value* value)const {
        if(!local_site(escape.local_returns,id))return false;
        for(int level=get_num();level>users.back().level;--level)if(OwnsValue(expression.text,level,value))return true;
        return false;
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
    void finish(ResultValue result){size_t base=frame().base;values.resize(base);values.push_back(std::move(result));frames.pop_back();debug_expression=frames.empty()?-1:frames.back().debug_id;}
    N_Value pop(){if(values.empty())throw std::runtime_error("Missing expression result");N_Value v=std::move(values.back().value);values.pop_back();return v;}
    N_Value* resolve(const Expr& e){
        index_scratch.clear();if(!frames.empty())for(size_t i=frame().base;i<values.size();++i)index_scratch.push_back((int)values[i].value.number());
        return ResolveVar(e.text,get_num(),index_scratch,true);
    }
    N_Value& reference(const Expr& e){
        N_Value* value=resolve(e);if(!value)throw std::runtime_error("Unknown variable: "+e.text);return *value;
    }
    N_Value* resolve_fast(int id,const Expr& e){
        SlotCache& cache=slot_cache.at(id);unsigned long revision=Revision();if(cache.revision==revision&&cache.address)return cache.address;
        index_scratch.clear();cache.address=ResolveVar(e.text,get_num(),index_scratch,true);cache.revision=revision;return cache.address;
    }
};
#include "debug_runtime.h"
bool DebugRequested(){return !source_debugger.directory.empty();}
// The API pointer is the first member of the bridge, independent of C++ object layout.
struct Bridge {const Helper* api;State* state;};
struct Worker {
    std::thread thread;std::mutex mutex;std::condition_variable changed;std::atomic<bool> stop{false},done{false};
    std::string argument,result,error,graph;int function=0;unsigned stop_checks=0;Session* session=nullptr;
    ~Worker(){if(thread.joinable())thread.join();}
    bool wait(int milliseconds){std::unique_lock<std::mutex> lock(mutex);if(milliseconds<0){changed.wait(lock,[&]{return done.load();});return true;}return changed.wait_for(lock,std::chrono::milliseconds(milliseconds),[&]{return done.load();});}
    void request_stop(){{std::lock_guard<std::mutex> lock(mutex);stop=true;}changed.notify_all();}
};
struct NativeCode {
    IR ir;std::vector<size_t> labels;bool jit=false;void* memory=nullptr;
#ifdef _WIN32
    std::vector<Program::UnwindEntry> unwind;
#endif
    explicit NativeCode(const Program& p):ir(p.ir){
        if(ir.instructions.empty()||ir.labels<=0)throw std::runtime_error("Missing unified IR");
        labels.assign(ir.labels,SIZE_MAX);
        for(size_t i=0;i<ir.instructions.size();++i){const auto& op=ir.instructions[i];if(op.op==IROp::Bind||op.op==IROp::Start){if(op.a<0||op.a>=ir.labels||labels[op.a]!=SIZE_MAX)throw std::runtime_error("Invalid IR label");labels[op.a]=i;}}
        auto entry=[&](int id){if(id<0||id>=ir.labels||labels[id]==SIZE_MAX)throw std::runtime_error("Invalid IR entry");};entry(ir.entry);for(int id:ir.functions)entry(id);
        jit=vsh::environment("VERYSH_BACKEND")=="jit";
#ifdef _WIN32
        if(jit){unwind=p.unwind;if(p.code.empty())throw std::runtime_error("Missing JIT code");memory=VirtualAlloc(NULL,p.code.size(),MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);if(!memory)throw std::runtime_error("Cannot allocate native code");std::memcpy(memory,p.code.data(),p.code.size());DWORD old;if(!VirtualProtect(memory,p.code.size(),PAGE_EXECUTE_READ,&old)||!FlushInstructionCache(GetCurrentProcess(),memory,p.code.size())){VirtualFree(memory,0,MEM_RELEASE);memory=nullptr;throw std::runtime_error("Cannot protect native code");}
#ifdef _WIN64
        if(!unwind.empty()&&!RtlAddFunctionTable(reinterpret_cast<PRUNTIME_FUNCTION>(unwind.data()),(DWORD)unwind.size(),(DWORD64)memory)){VirtualFree(memory,0,MEM_RELEASE);memory=nullptr;throw std::runtime_error("Cannot register unwind information");}
#endif
        }
#else
        if(jit)throw std::runtime_error("The optional JIT backend currently requires Windows; the default IR runtime is shared across platforms");
#endif
    }
    ~NativeCode(){
#ifdef _WIN32
#ifdef _WIN64
        if(jit&&!unwind.empty()&&memory)RtlDeleteFunctionTable(reinterpret_cast<PRUNTIME_FUNCTION>(unwind.data()));
#endif
        if(memory)VirtualFree(memory,0,MEM_RELEASE);
#endif
    }
    int invoke(Bridge* bridge,unsigned native_entry,int entry,int incoming=0)const{
#ifdef _WIN32
        if(jit){using Entry=int(__cdecl*)(Bridge*,int);return reinterpret_cast<Entry>(static_cast<unsigned char*>(memory)+native_entry)(bridge,incoming);}
#endif
        // This is an executor for compiler.cpp's IR, not a second implementation
        // of VerySh statements or values. All semantics live in the same helpers.
        struct Frame {size_t pc;int incoming,acc=0,saved=0,error=-1,ret=-1;bool equal=false,checked=false;};
        std::vector<Frame> stack;stack.push_back({labels.at(entry),incoming});int final=0;
        auto finish=[&](int value){bool checked=stack.back().checked;stack.pop_back();while(!stack.empty()&&checked&&value==0){checked=stack.back().checked;stack.pop_back();}if(stack.empty())final=value;else stack.back().acc=value;};
        while(!stack.empty()){
            if(stack.size()>65536)throw std::runtime_error("IR call stack limit exceeded");auto& frame=stack.back();const auto op=ir.instructions.at(frame.pc++);
            auto jump=[&](int target){if(target==frame.ret)finish(frame.acc);else if(target==frame.error)finish(0);else {size_t dest=labels.at(target);if(dest==SIZE_MAX)throw std::runtime_error("Unbound IR target");frame.pc=dest;}};
            switch(op.op){
            case IROp::Bind:break;
            case IROp::Start:frame.error=op.b;frame.ret=op.c;break;
            case IROp::End:finish(1);break;
            case IROp::Immediate:frame.acc=op.a;break;
            case IROp::Compare:frame.equal=frame.acc==op.a;break;
            case IROp::Jump:jump(op.a);break;
            case IROp::Equal:if(frame.equal)jump(op.a);break;
            case IROp::NotEqual:if(!frame.equal)jump(op.a);break;
            case IROp::Save:frame.saved=frame.acc;break;
            case IROp::Restore:frame.acc=frame.saved;break;
            case IROp::Decode:frame.acc-=128;break;
            case IROp::Helper:if(op.a<0||op.a>=ApiCount)throw std::runtime_error("Invalid IR helper");frame.acc=bridge->api[op.a](bridge,op.b,op.flag?frame.incoming:op.c);if(!frame.acc)finish(0);break;
            case IROp::Call:{Frame next{labels.at(op.a),op.flag?frame.acc:op.b};next.checked=op.c!=0;stack.push_back(next);break;}
            }
        }
        return final;
    }
};
struct Session {
    const Program& program;void* memory;std::shared_ptr<NativeCode> code;std::vector<std::shared_ptr<Worker>> workers;std::thread::id owner;
    Session(const Program& p,void* m):program(p),memory(m),owner(std::this_thread::get_id()){}
    ~Session(){for(auto& w:workers)w->request_stop();for(auto& w:workers)if(w->thread.joinable())w->thread.join();}
    bool running()const{for(auto& w:workers)if(!w->done)return true;return false;}
};
static State& active(){if(!current_state)throw std::runtime_error("This operation requires the prefix runtime");return *current_state;}
static bool stopping(State& s){return s.worker&&s.worker->stop.load();}
static void capture_error(State&,const std::string&);
static void cancel_check(State& s){if(stopping(s)&&++s.worker->stop_checks>512)throw std::runtime_error("Thread stopped");}
template<int (*F)(State&,int,int)> int __cdecl Guard(void* context,int a,int b){
    State& s=*static_cast<Bridge*>(context)->state;
    try{return F(s,a,b);}catch(const std::exception& e){capture_error(s,e.what());return 0;}
    catch(...){capture_error(s,"Unknown runtime failure");return 0;}
}
static int begin_expr(State& s,int id,int expected){
    s.debug_expression=id;
    if((size_t)id<s.program.debug_expressions.size())source_debugger.point(s,s.program.debug_expressions[id],false);
    cancel_check(s);
    const Expr& e=s.expr(id);
    if(e.kind==UserCall&&e.children.size()!=s.program.user_functions.at(e.aux).types.size())throw std::runtime_error("Function argument count: "+e.text);
    if(expected<0&&e.kind!=Name&&e.kind!=Array&&e.kind!=StringRef&&e.kind!=Member)throw std::runtime_error("Variable expected");
    if(expected==0&&(e.kind==String||e.kind==StringRef||e.kind==ToString))throw std::runtime_error("Numeric expression expected");
    if(e.kind==NewObject&&s.program.object_types.at(e.aux-6).base!=ListType){const ObjectType& type=s.program.object_types.at(e.aux-6);size_t count=type.is_class?(type.constructor<0?0:s.program.user_functions.at(type.constructor).types.size()):type.fields.size();if(e.children.size()!=count&&(type.is_class||!e.children.empty()))throw std::runtime_error("New argument count: "+type.name);}
    Frame f(expected,s.values.size());f.debug_id=id;
    if(e.kind==Call){
        FunctionCache& cache=s.functions_cache.at(id);
        if(cache.generation!=function_generation){auto it=functions.find(e.text);if(it==functions.end())throw std::runtime_error("Unknown value: "+e.text);
            cache.function=it->second;cache.generation=function_generation;}
        f.function=cache.function;
        size_t count=e.children.size();
        if(e.text=="Load"){if(count!=1&&count!=2)throw std::runtime_error("Load needs one or two arguments");}
        else if(count!=f.function.parameters->size())throw std::runtime_error("Function argument count: "+e.text);
    }
    if(expected==N_STRING&&e.kind!=ValueCall&&e.kind!=DynamicCall&&e.kind!=ForeignCall&&e.kind!=Collection&&e.kind!=Member&&e.kind!=MethodCall&&e.kind!=String&&e.kind!=StringRef&&e.kind!=ToString&&!(e.kind==Binary&&e.aux==1)&&!(e.kind==Call&&f.function.result_type==N_STRING)&&!(e.kind==UserCall&&(s.program.user_functions.at(e.aux).type==N_STRING||s.program.user_functions.at(e.aux).type==AnyValue)))
        throw std::runtime_error("String expression must begin with &, @, $, +, or a String-returning function");
    s.frames.push_back(std::move(f));return 1;
}
static int object_child_expected(State&,int,int);
static int child_expected(State& s,int id,int child){
    const Expr& e=s.expr(id);int expected=0;
    if(e.kind==ToString)expected=AnyValue;
    if(e.kind==Cast)expected=e.aux==AnyValue?AnyValue:e.aux==N_STRING?N_STRING:0;
    if(e.kind==Binary&&s.frame().expected==N_STRING)expected=N_STRING;
    if(e.kind==Binary&&(e.aux==13||e.aux==14))expected=AnyValue;
    if(e.kind==Binary&&e.aux==1&&s.frame().expected==AnyValue)expected=AnyValue;
    if(e.kind==Call){
        if(e.text=="Load")expected=child==0?N_STRING:0;
        else {int t=s.frame().function.parameters->at(child);expected=t<0?t:(t==N_STRING||t==AnyValue)?t:0;}
    }
    if(e.kind==UserCall){int t=s.program.user_functions.at(e.aux).types.at(child);expected=t==N_STRING||t>=6?t:0;}
    if(e.kind>=NewObject)return object_child_expected(s,id,child)+128;
    // Encode expected values so success and false cannot be confused with errors.
    return expected+128;
}
static int argument_ready(State& s,int id,int child){
    const Expr& e=s.expr(id);
    if(e.text!="Load"||e.kind!=Call){
        int type=(e.kind==NewObject||e.kind==MethodCall)?object_child_expected(s,id,child):e.kind==UserCall?s.program.user_functions.at(e.aux).types.at(child):s.frame().function.parameters->at(child);
        if(type>0)s.values.back().value=ConvertOwned(std::move(s.values.back().value),type);
    }
    return 1;
}
static int literal(State& s,int id,int){s.finish(ResultValue(s.literals.at(id)));return 1;}
static int variable(State& s,int id,int){
    const Expr& e=s.expr(id);int expected=s.frame().expected;
    if(!e.space.empty()){auto c=constants.find(e.text);if(c==constants.end())throw std::runtime_error("Unknown module value: "+e.text);s.finish(ResultValue(N_Value::integer(c->second)));return 1;}
    N_Value* resolved=s.resolve(e);
    if(!resolved&&e.kind==Name&&expected>=0){
        auto c=constants.find(e.text);if(c!=constants.end()){s.finish(ResultValue(N_Value::integer(c->second)));return 1;}
        throw std::runtime_error("Unknown value: "+e.text);
    }
    if(!resolved)throw std::runtime_error("Unknown variable: "+e.text);
    N_Value& value=*resolved;
    if(expected<0&&expected!=-100&&value.type!=-expected)throw std::runtime_error("Reference parameter type mismatch");
    if(e.kind==StringRef&&expected>=0&&value.type!=N_STRING)throw std::runtime_error("String variable expected");
    if(expected>=0&&s.move_local_return(id,e,resolved)){s.finish(ResultValue(std::move(value)));return 1;}
    s.finish(ResultValue(value,expected<0?&value:NULL));return 1;
}
static int convert(State& s,int id,int){N_Value v=s.values.back().value.convert(s.expr(id).aux);s.finish(ResultValue(std::move(v)));return 1;}
static int stringify(State& s,int,int){N_Value v=N_Value::string(s.values.back().value.text());s.finish(ResultValue(std::move(v)));return 1;}
static int negate(State& s,int,int){N_Value v=N_Value::boolean(s.values.back().value.number()==0);s.finish(ResultValue(std::move(v)));return 1;}
static int random_value(State& s,int,int){s.finish(ResultValue(N_Value::integer(std::rand())));return 1;}
template<int Op> static int binary(State& s,int,int){
    size_t base=s.frame().base;if(s.values.size()!=base+2)throw std::runtime_error("Invalid binary operands");
    N_Value v;
    if(Op==1&&(s.frame().expected==N_STRING||(s.frame().expected==AnyValue&&s.values[base].value.type==N_STRING&&s.values[base+1].value.type==N_STRING)))v=N_Value::string(s.values[base].value.s+s.values[base+1].value.s);
    else v=ApplyBinary(Op,s.values[base].value,s.values[base+1].value);
    s.finish(ResultValue(std::move(v)));return 1;
}
static int invoke(State& s,int id,int){
    const Expr& e=s.expr(id);const Frame f=s.frame();size_t count=e.children.size();
    if(e.text=="Load"){
        if(s.worker||(s.session&&(std::this_thread::get_id()!=s.session->owner||s.session->running())))throw std::runtime_error("Load libraries before starting worker threads");
        N_Value name=s.values.at(f.base).value.convert(N_STRING);
        // Packing is a build setting resolved before any script side effects.
        struct Request {bool previous;Request(bool pack):previous(packed_library_request){packed_library_request=pack;}~Request(){packed_library_request=previous;}} request(e.aux!=0);
        void* args[]={name.pointer()};N_Value result(N_BOOL);LoadDll(args,result.pointer());native_prepare(s);s.finish(ResultValue(std::move(result)));return 1;
    }
    if((s.worker||(s.session&&std::this_thread::get_id()!=s.session->owner))&&(e.text=="RegisterDoc"||e.text=="Help"||e.text=="Doc"))throw std::runtime_error("Documentation functions belong to the main thread");
    if(s.worker||(s.session&&std::this_thread::get_id()!=s.session->owner)){std::string owner=FunctionOwner(e.text);if(owner=="teasyx"||owner=="io"||owner=="output"||owner=="dailysystem"||owner=="opengl3d"||e.text=="Eeg")throw std::runtime_error("Console, UI and graphics functions belong to the main thread; send a queue message instead");}
    if(e.text=="RegisterDoc"&&s.session&&s.session->running())throw std::runtime_error("Register documents before starting worker threads");
    std::vector<N_Value> storage(count);std::vector<void*> args(count);std::vector<N_Value*> refs(count,NULL);
    for(size_t i=0;i<count;++i){
        ResultValue& v=s.values.at(f.base+i);int t=f.function.parameters->at(i);
        storage[i]=std::move(v.value);refs[i]=t<0?v.reference:NULL;args[i]=t==AnyValue?&storage[i]:storage[i].pointer();
    }
    N_Value result(f.function.result_type);f.function.function(args.empty()?NULL:&args[0],result.pointer());
    static const std::set<std::string> resources={"ThreadStart","QueueCreate","WsListen","WsAccept","WsConnect","GetL","GetFW","GetCW","initgraph","initgraph_ex","GetHWnd","GetImageHDC","ImageCreate","ImageCopy","CreatePoints","CreateRect","CreateMessage","CreateMouseMessage","CreateBuffer","LineStyleBuffer","FillStyleImage","CreateRectRegion","CreateEllipseRegion","CreatePolygonRegion","GetImageBuffer","GetWorkingImage","getlinestyle_obj","getfillstyle_obj","gettextstyle_obj"};if(resources.count(e.text))result.external=true;
    for(size_t i=0;i<count;++i)if(refs[i])*refs[i]=storage[i];
    s.finish(ResultValue(std::move(result)));return 1;
}
static int begin_statement(State& s,int id,int){const auto& node=s.program.statements.at(id);if(s.get_num()==0&&((node.kind==Declare&&s.frozen_bindings.count(node.name))||(node.kind==Assign&&node.name.find("__init:")==0&&s.frozen_bindings.count(node.name.substr(7)))))return 1;cancel_check(s);s.statement_id=id;s.line=node.line;s.debug_expression=-1;if(s.skipped())return 1;
    if(node.kind!=Empty&&node.kind!=Sequence&&node.kind!=Declare&&node.kind!=PrefixWhile)source_debugger.point(s,source_debugger.statement(s,id),true);return 2;}
static int enter_block(State& s,int,int){s.level_create(1,0);return 1;}
static int leave_scope(State& s,int,int){s.leave();return 1;}
static int declare_variable(State& s,int id,int){
    const Statement& st=s.program.statements.at(id);std::vector<int> dims;
    for(size_t i=s.values.size()-st.expressions.size();i<s.values.size();++i)dims.push_back((int)s.values[i].value.number());
    s.values.resize(s.values.size()-st.expressions.size());s.Create_var(st.name,st.type,s.get_num(),dims);if(st.type>=6&&st.type!=AnyValue&&!s.program.object_types.at(st.type-6).is_class)for(N_Value& value:s.LocalValues(st.name,s.get_num()))value=s.heap.make(st.type,0,s.local_site(s.escape.declarations,id));return 1;
}
static int begin_assignment(State& s,int,int){
    if(s.values.empty()||!s.values.back().reference)throw std::runtime_error("Assignment target expected");
    N_Value* ref=s.values.back().reference;s.assignments.push_back(ref);s.assignment_pins.push_back(s.values.back().pin);s.values.pop_back();
    return ref->dynamic?AnyValue+128:ref->type==N_STRING||ref->type>=6?ref->type+128:128;
}
static int assign_variable(State& s,int,int){
    N_Value value=s.pop();N_Value* target=s.assignments.back();s.assignments.pop_back();size_t old_capacity=target->type==N_STRING?target->s.capacity():0;s.Change_var(*target,std::move(value));if(target->type==N_STRING&&target->s.capacity()>old_capacity)s.heap.charge(target->s.capacity()-old_capacity);s.assignment_pins.pop_back();return 1;
}
static int discard(State& s,int,int){s.pop();return 1;}
static int test_if(State& s,int,int){bool execute=s.pop().number()!=0;s.set_f(s.get_num(),0,!execute);return execute?2:1;}
static int test_else(State& s,int,int){return s.get_f(s.get_num(),0)?2:1;}
static int begin_for(State& s,int id,int){Loop loop;loop.variable=s.program.statements.at(id).name;loop.local=s.program.statements.at(id).type==N_INT;s.loops.push_back(loop);return 1;}
static int set_for_field(State& s,int field,int){int value=(int)s.pop().number();Loop& loop=s.loops.back();if(field==0)loop.current=value;else if(field==1)loop.finish=value;else loop.step=value;return 1;}
static int enter_loop(State& s,int,int){s.level_create(2,0);return 1;}
static int test_for(State& s,int,int){
    Loop& loop=s.loops.back();if(loop.step==0)throw std::runtime_error("For Step cannot be zero");
    bool execute=loop.step>0?loop.current<loop.finish:loop.current>loop.finish;
    if(execute&&!loop.variable.empty()){
        if(loop.local&&!loop.initialized){s.Create_var(loop.variable,N_INT,s.get_num(),std::vector<int>());loop.initialized=true;}
        std::vector<int> indices;N_Value* target=s.ResolveVar(loop.variable,s.get_num(),indices,true);if(!target)throw std::runtime_error("Unknown variable: "+loop.variable);
        s.Change_var(*target,N_Value::integer(loop.current));
    }
    return execute?2:1;
}
static int advance_for(State& s,int,int){if(s.get_f(s.get_num(),2))return 1;s.loops.back().current+=s.loops.back().step;return 2;}
static int end_for(State& s,int,int){s.loops.pop_back();s.leave();return 1;}
static int test_condition(State& s,int id,int){s.statement_id=id;s.line=s.program.statements.at(id).line;return s.pop().number()!=0?2:1;}
static int test_break(State& s,int,int){return s.get_f(s.get_num(),2)?1:2;}
static int set_gap(State& s,int,int){s.gap(false);return 1;}
static int set_break(State& s,int,int){s.gap(true);return 1;}
static int set_line(State& s,int id,int){s.statement_id=id;s.line=s.program.statements.at(id).line;s.debug_expression=-1;if(s.program.statements.at(id).kind==PrefixWhile)source_debugger.point(s,source_debugger.statement(s,id),true);return 1;}
static int enter_function(State& s,int id,int){
    if(s.users.size()>=128)throw std::runtime_error("Function recursion exceeds 128 calls");
    const UserFunction& f=s.program.user_functions.at(s.expr(id).aux);size_t base=s.frame().base;
    UserFrame caller(s.get_num(),f.type);caller.function=s.expr(id).aux;caller.line=s.line;caller.statement=s.statement_id;caller.owner=f.owner;if(f.type>=6&&f.type!=AnyValue&&!s.program.object_types.at(f.type-6).is_class)caller.result=s.heap.make(f.type);s.users.push_back(caller);s.level_create(1,0);s.EnterFunctionScope(s.get_num());
    for(size_t i=0;i<f.names.size();++i){s.Create_var(f.names[i],f.types[i],s.get_num(),std::vector<int>());s.GetVar(f.names[i],s.get_num(),std::vector<int>())=ConvertOwned(std::move(s.values.at(base+i).value),f.types[i]);}
    return 1;
}
static int leave_function(State& s,int,int){
    UserFrame f=s.users.back();while(s.get_num()>f.level)s.leave();s.LeaveFunctionScope();s.users.pop_back();s.line=f.line;s.statement_id=f.statement;s.finish(ResultValue(std::move(f.result)));return 1;
}
static int return_expected(State& s,int,int){if(s.users.empty())throw std::runtime_error("Return outside Def");return (s.users.back().type==N_STRING||s.users.back().type>=6?s.users.back().type:0)+128;}
static int set_return(State& s,int,int){s.users.back().result=ConvertOwned(s.pop(),s.users.back().type);return 1;}
static N_Value call_generated(State& s,int function,std::vector<N_Value> args,const N_Value& receiver=N_Value(),std::vector<N_Value>* captured=NULL);
static bool descendant(const Program& p,int child,int parent){while(child>=6){if(child==parent)return true;child=p.object_types.at(child-6).base;}return false;}
static void access_member(State& s,int access,int owner){int caller=s.users.empty()?0:s.users.back().owner;if(access==0||caller==owner||(access==1&&descendant(s.program,caller,owner)))return;throw std::runtime_error("Member access denied (Private/Protected)");}
static int method_id(State& s,const Expr& e,const ResultValue& receiver){
    if(!receiver.value.object)throw std::runtime_error("Method call on Null or primitive");
    const ObjectType& type=s.program.object_types.at(receiver.value.type-6);auto found=type.methods.find(e.text);if(found==type.methods.end())throw std::runtime_error("Unknown method: "+type.name+"."+e.text);access_member(s,s.program.user_functions.at(found->second).access,s.program.user_functions.at(found->second).owner);
    int id=receiver.base_view?found->second:receiver.value.object->definition().methods.at(e.text);if(s.frame().expected==N_STRING&&s.program.user_functions.at(id).type!=N_STRING)throw std::runtime_error("String-returning method expected; use $ to stringify");if(e.children.size()!=s.program.user_functions.at(id).types.size()+1)throw std::runtime_error("Method argument count: "+e.text);return id;
}
static int object_child_expected(State& s,int id,int child){const Expr& e=s.expr(id);
    if(e.kind>=FunctionValue){if(e.kind==ValueCall){if(child==0)return AnyValue;return AnyValue;}return AnyValue;}
    if(e.kind==Collection){if(e.aux==MakeMap)return child%2==0?(int)N_STRING:(int)AnyValue;if(e.aux==MakeError)return N_STRING;if(e.aux>=MapGet&&e.aux<=MapSize&&child==1)return N_STRING;return AnyValue;}
    if(e.kind==Member||e.kind==IsNullValue||e.kind==IsAValue)return 127;
    if(e.kind==MethodCall){if(child==0)return 127;if(s.values.at(s.frame().base).value.type==NativeType)return AnyValue;int function=method_id(s,e,s.values.at(s.frame().base));s.frame().script_function=function;return s.program.user_functions.at(function).types.at(child-1);}
    if(e.kind==NewObject){const ObjectType& type=s.program.object_types.at(e.aux-6);if(type.base==ListType)return AnyValue;if(type.base==MapType)throw std::runtime_error("Initialize a typed Map with Map ( Pair ... )");if(!type.is_class){if(e.children.size()!=type.fields.size())throw std::runtime_error("Struct constructor needs all fields, or no arguments");return type.fields.at(child).type;}if(type.constructor<0)throw std::runtime_error("Class has no Init parameters");const UserFunction& f=s.program.user_functions.at(type.constructor);if(e.children.size()!=f.types.size())throw std::runtime_error("Init argument count");return f.types.at(child);}return 127;
}
static void construct_base(State& s,int type,const N_Value& receiver){int base=s.program.object_types.at(type-6).base;if(!base)return;construct_base(s,base,receiver);int init=s.program.object_types.at(base-6).constructor;if(init>=0)call_generated(s,init,std::vector<N_Value>(),receiver);}
static int collection_operation(State&,int,int);
static int value_operation(State&,int,int);
static N_Value foreign_call(State&,const Expr&,size_t);
static N_Value cpp_call(State&,const std::string&,const std::string&,const nlohmann::json&);
static N_Value external_function(State&,const N_Value&,const Expr&,size_t);
static N_Value invoke_function(State&,const N_Value&,const std::vector<N_Value>&);
static N_Value compile_value(State&,const Expr&,size_t);
static N_Value load_artifact(State&,const N_Value&);
static N_Value dynamic_call(State&,const Expr&,size_t);
static N_Value external_member(State&,const Expr&,size_t);
static int object_operation(State& s,int id,int){const Expr& e=s.expr(id);size_t base=s.frame().base;N_Value result;
    if(e.kind==Collection)return collection_operation(s,id,0);
    if(e.kind>=FunctionValue)return value_operation(s,id,0);
    if((e.kind==Member||e.kind==MethodCall)&&s.values.at(base).value.type==NativeType){result=external_member(s,e,base);s.finish(ResultValue(std::move(result)));return 1;}
    if(e.kind==NullValue){s.finish(ResultValue(N_Value(0)));return 1;}
    if(e.kind==SelfValue||e.kind==BaseValue){if(s.users.empty()||!s.users.back().receiver.object)throw std::runtime_error("Self requires a method");result=s.users.back().receiver;ResultValue value(result);if(e.kind==BaseValue){int parent=s.program.object_types.at(s.users.back().owner-6).base;if(!parent)throw std::runtime_error("Base requires inheritance");value.value.type=parent;value.base_view=true;}s.finish(value);return 1;}
    if(e.kind==Member){const ResultValue receiver=s.values.at(base);if(!receiver.value.object)throw std::runtime_error("Member access on Null or primitive");if(ContainerKind(receiver.value))throw std::runtime_error("Container fields are private; use List/Map operations");const ObjectType& type=s.program.object_types.at(receiver.value.type-6);auto& cache=s.member_cache.at(id);if(cache.type!=receiver.value.type){size_t index=0;while(index<type.fields.size()&&type.fields[index].name!=e.text)++index;if(index==type.fields.size())throw std::runtime_error("Unknown field: "+e.text);cache={receiver.value.type,index};}const ObjectField& field=type.fields[cache.index];access_member(s,field.access,field.owner);N_Value& slot=receiver.value.object->fields.at(cache.index);int expected=s.frame().expected;if(expected<0&&expected!=-100&&slot.type!=-expected)throw std::runtime_error("Reference parameter type mismatch");if(expected==N_STRING&&slot.type!=N_STRING)throw std::runtime_error("String member expected");ResultValue value(slot,expected<0?&slot:NULL);value.pin=receiver.value.object;s.finish(value);return 1;}
    if(e.kind==IsNullValue||e.kind==IsAValue){const N_Value& value=s.values.at(base).value;if((value.type>0&&value.type<6)||value.type==N_LONG)throw std::runtime_error("Object expression required");result=N_Value::boolean(e.kind==IsNullValue?!value.object:value.object&&ObjectIsA(*value.object,e.aux));s.finish(ResultValue(std::move(result)));return 1;}
    if(e.kind==MethodCall){int function=method_id(s,e,s.values.at(base));N_Value receiver=s.values.at(base).value;std::vector<N_Value> args;for(size_t i=1;i<e.children.size();++i)args.push_back(std::move(s.values.at(base+i).value));result=call_generated(s,function,std::move(args),receiver);s.finish(ResultValue(std::move(result)));return 1;}
    if(e.kind==NewObject){const ObjectType& type=s.program.object_types.at(e.aux-6);result=s.make_object(e.aux,id);std::vector<N_Value> args;for(size_t i=0;i<e.children.size();++i)args.push_back(std::move(s.values.at(base+i).value));
        if(type.base==ListType){if(args.size()>1000000)throw std::runtime_error("List exceeds one million items");for(const auto& arg:args){CheckContainerWrite(*result.object,arg);result.object->fields.push_back(ConvertOwned(arg,arg.type));}}else if(type.base==MapType){if(!args.empty())throw std::runtime_error("Initialize a typed Map with Map ( Pair ... )");}else if(!type.is_class){if(!args.empty()&&args.size()!=type.fields.size())throw std::runtime_error("Struct constructor argument count");for(size_t i=0;i<args.size();++i)result.object->fields[i]=ConvertOwned(std::move(args[i]),type.fields[i].type);}
        else{construct_base(s,e.aux,result);if(type.constructor>=0)call_generated(s,type.constructor,std::move(args),result);else if(!args.empty())throw std::runtime_error("Class has no Init parameters");}s.finish(ResultValue(std::move(result)));return 1;}
    throw std::runtime_error("Unknown object operation");
}
#include "runtime_extensions.h"
#include "runtime_bridge.h"
#include "module_link.h"
#include "value_graph.h"
#include "native_cpp_tier.h"
struct InlineEnv {const UserFunction* function;const N_Value* args;};
static N_Value fused_eval(State& s,int id,const InlineEnv* env=nullptr);
struct FastNumber {int type;double number;long long long_value;};
static bool fast_number_value(const N_Value& value,FastNumber& out){if(value.type==N_LONG){out={N_LONG,(double)value.l,value.l};return true;}if(value.type<1||value.type>4)return false;out={value.type,value.number(),0};return true;}
static FastNumber fast_binary(int operation,const FastNumber& left,const FastNumber& right){
    if((left.type==N_LONG||right.type==N_LONG)&&left.type!=N_DOUBLE&&right.type!=N_DOUBLE){
        long long a=left.type==N_LONG?left.long_value:(long long)left.number,b=right.type==N_LONG?right.long_value:(long long)right.number;
        if(operation>=9&&operation<=16){bool result=operation==9?a>b:operation==10?a>=b:operation==11?a<b:operation==12?a<=b:operation==13?a==b:operation==14?a!=b:operation==15?(a!=0&&b!=0):(a!=0||b!=0);return {N_BOOL,result?1.0:0.0,0};}
        if((operation==4||operation==5)&&b==0)throw std::runtime_error("Division by zero");if((operation==4||operation==5)&&a==LLONG_MIN&&b==-1)throw std::runtime_error("Long overflow");
        unsigned long long x=(unsigned long long)a,y=(unsigned long long)b;long long result=operation==1?(long long)(x+y):operation==2?(long long)(x-y):operation==3?(long long)(x*y):operation==4?a/b:operation==5?a%b:operation==6?(a&b):operation==7?(a|b):(a^b);return {N_LONG,(double)result,result};
    }
    double a=left.number,b=right.number;int ai=(int)a,bi=(int)b;
    if(operation>=9&&operation<=16){bool result=operation==9?a>b:operation==10?a>=b:operation==11?a<b:operation==12?a<=b:operation==13?a==b:operation==14?a!=b:operation==15?(a!=0&&b!=0):(a!=0||b!=0);return {N_BOOL,result?1.0:0.0,0};}
    if(operation==5||operation==6||operation==7||operation==8){if(operation==5&&bi==0)throw std::runtime_error("Modulo by zero");int result=operation==5?ai%bi:operation==6?ai&bi:operation==7?ai|bi:ai^bi;return {N_INT,(double)result,0};}
    if(operation==4&&b==0)throw std::runtime_error("Division by zero");int promoted=(left.type==N_DOUBLE||right.type==N_DOUBLE)?N_DOUBLE:std::max(left.type,right.type);double result=operation==1?a+b:operation==2?a-b:operation==3?a*b:a/b;return {promoted,result,0};
}
static int inline_return(State& s,int function);
static N_Value number_value(const FastNumber& value);
static bool fused_number(State& s,int id,FastNumber& out,const InlineEnv* env=nullptr){
    const Expr& e=s.expr(id);if(e.kind==Number)return fast_number_value(s.literals.at(id),out);
    if(e.kind==Name){if(env)for(size_t i=0;i<env->function->names.size();++i)if(env->function->names[i]==e.text)return fast_number_value(env->args[i],out);if(!e.space.empty()){auto constant=constants.find(e.text);if(constant==constants.end())throw std::runtime_error("Unknown module value: "+e.text);out={N_INT,(double)constant->second,0};return true;}N_Value* value=s.resolve_fast(id,e);if(value)return fast_number_value(*value,out);auto constant=constants.find(e.text);if(constant==constants.end())throw std::runtime_error("Unknown value: "+e.text);out={N_INT,(double)constant->second,0};return true;}
    if(e.kind==UserCall){int returned=inline_return(s,e.aux);if(returned<0||e.children.size()!=1)return false;const UserFunction& function=s.program.user_functions.at(e.aux);FastNumber argument;if(!fused_number(s,e.children.at(0),argument,env))return false;N_Value arg=number_value(argument).convert(function.types.at(0));InlineEnv nested{&function,&arg};if(!fused_number(s,returned,out,&nested))return false;if(out.type!=function.type){N_Value result=number_value(out).convert(function.type);return fast_number_value(result,out);}return true;}
    if(e.kind!=Binary)return false;FastNumber left,right;if(!fused_number(s,e.children.at(0),left,env)||!fused_number(s,e.children.at(1),right,env))return false;out=fast_binary(e.aux,left,right);return true;
}
static N_Value number_value(const FastNumber& value){N_Value out(value.type);if(value.type==N_LONG)out.l=value.long_value;else if(value.type==N_BOOL)out.b=value.number!=0;else if(value.type==N_CHAR)out.c=(signed char)(int)value.number;else if(value.type==N_INT)out.i=(int)value.number;else out.d=value.number;return out;}
static bool numeric_value(State& s,int id,N_Value& out,const InlineEnv* env=nullptr){FastNumber value;if(!fused_number(s,id,value,env))return false;out=number_value(value);return true;}
static bool numeric_condition(State& s,int id){FastNumber value;if(fused_number(s,id,value))return value.type==N_LONG?value.long_value!=0:value.number!=0;return fused_eval(s,id).number()!=0;}
static int inline_return(State& s,int function){
    int& cached=s.inline_returns.at(function);if(cached!=-2)return cached;const Statement& body=s.program.statements.at(s.program.user_functions.at(function).body);
    if(body.kind==Return)cached=body.expressions.at(0);else if(body.kind==Sequence&&body.children.size()==1){const Statement& child=s.program.statements.at(body.children.at(0));cached=child.kind==Return?child.expressions.at(0):-1;}else cached=-1;return cached;
}
#include "numeric_tier.h"
static int fast_statement(State& s,int id){
    const Statement& st=s.program.statements.at(id);cancel_check(s);s.statement_id=id;s.line=st.line;
    if(st.kind==Empty)return 1;
    if(st.kind==Sequence){for(int child:st.children){int status=fast_statement(s,child);if(status!=1)return status;}return 1;}
    if(st.kind==Scope){s.level_create(1,0);try{int status=fast_statement(s,st.children.at(0));s.leave();return status;}catch(...){s.leave();throw;}}
    if(st.kind==Assign){const Expr& target=s.expr(st.expressions.at(0));N_Value* value=s.resolve_fast(st.expressions.at(0),target);if(!value)throw std::runtime_error("Unknown variable: "+target.text);FastNumber number;if(fused_number(s,st.expressions.at(1),number)&&value->type==number.type){if(number.type==N_LONG)value->l=number.long_value;else if(number.type==N_BOOL)value->b=number.number!=0;else if(number.type==N_CHAR)value->c=(signed char)(int)number.number;else if(number.type==N_INT)value->i=(int)number.number;else value->d=number.number;return 1;}N_Value next;if(!numeric_value(s,st.expressions.at(1),next))next=fused_eval(s,st.expressions.at(1));size_t old_capacity=value->type==N_STRING?value->s.capacity():0;s.Change_var(*value,std::move(next));if(value->type==N_STRING&&value->s.capacity()>old_capacity)s.heap.charge(value->s.capacity()-old_capacity);return 1;}
    if(st.kind==Evaluate){fused_eval(s,st.expressions.at(0));return 1;}
    if(st.kind==Choice)return fast_statement(s,st.children.at(numeric_condition(s,st.expressions.at(0))?0:1));
    if(st.kind==Return){if(s.users.empty())throw std::runtime_error("Return outside Def");N_Value value;if(!numeric_value(s,st.expressions.at(0),value))value=fused_eval(s,st.expressions.at(0));s.users.back().result=ConvertOwned(std::move(value),s.users.back().type);return 3;}
    if(st.kind==StopLoop)return 4;if(st.kind==NextLoop)return 5;if(st.kind==Exit)return 2;
    if(st.kind==For){
        int current=(int)fused_eval(s,st.expressions.at(0)).number(),finish=(int)fused_eval(s,st.expressions.at(1)).number(),step=st.expressions.size()>2?(int)fused_eval(s,st.expressions.at(2)).number():1;if(!step)throw std::runtime_error("For Step cannot be zero");
        s.level_create(2,0);N_Value* target=nullptr;
        try{
            if((step>0?current<finish:current>finish)&&st.type==N_INT&&!st.name.empty()){
                s.Create_var(st.name,N_INT,s.get_num(),{});target=s.ResolveVar(st.name,s.get_num(),{},true);
                if(numeric_loop(s,id,&current,finish,step,target)){s.heap.poll();s.leave();return 1;}
            }
            while(step>0?current<finish:current>finish){
                if(!st.name.empty()){
                    if(!target){if(st.type==N_INT)s.Create_var(st.name,N_INT,s.get_num(),{});std::vector<int> indices;target=s.ResolveVar(st.name,s.get_num(),indices,true);if(!target)throw std::runtime_error("Unknown variable: "+st.name);}
                    s.Change_var(*target,N_Value::integer(current));
                }
                int status=fast_statement(s,st.children.at(0));if(status==2||status==3){s.leave();return status;}if(status==4)break;current+=step;
            }
            s.leave();return 1;
        }catch(...){s.leave();throw;}
    }
    if(st.kind==PrefixWhile){
        s.level_create(2,0);
        try{
            if(numeric_loop(s,id)){s.heap.poll();s.leave();return 1;}
            while(numeric_condition(s,st.expressions.at(0))){int status=fast_statement(s,st.children.at(0));if(status==2||status==3){s.leave();return status;}if(status==4)break;}
            s.leave();return 1;
        }catch(...){s.leave();throw;}
    }
    throw std::runtime_error("Unsupported fused statement");
}
static N_Value fused_call(State& s,int function,const std::vector<N_Value>& args){
    const UserFunction& f=s.program.user_functions.at(function);if(args.size()!=f.types.size())throw std::runtime_error("Function argument count: "+f.name);if(s.users.size()>=128)throw std::runtime_error("Function recursion exceeds 128 calls");
    const size_t users=s.users.size(),frames=s.frames.size(),values=s.values.size(),assignments=s.assignments.size(),saved_loops=s.loops.size(),saved_each=s.each.size(),saved_catches=s.catches.size();int line=s.line,statement=s.statement_id;
    UserFrame caller(s.get_num(),f.type);caller.function=function;caller.line=line;caller.statement=statement;s.users.push_back(caller);s.level_create(1,0);s.EnterFunctionScope(s.get_num());
    try{
        for(size_t i=0;i<args.size();++i){if(f.types[i]==N_STRING&&args[i].type!=N_STRING)throw std::runtime_error("Function signature requires String; use $ explicitly: "+f.name);s.Create_var(f.names[i],f.types[i],s.get_num(),{});s.GetVar(f.names[i],s.get_num(),{})=args[i].convert(f.types[i]);}
        fast_statement(s,f.body);N_Value result=s.users.back().result;while(s.get_num()>s.users.back().level)s.leave();s.LeaveFunctionScope();s.users.pop_back();s.line=line;s.statement_id=statement;return result;
    }catch(...){while(s.users.size()>users){while(s.get_num()>s.users.back().level)s.leave();s.LeaveFunctionScope();s.users.pop_back();}s.frames.erase(s.frames.begin()+frames,s.frames.end());s.values.resize(values);s.assignments.resize(assignments);s.assignment_pins.resize(assignments);s.loops.resize(saved_loops);s.each.resize(saved_each);s.catches.resize(saved_catches);throw;}
}
static bool fused_text(State& s,int id,const InlineEnv* env,std::string& out){
    const Expr& e=s.expr(id);
    if(e.kind==String){out=s.literals.at(id).s;return true;}
    if(e.kind==Name){
        const N_Value* value=nullptr;if(env)for(size_t i=0;i<env->function->names.size();++i)if(env->function->names[i]==e.text){value=env->args+i;break;}
        if(!value&&e.space.empty())value=s.resolve_fast(id,e);if(!value||value->type!=N_STRING)return false;out=value->s;return true;
    }
    if(e.kind==ToString){FastNumber number;if(fused_number(s,e.children.at(0),number,env)){if(number.type==N_INT)out=std::to_string((int)number.number);else if(number.type==N_LONG)out=std::to_string(number.long_value);else if(number.type==N_BOOL)out=number.number!=0?"True":"False";else if(number.type==N_CHAR)out=std::string(1,(char)(int)number.number);else out=number_value(number).text();}else out=fused_eval(s,e.children.at(0),env).text();return true;}
    if(e.kind!=Binary||e.aux!=1)return false;std::string left,right;if(!fused_text(s,e.children.at(0),env,left)||!fused_text(s,e.children.at(1),env,right))return false;
    out.reserve(left.size()+right.size());out+=left;out+=right;return true;
}
static N_Value fused_eval(State& s,int id,const InlineEnv* env){
    const Expr& e=s.expr(id);
    if(e.kind==Number||e.kind==String)return s.literals.at(id);
    if(e.kind==Name){if(env)for(size_t i=0;i<env->function->names.size();++i)if(env->function->names[i]==e.text)return env->args[i];if(!e.space.empty()){auto constant=constants.find(e.text);if(constant==constants.end())throw std::runtime_error("Unknown module value: "+e.text);return N_Value::integer(constant->second);}N_Value* value=s.resolve_fast(id,e);if(value)return s.move_local_return(id,e,value)?std::move(*value):*value;auto constant=constants.find(e.text);if(constant!=constants.end())return N_Value::integer(constant->second);throw std::runtime_error("Unknown value: "+e.text);}
    if(e.kind==ToString)return N_Value::string(fused_eval(s,e.children.at(0),env).text());
    if(e.kind==Binary){if(e.aux==1){std::string text;if(fused_text(s,id,env,text))return N_Value::string(std::move(text));}N_Value left=fused_eval(s,e.children.at(0),env),right=fused_eval(s,e.children.at(1),env);if(e.aux==1&&left.type==N_STRING&&right.type==N_STRING){std::string text;text.reserve(left.s.size()+right.s.size());text+=left.s;text+=right.s;return N_Value::string(std::move(text));}return ApplyBinary(e.aux,left,right);}
    if(e.kind==UserCall){
        int returned=inline_return(s,e.aux);if(returned>=0&&e.children.size()==1){const UserFunction& function=s.program.user_functions.at(e.aux);N_Value arg=fused_eval(s,e.children.at(0),env);if(function.types.at(0)==N_STRING&&arg.type!=N_STRING)throw std::runtime_error("Function signature requires String; use $ explicitly: "+function.name);arg=arg.convert(function.types.at(0));InlineEnv nested{&function,&arg};N_Value result;if(!numeric_value(s,returned,result,&nested))result=fused_eval(s,returned,&nested);return result.convert(function.type);}
        std::vector<N_Value> args;args.reserve(e.children.size());for(int child:e.children)args.push_back(fused_eval(s,child,env));return fused_call(s,e.aux,args);
    }
    if(e.kind==Collection){
        if(e.aux==MakeList){
            std::vector<N_Value> values;values.reserve(e.children.size());for(int child:e.children)values.push_back(fused_eval(s,child,env));
            if(values.size()>1000000)throw std::runtime_error("Container exceeds its item limit");N_Value result=s.make_object(ListType,id);result.object->fields.reserve(values.size());for(const auto& value:values)result.object->fields.push_back(copy_value(value));s.heap.charge(result.object->fields.capacity()*sizeof(N_Value));return result;
        }
        if(e.aux>=ListGet&&e.aux<=ListSize){
            N_Value receiver=fused_eval(s,e.children.at(0),env);N_Value argument,input;if(e.children.size()>1)argument=fused_eval(s,e.children.at(1),env);if(e.children.size()>2)input=fused_eval(s,e.children.at(2),env);if(ContainerKind(receiver)!=ListType||!receiver.object)throw std::runtime_error("List operation requires a non-null List");auto& fields=receiver.object->fields;
            if(e.aux==ListSize)return N_Value::integer((int)fields.size());
            if(e.aux==ListPop){if(fields.empty())throw std::runtime_error("ListPop on an empty List");N_Value result=copy_value(fields.back());fields.pop_back();return result;}
            if(e.aux==ListPush){if(fields.size()>=1000000)throw std::runtime_error("List exceeds one million items");auto old=fields.capacity();CheckContainerWrite(*receiver.object,argument);fields.push_back(copy_value(argument));s.heap.charge((fields.capacity()-old)*sizeof(N_Value));return N_Value::integer((int)fields.size());}
            double position=argument.number();if(!(position>=0&&position<fields.size())||position!=(size_t)position)throw std::runtime_error("List index out of range or not an integer");size_t index=(size_t)position;
            if(e.aux==ListGet)return copy_value(fields[index]);CheckContainerWrite(*receiver.object,input);fields[index]=copy_value(input);return N_Value::boolean(true);
        }
        if(e.aux==MakeMap){if(e.children.size()>2000000)throw std::runtime_error("Container exceeds its item limit");std::vector<N_Value> values;values.reserve(e.children.size());for(int child:e.children){values.push_back(fused_eval(s,child,env));if(values.size()%2&&values.back().type!=N_STRING)throw std::runtime_error("Map key must be String");}N_Value result=s.make_object(MapType,id);for(size_t i=0;i<values.size();i+=2){auto& fields=result.object->fields;size_t at=map_position(*result.object,values[i].s);if(at==fields.size()){fields.push_back(values[i]);fields.push_back(copy_value(values[i+1]));map_inserted(*result.object,at);}else fields[at+1]=copy_value(values[i+1]);}s.heap.charge(result.object->fields.capacity()*sizeof(N_Value)+result.object->map_size*64);return result;}
        N_Value receiver=fused_eval(s,e.children.at(0),env),key,input;
        if(e.children.size()>1)key=fused_eval(s,e.children.at(1),env);if(e.children.size()>2)input=fused_eval(s,e.children.at(2),env);
        if(!receiver.object||ContainerKind(receiver)!=MapType)throw std::runtime_error("Map operation requires a non-null Map");auto& object=*receiver.object;auto& fields=object.fields;
        if(e.aux==MapSize){map_refresh(object);return N_Value::integer((int)object.map_size);}
        if(key.type!=N_STRING)throw std::runtime_error("Map key must be String");
        size_t at=map_position(object,key.s);bool found=at<fields.size();
        if(e.aux==MapSet){CheckContainerWrite(object,input);size_t old=fields.capacity();if(!found){if(fields.size()>=2000000)throw std::runtime_error("Map exceeds one million entries");fields.push_back(key);fields.push_back(copy_value(input));map_inserted(object,at);s.heap.charge((fields.capacity()-old)*sizeof(N_Value)+64+key.s.size()*2);}else fields[at+1]=copy_value(input);return N_Value::boolean(true);}
        if(e.aux==MapHas)return N_Value::boolean(found);
        if(e.aux==MapGet){if(!found)throw std::runtime_error("Missing Map key: "+key.s);return copy_value(fields[at+1]);}
        if(e.aux==MapRemove){if(found){object.map_index->erase(key.s);fields[at]=N_Value(0);fields[at+1]=N_Value(0);--object.map_size;if(++object.map_deleted>=4096&&(object.map_deleted>=object.map_size*8||object.map_size==0))map_compact(object);}return N_Value::boolean(found);}
        throw std::runtime_error("Unsupported Map operation");
    }
    throw std::runtime_error("Unsupported fused expression");
}
static int fused_value(State& s,int id,int mode){
    if(DebugRequested()||s.frame().expected<0)return 1;N_Value result;
    if(mode&&try_native_cpp(s,s.expr(id).aux,result)){s.finish(ResultValue(std::move(result)));return 2;}
    if(mode==1)return 1;
    result=fused_eval(s,id);if(s.frame().expected==N_STRING&&result.type!=N_STRING)throw std::runtime_error("String value expected; use $ to stringify");s.finish(ResultValue(std::move(result)));return 2;
}
static int fused_statement(State& s,int id,int){if(DebugRequested())return 1;s.fast_status=fast_statement(s,id);return 2;}
static int fused_status(State& s,int,int){return s.fast_status;}
#define H(f) &Guard<f>
static const Helper api[]={H(begin_expr),H(child_expected),H(literal),H(variable),H(variable),H(convert),
    H(stringify),H(negate),H(random_value),H(invoke),
    H(binary<1>),H(binary<2>),H(binary<3>),H(binary<4>),H(binary<5>),H(binary<6>),H(binary<7>),H(binary<8>),
    H(binary<9>),H(binary<10>),H(binary<11>),H(binary<12>),H(binary<13>),H(binary<14>),H(binary<15>),H(binary<16>),
    H(begin_statement),H(enter_block),H(leave_scope),H(declare_variable),H(assign_variable),H(discard),H(test_if),H(test_else),
    H(begin_for),H(set_for_field),H(enter_loop),H(test_for),H(advance_for),H(end_for),H(test_condition),H(test_break),H(set_gap),H(set_break),H(begin_assignment),H(argument_ready),H(set_line),H(enter_function),H(leave_function),H(return_expected),H(set_return),H(object_operation),H(enter_try),H(catch_error),H(leave_try),H(raise_error),H(enter_each),H(next_each),H(leave_each),H(fused_value),H(fused_statement),H(fused_status)};
#undef H
static_assert(sizeof(api)/sizeof(api[0])==ApiCount,"Native API table must match its named contract");

static N_Value call_generated(State& s,int function,std::vector<N_Value> args,const N_Value& receiver,std::vector<N_Value>* captured){
    auto code_version=s.session->code;const UserFunction& f=s.program.user_functions.at(function);if(args.size()!=f.types.size())throw std::runtime_error("Function argument count: "+f.name);if(s.users.size()>=128)throw std::runtime_error("Function recursion exceeds 128 calls");
    const size_t users=s.users.size(),frames=s.frames.size(),values=s.values.size(),assignments=s.assignments.size();const size_t saved_loops=s.loops.size(),saved_each=s.each.size(),saved_catches=s.catches.size();int line=s.line,statement=s.statement_id;
    UserFrame caller(s.get_num(),f.type);caller.function=function;caller.owner=f.owner;caller.receiver=receiver;if(f.owner)caller.receiver.type=f.owner;if(f.type>=6&&f.type!=AnyValue&&!s.program.object_types.at(f.type-6).is_class)caller.result=s.heap.make(f.type);caller.line=line;caller.statement=statement;s.users.push_back(caller);s.level_create(1,0);s.EnterFunctionScope(s.get_num());
    try{if(captured){if(captured->size()!=f.captures.size())throw std::runtime_error("Closure capture count changed");for(size_t i=0;i<captured->size();++i)s.BindCaptured(f.captures[i],s.get_num(),captured->at(i));}
        for(size_t i=0;i<args.size();++i){if(f.types[i]==N_STRING&&args[i].type!=N_STRING)throw std::runtime_error("Function signature requires String; use $ explicitly: "+f.name);s.Create_var(f.names[i],f.types[i],s.get_num(),std::vector<int>());s.GetVar(f.names[i],s.get_num(),std::vector<int>())=args[i].convert(f.types[i]);}
        Bridge bridge={api,&s};int status=code_version->invoke(&bridge,f.entry,code_version->ir.functions.at(function));if(!status)throw std::runtime_error(s.error);N_Value result=f.constructor?receiver:s.users.back().result;
        while(s.get_num()>s.users.back().level)s.leave();s.LeaveFunctionScope();s.users.pop_back();s.line=line;s.statement_id=statement;return result;
    }catch(...){while(s.users.size()>users){while(s.get_num()>s.users.back().level)s.leave();s.LeaveFunctionScope();s.users.pop_back();}s.frames.erase(s.frames.begin()+frames,s.frames.end());s.values.resize(values);s.assignments.resize(assignments);s.assignment_pins.resize(assignments);s.loops.resize(saved_loops);s.each.resize(saved_each);s.catches.resize(saved_catches);throw;}
}
static void worker_entry(void* context){
    Worker& w=*static_cast<Worker*>(context);
    try{
        State s(w.session->program);SetObjectTypes(&s.program.object_types);s.session=w.session;s.worker=&w;current_state=&s;restore_state(s,&w.graph);
        N_Value function=s.GetVar("__worker",0,{});w.result=call_generated(s,w.function,{N_Value::string(w.argument)},N_Value(),&function.object->fields).text();current_state=nullptr;
    }catch(const std::exception& e){w.error=e.what();current_state=nullptr;}catch(...){w.error="Unknown worker failure";current_state=nullptr;}{std::lock_guard<std::mutex> lock(w.mutex);w.done=true;}w.changed.notify_all();
}
static Worker& get_worker(int id){State& s=active();if(s.repl)throw std::runtime_error("ThreadStart is unavailable in REPL; run a script for worker threads");if(s.worker||std::this_thread::get_id()!=s.session->owner)throw std::runtime_error("Thread handles belong to the main thread");if(id<=0||(size_t)id>s.session->workers.size())throw std::runtime_error("Invalid thread handle");return *s.session->workers.at(id-1);}
static bool __cdecl thread_start(void* a[],void* r){
    State& s=active();if(s.repl)throw std::runtime_error("ThreadStart is unavailable in REPL; run a script for worker threads");if(s.worker||std::this_thread::get_id()!=s.session->owner)throw std::runtime_error("Start workers from the main thread");if(s.session->workers.size()>=64)throw std::runtime_error("Thread limit is 64 per program");
    const N_Value& callable=*static_cast<N_Value*>(a[0]);if(callable.type!=FuncType||!callable.object||callable.object->resource)throw std::runtime_error("ThreadStart requires a script Func");std::string name=callable.object->text;int id=-1;for(size_t i=0;i<s.program.user_functions.size();++i)if(s.program.user_functions[i].name==name)id=(int)i;
    if(id<0)throw std::runtime_error("Unknown worker function: "+name);const UserFunction& f=s.program.user_functions[id];if(f.types.size()!=1||f.types[0]!=N_STRING)throw std::runtime_error("Worker function requires exactly one String parameter");
    if(f.owner&&f.captures.empty())throw std::runtime_error("Worker requires a function or an explicitly captured closure");
    std::shared_ptr<Worker> w(new Worker);w->session=s.session;w->function=id;w->argument=*static_cast<std::string*>(a[1]);GraphWriter graph(s);Json root=graph.value(callable);w->graph=Json{{"roots",Json{{"__worker",root}}},{"objects",graph.objects}}.dump();s.session->workers.push_back(w);
    try{w->thread=std::thread(worker_entry,w.get());}catch(...){s.session->workers.pop_back();throw;}*static_cast<int*>(r)=(int)s.session->workers.size();return false;
}
static int timeout(int value){if(value< -1||value>30000)throw std::runtime_error("Timeout must be -1 or 0..30000 ms");return value;}
static bool __cdecl thread_join(void* a[],void* r){*static_cast<bool*>(r)=get_worker(*static_cast<int*>(a[0])).wait(timeout(*static_cast<int*>(a[1])));return false;}
static bool __cdecl thread_stop(void* a[],void* r){get_worker(*static_cast<int*>(a[0])).request_stop();*static_cast<bool*>(r)=true;return false;}
static bool __cdecl thread_result(void* a[],void* r){Worker& w=get_worker(*static_cast<int*>(a[0]));if(!w.done)throw std::runtime_error("Thread is still running");if(!w.error.empty())throw std::runtime_error("Worker: "+w.error);*static_cast<std::string*>(r)=w.result;return false;}
static bool __cdecl thread_error(void* a[],void* r){Worker& w=get_worker(*static_cast<int*>(a[0]));if(!w.done)throw std::runtime_error("Thread is still running");*static_cast<std::string*>(r)=w.error;return false;}
static bool __cdecl thread_stopping(void*[],void* r){*static_cast<bool*>(r)=stopping(active());return false;}
static bool __cdecl sleep_ms(void* a[],void* r){int ms=*static_cast<int*>(a[0]);if(ms<0||ms>30000)throw std::runtime_error("SleepMs requires 0..30000 ms");State* s=current_state;if(s&&s->worker){auto& w=*s->worker;std::unique_lock<std::mutex> lock(w.mutex);w.changed.wait_for(lock,std::chrono::milliseconds(ms),[&]{return w.stop.load();});}else std::this_thread::sleep_for(std::chrono::milliseconds(ms));*static_cast<bool*>(r)=false;return false;}
void RegisterThreadFunctions(){
    const PluginFunction entries[]={
        {"ThreadStart","ias",thread_start,"ThreadStart(Func, String) runs a function or closure with one String parameter. Captures are isolated graph snapshots. Load DLLs before starting workers."},
        {"ThreadJoin","bii",thread_join,"ThreadJoin(handle, timeoutMs) waits; -1 means until finished. Returns False on timeout."},
        {"ThreadStop","bi",thread_stop,"ThreadStop(handle) requests cooperative cancellation. Prefix execution and SleepMs observe it automatically."},
        {"ThreadResult","si",thread_result,"ThreadResult(handle) returns the completed function result as text; throws for worker errors or unfinished work."},
        {"ThreadError","si",thread_error,"ThreadError(handle) returns a completed worker error, or an empty String."},
        {"ThreadStopping","b",thread_stopping,"ThreadStopping() tests the current worker stop request."},
        {"SleepMs","bi",sleep_ms,"SleepMs(milliseconds) sleeps 0..30000 ms; worker sleeps wake on cancellation."}
    };std::string previous=registering_library;registering_library="threads";RegisterFunctions(Create_func,entries,sizeof(entries)/sizeof(entries[0]));Setdoc set=RegisterDocument;
#include "../.cache/library-docs/threads.inc"
    registering_library=previous;
}

static void register_program_documents(const Program& program){
    for(const auto& type:program.object_types){std::string text=(type.is_class?"Class ":"Struct ")+type.name;if(type.base)text+=" Extends "+program.object_types.at(type.base-6).name;for(const auto& field:type.fields){static const char* builtins[]={"","Bool","Char","Int","Double","String"};text+="\n"+std::string(field.access==0?"Public ":field.access==1?"Protected ":"Private ")+"Field "+(field.type==AnyValue?std::string("Any"):field.type<=5?std::string(builtins[field.type]):program.object_types.at(field.type-6).name)+" "+field.name;}if(type.constructor>=0)text+="\nConstructor "+program.user_functions.at(type.constructor).name;for(const auto& method:type.methods)text+="\nMethod "+program.user_functions.at(method.second).name;RegisterScriptSignature(type.name,text);}
    for(const UserFunction& f:program.user_functions){std::string doc=f.constructor?"Init ":"Def ";static const char* names[]={"","Bool","Char","Int","Double","String"};if(!f.constructor){doc+=f.type==AnyValue?std::string("Any"):f.type<=5?names[f.type]:program.object_types.at(f.type-6).name;doc+=" ";}if(!f.constructor)doc+=f.name;doc+=" (";for(size_t i=0;i<f.names.size();++i)doc+=" "+(f.types[i]==AnyValue?std::string("Any"):f.types[i]<=5?std::string(names[f.types[i]]):program.object_types.at(f.types[i]-6).name)+" "+f.names[i];doc+=" )\nUser function: scalars and structs copy values; classes share object identity. Recursive calls have independent local scopes.";RegisterScriptSignature(f.name,doc);}
    for(const auto& doc:program.documents)RegisterDocument(doc.topic,doc.text);
    if(!program.modules.empty())for(const auto& alias:program.modules[0].imports)for(const auto& m:program.modules)if(m.path==alias.second){
        std::string summary="Module "+alias.first+" ("+m.path+")";
        for(const auto& symbol:m.exports){std::string qualified=m.prefix+symbol,topic="From "+alias.first+" "+symbol;summary+="\n"+topic;
            try{std::string text=FormatHelp(qualified);size_t at=0;while((at=text.find(m.prefix,at))!=std::string::npos){std::string label="From "+alias.first+" ";text.replace(at,m.prefix.size(),label);at+=label.size();}RegisterDocument(topic,text);}catch(const std::exception&){RegisterDocument(topic,"Exported module value: "+symbol);}}
        for(const auto& d:program.documents)if(d.topic==m.prefix+"Library")summary+="\n"+d.text;RegisterDocument("From "+alias.first,summary);
    }

}

int Execute(Program& program){
    if(program.target_bits!=sizeof(void*)*8)throw std::runtime_error("Native target architecture does not match the runtime");
    if(program.ir.instructions.empty())throw std::runtime_error("Invalid IR entry");
    register_program_documents(program);
    State state(program);const auto* previous_types=SetObjectTypes(&program.object_types);struct TypesRestore{const std::vector<ObjectType>* previous;~TypesRestore(){SetObjectTypes(previous);}} types_restore={previous_types};restore_state(state);Bridge bridge={api,&state};
    auto code=std::make_shared<NativeCode>(program);void* memory=code->memory;
    int result=0,exit_code=0;
    {Session session(program,memory);session.code=code;state.session=&session;current_state=&state;native_prepare(state);
    typedef int (__cdecl *Entry)(Bridge*,int);
    result=code->invoke(&bridge,program.entry,program.ir.entry);
    if(result&& !program.entry_function.empty()){int index=-1;for(size_t i=0;i<program.user_functions.size();++i)if(program.user_functions[i].name==program.entry_function)index=(int)i;if(index<0)throw std::runtime_error("Missing entry function");N_Value value=call_generated(state,index,{});exit_code=value.type==N_INT?value.i:0;if(value.type!=N_INT&&value.type!=0)std::cout<<value.text()<<"\n";}
    current_state=nullptr;}
    if(result==0){std::string file=program.source;if(state.statement_id>=0&&(size_t)state.statement_id<program.locations.size())file=program.locations[state.statement_id];std::cerr<<file<<":"<<state.line<<": "<<state.error<<"\n";return 1;}
    return exit_code;
}

class Module {
public:
    Program& program;void* memory;std::shared_ptr<NativeCode> code;std::unique_ptr<State> state;std::unique_ptr<Session> session;
    std::recursive_mutex mutex;
    explicit Module(Program& p):program(p),memory(NULL){}
    ~Module(){session.reset();state.reset();code.reset();}
};
struct RuntimeContext {
    State* previous;const std::vector<ObjectType>* previous_types;
    explicit RuntimeContext(State* state):previous(current_state),previous_types(SetObjectTypes(&state->program.object_types)){current_state=state;}
    ~RuntimeContext(){current_state=previous;SetObjectTypes(previous_types);}
};
Module* OpenModule(Program& program){
    if(program.ir.instructions.empty())throw std::runtime_error("Invalid library IR entry");
    std::unique_ptr<Module> module(new Module(program));module->code=std::make_shared<NativeCode>(program);module->memory=module->code->memory;
    module->state.reset(new State(program));module->session.reset(new Session(program,module->memory));module->session->code=module->code;module->state->session=module->session.get();RuntimeContext context(module->state.get());
    register_program_documents(program);restore_state(*module->state);
    Bridge bridge={api,module->state.get()};typedef int (__cdecl *Entry)(Bridge*,int);int status=module->code->invoke(&bridge,program.entry,program.ir.entry);if(!status)throw std::runtime_error(module->state->error);
    return module.release();
}
void CallModule(Module* module,int function,void* arguments[],void* result){
    if(!module)throw std::runtime_error("DLL module is not initialized");std::lock_guard<std::recursive_mutex> lock(module->mutex);
    State& s=*module->state;s.error.clear();s.fault=N_Value();RuntimeContext context(&s);const UserFunction& f=module->program.user_functions.at(function);std::vector<N_Value> args;
    for(size_t i=0;i<f.types.size();++i){N_Value v(f.types[i]);switch(v.type){case N_BOOL:v.b=*static_cast<bool*>(arguments[i]);break;case N_CHAR:v.c=*static_cast<signed char*>(arguments[i]);break;case N_INT:v.i=*static_cast<int*>(arguments[i]);break;case N_DOUBLE:v.d=*static_cast<double*>(arguments[i]);break;case N_STRING:v.s=*static_cast<std::string*>(arguments[i]);break;case N_LONG:v.l=*static_cast<long long*>(arguments[i]);break;default:throw std::runtime_error("Unsupported DLL ABI parameter");}args.push_back(v);}
    N_Value value=call_generated(s,function,args).convert(f.type);switch(f.type){case N_BOOL:*static_cast<bool*>(result)=value.b;break;case N_CHAR:*static_cast<signed char*>(result)=value.c;break;case N_INT:*static_cast<int*>(result)=value.i;break;case N_DOUBLE:*static_cast<double*>(result)=value.d;break;case N_STRING:*static_cast<std::string*>(result)=value.s;break;case N_LONG:*static_cast<long long*>(result)=value.l;break;default:throw std::runtime_error("Unsupported DLL ABI result");}
}
static N_Value module_input(State& s,const Json& j){
    if(j.is_object()&&j.contains("$native"))return s.external_objects.at(j["$native"].get<size_t>());
    if(j.is_object()&&j.contains("$resource")){auto v=json_value(s,j.at("value")).convert(j.at("$resource").get<int>());v.external=true;return v;}
    if(j.is_array()){N_Value v=s.heap.make(ListType);for(const auto& item:j)v.object->fields.push_back(module_input(s,item));return v;}
    if(j.is_object()&&!j.contains("$function")){N_Value v=s.heap.make(MapType);for(auto it=j.begin();it!=j.end();++it){v.object->fields.push_back(N_Value::string(it.key()));v.object->fields.push_back(module_input(s,it.value()));}return v;}
    return json_value(s,j);
}
static Json module_output(State& s,const N_Value& v,int depth=0){
    if(depth>64)throw std::runtime_error("ABI value exceeds nesting limit");
    if(v.external)return Json{{"$resource",v.type},{"value",plain_json(s,v)}};
    if(v.object&&(v.type>=16||v.type==NativeType||v.type==PythonType)){s.external_objects.push_back(copy_value(v));return Json{{"$native",s.external_objects.size()-1},{"type",v.object->definition().name}};}
    if(v.object&&ContainerKind(v)==ListType){Json out=Json::array();for(const auto& item:v.object->fields)out.push_back(module_output(s,item,depth+1));return out;}
    if(v.object&&ContainerKind(v)==MapType){Json out=Json::object();for(size_t i=0;i<v.object->fields.size();i+=2)if(v.object->fields[i].type!=0)out[v.object->fields[i].s]=module_output(s,v.object->fields[i+1],depth+1);return out;}
    return plain_json(s,v);
}
std::string CallModuleJson(Module* module,const std::string& name,const std::string& input){
    std::lock_guard<std::recursive_mutex> lock(module->mutex);State& s=*module->state;RuntimeContext context(&s);s.error.clear();s.fault=N_Value();
    Json incoming=Json::parse(input);std::vector<N_Value> args;for(const auto& j:incoming)args.push_back(module_input(s,j));
    N_Value result;int index=-1;N_Value receiver;std::vector<N_Value>* captures=NULL;
    if(name=="$release"){if(!incoming.empty())s.external_objects.at(incoming[0]["$native"].get<size_t>())=N_Value();return "true";}
    if(name=="$release_callback"){s.callbacks.at(incoming[0].get<size_t>())=N_Value();return "true";}
    bool invoked=false;
    if(name.find("$callback:")==0){N_Value fn=s.callbacks.at((size_t)std::stoull(name.substr(10)));result=invoke_function(s,fn,args);invoked=true;}
    else if(name.find("$get:")==0||name.find("$method:")==0){if(args.empty()||!args[0].object)throw std::runtime_error("Native object expected");receiver=args[0];args.erase(args.begin());std::string member=name.substr(name.find(':')+1);
        if(receiver.type==NativeType&&receiver.object->resource){auto lib=std::static_pointer_cast<NativeLibrary>(receiver.object->resource);Json values=Json::array({plain_json(s,receiver)});for(const auto& value:args)values.push_back(plain_json(s,value));return module_output(s,linked_value(s,lib->invoke(name,values),lib)).dump();}
        if(receiver.type==PythonType&&receiver.object->resource){auto worker=std::static_pointer_cast<ProcessRpc>(receiver.object->resource);Json values=Json::array({plain_json(s,receiver),Json::array({member})});if(name.find("$method:")==0){Json parameters=Json::array();for(const auto& value:args)parameters.push_back(plain_json(s,value));values.push_back(parameters);values.push_back(Json::object());}Json value=worker->call(Json{{"op",name.find("$get:")==0?"attr":"method"},{"args",values}});return module_output(s,json_value(s,value)).dump();}
        const auto& type=receiver.object->definition();
        if(name.find("$get:")==0){bool found=false;for(size_t i=0;i<type.fields.size();++i)if(type.fields[i].name==member){access_member(s,type.fields[i].access,type.fields[i].owner);result=receiver.object->fields[i];found=true;break;}if(!found)throw std::runtime_error("Unknown member");}
        else{auto it=type.methods.find(member);if(it==type.methods.end())throw std::runtime_error("Unknown method");index=it->second;access_member(s,s.program.user_functions[index].access,s.program.user_functions[index].owner);}}
    else for(size_t i=0;i<s.program.user_functions.size();++i)if(s.program.user_functions[i].exported&&s.program.user_functions[i].name==name)index=(int)i;
    if(index>=0)result=call_generated(s,index,args,receiver,captures);else if(!invoked&&name.find("$get:")!=0)throw std::runtime_error("Unknown exported function: "+name);
    return module_output(s,result).dump();
}
void CloseModule(Module* module){delete module;}
void SetModuleHost(Module* module,const VshHost& host){if(host.abi!=2)throw std::runtime_error("Incompatible module callback host");module->state->incoming_host=host;}

#ifndef VERYSH_RUNTIME_ONLY
std::vector<std::string> ReplNames(Module* module){
    std::vector<std::string> names;
    // Only declarations that actually reached the persistent root scope exist.
    for(const auto& st:module->program.statements)if(st.kind==Declare&&module->state->Is_var(st.name,0)&&st.name.find("::")==std::string::npos)names.push_back(st.name);
    names.push_back("Compile");return names;
}
int UpdateRepl(Module* module,Program next,size_t first_root){
    State& s=*module->state;if(module->session->running())throw std::runtime_error("REPL cannot replace code while workers are running");
    if(!next.module_name.empty())throw std::runtime_error("Library/Export builds belong in script files, not REPL");
    for(const auto& f:next.user_functions)if(f.exported)throw std::runtime_error("Export belongs in a script DLL, not REPL");
    // Keep type IDs stable when a later local declaration precedes imported
    // types in the parser's declaration pass. Existing objects retain these IDs.
    std::vector<int> order,type_ids(next.object_types.size()+6);
    for(const auto& old:module->program.object_types){size_t i=0;while(i<next.object_types.size()&&next.object_types[i].name!=old.name)++i;if(i==next.object_types.size())throw std::runtime_error("REPL type disappeared");order.push_back((int)i);}
    for(size_t i=0;i<next.object_types.size();++i)if(std::find(order.begin(),order.end(),(int)i)==order.end())order.push_back((int)i);
    for(size_t i=0;i<order.size();++i)type_ids[order[i]+6]=(int)i+6;
    auto type=[&](int id){return id>=6&&id!=AnyValue?type_ids.at(id):id;};
    std::vector<ObjectType> reordered;for(int i:order)reordered.push_back(next.object_types[i]);next.object_types.swap(reordered);
    for(auto& t:next.object_types){t.base=type(t.base);for(auto& f:t.fields){f.type=type(f.type);f.owner=type(f.owner);}}
    for(auto& f:next.user_functions){f.type=type(f.type);f.owner=type(f.owner);for(int& t:f.types)t=type(t);}
    for(auto& st:next.statements)st.type=type(st.type);
    for(auto& e:next.expressions)if(e.kind==NewObject||e.kind==SelfValue||e.kind==BaseValue||e.kind==IsAValue)e.aux=type(e.aux);
    // Old AST IDs are append-only; generate only the new top-level entry calls.
    if(first_root>next.roots.size())throw std::runtime_error("Invalid REPL root boundary");
    std::vector<int> all_roots=next.roots;next.roots.erase(next.roots.begin(),next.roots.begin()+first_root);Generate(next);next.roots.swap(all_roots);
    auto code=std::make_shared<NativeCode>(next);void* memory=code->memory;
    module->program=std::move(next);module->code=code;module->memory=memory;module->session->memory=memory;module->session->code=code;
    // Numeric kernels inline script bodies, so a REPL code replacement must
    // invalidate them along with the ordinary expression/call caches.
    State fresh(module->program);s.functions_cache.swap(fresh.functions_cache);s.literals.swap(fresh.literals);s.slot_cache.swap(fresh.slot_cache);s.member_cache.swap(fresh.member_cache);s.inline_returns.swap(fresh.inline_returns);s.numeric_loops.clear();s.native_units.clear();s.escape=std::move(fresh.escape);s.index_scratch.clear();s.fast_status=1;s.repl=true;s.error.clear();s.fault=N_Value();register_program_documents(module->program);RuntimeContext context(&s);
    Bridge bridge={api,&s};typedef int (__cdecl *Entry)(Bridge*,int);int status=code->invoke(&bridge,module->program.entry,module->program.ir.entry);
    if(!status){std::string error=s.error;while(!s.users.empty()){while(s.get_num()>s.users.back().level)s.leave();s.LeaveFunctionScope();s.users.pop_back();}while(s.get_num()>0)s.leave();s.values.clear();s.frames.clear();s.loops.clear();s.each.clear();s.catches.clear();s.fault=N_Value();s.assignments.clear();s.assignment_pins.clear();throw std::runtime_error(error);}
    return status;
}
#endif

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
    Writer w;w.u32(9);w.u32(p.target_bits);w.text(p.source);w.text(p.origin);w.u32(p.entry);w.data(p.code);
    w.u32((unsigned int)p.expressions.size());for(const Expr& e:p.expressions){w.u32(e.kind);w.u32(e.aux);w.text(e.text);w.text(e.space);w.ints(e.children);}
    w.u32((unsigned int)p.statements.size());for(const Statement& s:p.statements){w.u32(s.kind);w.u32(s.line);w.u32(s.type);w.text(s.name);w.ints(s.expressions);w.ints(s.children);w.ints(s.fields);w.u32((unsigned)s.bindings.size());for(const auto& name:s.bindings)w.text(name);}
    w.ints(p.roots);w.u32((unsigned int)p.libraries.size());for(const PackedLibrary& l:p.libraries){w.text(l.name);w.data(l.bytes);}
    if(p.prefix){w.u32((unsigned int)p.user_functions.size());for(const UserFunction& f:p.user_functions){w.text(f.name);w.u32(f.type);w.u32(f.body);w.u32(f.entry);w.ints(f.types);w.u32((unsigned)f.captures.size());for(const auto& c:f.captures)w.text(c);w.text(f.source);w.u32((unsigned int)f.names.size());for(const std::string& name:f.names)w.text(name);}w.u32((unsigned int)p.locations.size());for(const std::string& location:p.locations)w.text(location);}
    if(p.prefix){
        w.text(p.module_name);w.u32((unsigned)p.object_types.size());for(const auto& t:p.object_types){w.text(t.name);w.u32(t.is_class);w.u32(t.base);w.u32(t.constructor);w.u32((unsigned)t.fields.size());for(const auto& f:t.fields){w.text(f.name);w.u32(f.type);w.u32(f.owner);w.u32(f.access);}w.u32((unsigned)t.methods.size());for(const auto& m:t.methods){w.text(m.first);w.u32(m.second);}}
        w.u32((unsigned)p.documents.size());for(const auto& d:p.documents){w.text(d.topic);w.text(d.text);}for(const auto& f:p.user_functions){w.u32(f.owner);w.u32(f.access);w.u32(f.override_method);w.u32(f.constructor);w.u32(f.exported);}
    }
    w.u32((unsigned)p.unwind.size());for(const auto& u:p.unwind){w.u32(u.begin);w.u32(u.end);w.u32(u.info);}
    w.text(p.definitions);w.text(p.initial_graph);w.text(p.entry_function);w.u32((unsigned)p.definition_sources.size());for(const auto& d:p.definition_sources){w.text(d.first);w.text(d.second);}w.u32((unsigned)p.modules.size());for(const auto& m:p.modules){w.text(m.prefix);w.text(m.path);w.u32((unsigned)m.imports.size());for(const auto& i:m.imports){w.text(i.first);w.text(i.second);}w.u32((unsigned)m.exports.size());for(const auto& e:m.exports)w.text(e);}
    w.u32(p.ir.labels);w.u32(p.ir.entry);w.ints(p.ir.functions);w.u32((unsigned)p.ir.instructions.size());for(const auto& op:p.ir.instructions){w.u32((int)op.op);w.u32(op.a);w.u32(op.b);w.u32(op.c);w.u32(op.flag);}
    return w.bytes;
}
static void check_ids(const std::vector<int>& ids,size_t count){for(int id:ids)if(id<0||(size_t)id>=count)throw std::runtime_error("Invalid payload reference");}
Program Decode(const std::vector<unsigned char>& data){
    Reader r(data);unsigned int version=r.u32();if(version!=9)throw std::runtime_error("Unsupported native payload version");Program p;p.target_bits=(int)r.u32();p.prefix=true;p.source=r.text();p.origin=r.text();p.entry=r.u32();p.code=r.data();
    size_t n=r.count(16);p.expressions.reserve(n);
    for(size_t i=0;i<n;++i){Expr e;e.kind=r.u32();e.aux=r.u32();e.text=r.text();e.space=r.text();e.children=r.ints();if(e.kind<Number||e.kind>ForeignCall)throw std::runtime_error("Invalid expression kind");p.expressions.push_back(std::move(e));}
    n=r.count(28);p.statements.reserve(n);
    for(size_t i=0;i<n;++i){Statement s;s.kind=r.u32();s.line=r.u32();s.type=r.u32();s.name=r.text();s.expressions=r.ints();s.children=r.ints();s.fields=r.ints();size_t binds=r.count(4);for(size_t j=0;j<binds;++j)s.bindings.push_back(r.text());if(s.kind<Empty||s.kind>ForEach||s.line<1)throw std::runtime_error("Invalid statement kind");p.statements.push_back(std::move(s));}
    p.roots=r.ints();n=r.count(8);p.libraries.reserve(n);
    for(size_t i=0;i<n;++i){PackedLibrary l;l.name=r.text();l.bytes=r.data();p.libraries.push_back(std::move(l));}
    if(p.prefix){n=r.count(24);for(size_t i=0;i<n;++i){UserFunction f;f.name=r.text();f.type=r.u32();f.body=r.u32();f.entry=r.u32();f.types=r.ints();size_t caps=r.count(4);for(size_t j=0;j<caps;++j)f.captures.push_back(r.text());f.source=r.text();size_t count=r.count(4);for(size_t j=0;j<count;++j)f.names.push_back(r.text());if(f.names.size()!=f.types.size()||f.type<1||(version<3&&f.type>5)||f.body<0||(size_t)f.body>=p.statements.size()||(!p.code.empty()&&f.entry>=p.code.size()))throw std::runtime_error("Invalid user function");for(int t:f.types)if(t<1||(version<3&&t>5))throw std::runtime_error("Invalid parameter type");p.user_functions.push_back(f);}n=r.count(4);for(size_t i=0;i<n;++i)p.locations.push_back(r.text());if(p.locations.size()!=p.statements.size())throw std::runtime_error("Invalid source locations");}
    if(version>=3){p.module_name=r.text();n=r.count(24);for(size_t i=0;i<n;++i){ObjectType t;t.name=r.text();t.is_class=r.u32()!=0;t.base=(int)r.u32();t.constructor=(int)r.u32();size_t count=r.count(16);for(size_t j=0;j<count;++j){ObjectField f;f.name=r.text();f.type=r.u32();f.owner=r.u32();f.access=r.u32();t.fields.push_back(f);}count=r.count(8);for(size_t j=0;j<count;++j){std::string name=r.text();t.methods[name]=(int)r.u32();}p.object_types.push_back(t);}n=r.count(8);for(size_t i=0;i<n;++i){ScriptDocument d;d.topic=r.text();d.text=r.text();p.documents.push_back(d);}for(auto& f:p.user_functions){f.owner=r.u32();f.access=r.u32();f.override_method=r.u32()!=0;f.constructor=r.u32()!=0;f.exported=r.u32()!=0;}
        int maximum=(int)p.object_types.size()+5;auto valid=[&](int t){return t==AnyValue||(t>=1&&t<=maximum);};for(const auto& f:p.user_functions){if(!valid(f.type)||(f.owner&&(f.owner<6||!valid(f.owner)))||f.access<0||f.access>2)throw std::runtime_error("Invalid object function metadata");for(int t:f.types)if(!valid(t))throw std::runtime_error("Invalid parameter type");}
        for(size_t i=0;i<p.object_types.size();++i){const auto& t=p.object_types[i];if((t.base&&(t.base<6||!valid(t.base)))||t.constructor< -1||(t.constructor>=0&&(size_t)t.constructor>=p.user_functions.size()))throw std::runtime_error("Invalid class metadata");int current=(int)i+6;for(size_t depth=0;current;depth++){if(depth>p.object_types.size()||current<6||!valid(current))throw std::runtime_error("Cyclic class metadata");current=p.object_types[current-6].base;}for(const auto& f:t.fields)if(!valid(f.type)||f.owner<6||!valid(f.owner)||f.access<0||f.access>2)throw std::runtime_error("Invalid field metadata");for(const auto& m:t.methods)if(m.second<0||(size_t)m.second>=p.user_functions.size())throw std::runtime_error("Invalid method metadata");}
        for(const auto& e:p.expressions)if((e.kind==NewObject||e.kind==SelfValue||e.kind==BaseValue||e.kind==IsAValue)&&(e.aux<6||!valid(e.aux)))throw std::runtime_error("Invalid object expression type");
    }
    n=r.count(12);for(size_t i=0;i<n;++i){Program::UnwindEntry u={r.u32(),r.u32(),r.u32()};if(u.begin>=u.end||u.end>p.code.size()||u.info+12>p.code.size())throw std::runtime_error("Invalid unwind table");p.unwind.push_back(u);}
    p.definitions=r.text();p.initial_graph=r.text();p.entry_function=r.text();size_t definitions=r.count(8);for(size_t j=0;j<definitions;++j){std::string name=r.text();p.definition_sources[name]=r.text();}n=r.count(16);for(size_t i=0;i<n;++i){SourceModule m;m.prefix=r.text();m.path=r.text();size_t count=r.count(8);for(size_t j=0;j<count;++j){std::string alias=r.text();m.imports[alias]=r.text();}count=r.count(4);for(size_t j=0;j<count;++j)m.exports.push_back(r.text());p.modules.push_back(m);}
    if(p.object_types.size()<3||p.object_types[0].name!="List"||p.object_types[1].name!="Map"||p.object_types[2].name!="Error")throw std::runtime_error("Invalid builtin types");
    p.ir.labels=(int)r.u32();p.ir.entry=(int)r.u32();p.ir.functions=r.ints();n=r.count(20);for(size_t i=0;i<n;++i){int op=(int)r.u32(),a=(int)r.u32(),b=(int)r.u32(),c=(int)r.u32();bool flag=r.u32()!=0;if(op<0||op>(int)IROp::Decode)throw std::runtime_error("Invalid IR operation");p.ir.instructions.emplace_back((IROp)op,a,b,c,flag);}if(p.ir.functions.size()!=p.user_functions.size()||p.ir.labels<=0||p.ir.labels>10000000)throw std::runtime_error("Invalid IR header");
    if(!r.done())throw std::runtime_error("Trailing native payload data");
    for(const Expr& e:p.expressions){check_ids(e.children,p.expressions.size());if(e.kind==UserCall&&(e.aux<0||(size_t)e.aux>=p.user_functions.size()))throw std::runtime_error("Invalid user function reference");}
    for(const Statement& s:p.statements){check_ids(s.expressions,p.expressions.size());check_ids(s.children,p.statements.size());}
    check_ids(p.roots,p.statements.size());return p;
}
}
