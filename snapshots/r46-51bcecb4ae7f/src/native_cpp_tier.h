#pragma once
// Included inside native after runtime helpers. Native units are optional,
// signature/effect-guarded closed regions; unsupported code uses the same VM.
static nlohmann::json native_request(State& s,int entry){
    using J=nlohmann::json;const auto& p=s.program;
    const char* expr_names[]={"number","string","name","array","svar","text","cast","binary","not","random","native","call","new","member","method","self","base","null","isnull","isa","collection","function","lambda","valuecall","code","parsecode","compile","artifact","dynamic","foreign"};
    const char* stmt_names[]={"empty","block","declare","assign","eval","if_old","else_old","for","while_old","gap_old","break_old","exit","seq","if","return","while","scope","break","continue","try","throw","each"};
    J j={{"abi",VeryShKernelAbi},{"entry",entry},{"expr",J::array()},{"stmt",J::array()},{"functions",J::array()},{"objects",J::array()},{"natives",J::object()},{"globals",J::object()}};
    for(size_t i=0;i<p.expressions.size();++i){const auto& e=p.expressions[i];J node={{"k",expr_names[e.kind]},{"a",e.aux},{"t",e.text},{"s",e.space},{"c",e.children}};
        if(e.kind==Number){const auto& value=s.literals[i];node["type"]=value.type;node["value"]=value.type==N_LONG?J(value.l):value.type==N_INT?J(value.i):J(value.d);}j["expr"].push_back(std::move(node));}
    for(size_t id=0;id<p.statements.size();++id){const auto& st=p.statements[id];j["stmt"].push_back({{"k",stmt_names[st.kind]},{"name",st.name},{"type",st.type},{"e",st.expressions},{"c",st.children},{"bindings",st.bindings}});
        std::function<void(int)> own=[&](int expression){j["owners"][std::to_string(expression)]=(int)id;for(int c:p.expressions[expression].children)own(c);};for(int e:st.expressions)own(e);}
    for(const auto& f:p.user_functions)j["functions"].push_back({{"name",f.name},{"type",f.type},{"body",f.body},{"names",f.names},{"types",f.types},{"owner",f.owner},{"access",f.access},{"captures",f.captures},{"constructor",f.constructor}});
    for(const auto& t:p.object_types){J fields=J::array();for(const auto& f:t.fields)fields.push_back({{"name",f.name},{"type",f.type},{"owner",f.owner},{"access",f.access}});j["objects"].push_back({{"name",t.name},{"class",t.is_class},{"base",t.base},{"constructor",t.constructor},{"methods",t.methods},{"fields",fields}});}
    for(const auto& f:functions)j["natives"][f.first]={{"type",f.second.result_type},{"params",*f.second.parameters},{"effects",function_effects.count(f.first)?function_effects.at(f.first):0}};
    // Read types, never current values or the ambient environment, into build inputs.
    std::function<void(int)> globals=[&](int id){const auto& st=p.statements[id];if(st.kind==Declare&&!st.name.empty())j["globals"][st.name]=st.type;else if(st.kind==Sequence||st.kind==Choice||st.kind==Scope)for(int c:st.children)globals(c);};
    for(int root:p.roots)globals(root);j["globals"]["True"]=N_BOOL;j["globals"]["False"]=N_BOOL;j["globals"]["Compile"]=N_BOOL;
    for(const auto& constant:constants)j["constants"][constant.first]=constant.second;
    return j;
}
struct NativeUnit {
    HMODULE library=nullptr;VshKernelEntry entry=nullptr;VshKernelRelease release=nullptr;
    nlohmann::json info;unsigned long generation=0;std::string path,name,reason;bool cache_hit=false;double build_ms=0;size_t calls=0;
    ~NativeUnit(){
        if(library)vsh::close_library(library);
        const auto log=vsh::environment("VERYSH_NATIVE_STATS");if(!log.empty())try{std::ofstream out(std::filesystem::u8path(log),std::ios::app);out<<nlohmann::json{{"function",name},{"path",path},{"cache_hit",cache_hit},{"build_ms",build_ms},{"calls",calls},{"reason",reason},{"supported",info.value("supported",false)}}.dump()<<'\n';}catch(...){}
    }
};
#include "native_cpp_build.h"
static void native_prepare(State& s){
    const auto path=vsh::environment("VERYSH_NATIVE_DUMP");if(!path.empty()){std::ofstream out(std::filesystem::u8path(path));out<<native_request(s,-1).dump();}
#if defined(_WIN32) && defined(_WIN64)
    if(DebugRequested()||s.worker||s.repl||vsh::environment("VERYSH_NATIVE_CPP")=="0"||s.native_prepared_generation==function_generation)return;
    s.native_prepared_generation=function_generation;size_t count=0;
    for(size_t i=0;i<s.program.user_functions.size()&&count<8;++i){const auto& f=s.program.user_functions[i];
        if(f.names.empty()&&!f.owner&&f.captures.empty()&&(f.type<=5||f.type==N_LONG)){auto unit=native_build(s,(int)i);if(unit&&unit->info.value("supported",false))++count;}}
#endif
}
static std::pair<int,int> native_location(const State& s,const NativeUnit& unit,int node){
    int statement=node<0?-node-1:unit.info.value("owners",nlohmann::json::object()).value(std::to_string(node),-1);
    int line=statement>=0&&(size_t)statement<s.program.statements.size()?s.program.statements[statement].line:s.line;
    if(node>=0&&(size_t)node<s.program.debug_expressions.size()&&s.program.debug_expressions[node].line)line=s.program.debug_expressions[node].line;
    return {statement,line};
}
static bool try_native_cpp(State& s,int function,N_Value& result){
#if !defined(_WIN32) || !defined(_WIN64)
    return false;
#else
    if(DebugRequested()||s.worker||s.repl||!s.session||s.session->running()||vsh::environment("VERYSH_NATIVE_CPP")=="0")return false;
    if(std::this_thread::get_id()!=s.session->owner)return false;
    auto path=vsh::environment("VERYSH_NATIVE_UNIT");auto& cached=s.native_units[function];
    if(path.empty()){
        if(!cached||cached->generation!=function_generation)cached=native_build(s,function);
        if(!cached||!cached->info.value("supported",false)||!cached->entry)return false;
    }else if(!cached||cached->generation!=function_generation||cached->path!=path){
        auto unit=std::make_shared<NativeUnit>();unit->generation=function_generation;unit->path=path;
        try{std::ifstream in(std::filesystem::u8path(path+".json"));in>>unit->info;
            if(!unit->info.value("supported",false)||unit->info.value("entry",-1)!=function)return false;
            unit->library=vsh::open_library(path+".dll");if(!unit->library)return false;
            unit->entry=reinterpret_cast<VshKernelEntry>(vsh::symbol(unit->library,"vsh_kernel_entry"));unit->release=reinterpret_cast<VshKernelRelease>(vsh::symbol(unit->library,"vsh_kernel_release"));
            if(!unit->entry||!unit->release)return false;cached=unit;
        }catch(const std::exception&){return false;}
    }
    auto unit=cached;std::vector<VshKernelPrimitive> bound;
    for(const auto& symbol:unit->info["natives"]){
        const std::string name=symbol["name"];auto found=functions.find(name);
        if(found==functions.end()||found->second.result_type!=symbol["type"].get<int>()||*found->second.parameters!=symbol["params"].get<std::vector<int>>()||function_effects[name]!=symbol["effects"].get<unsigned>())return false;
        bound.push_back(found->second.function);
    }
    std::vector<N_Value> constants_storage;std::vector<VshKernelValue> globals;
    constants_storage.reserve(unit->info["globals"].size());
    for(const auto& global:unit->info["globals"]){
        std::string name=global["name"],kind=global["kind"];N_Value* value=nullptr;
        try{if(kind!="constant")value=s.ResolveVar(name,0,{},true);}catch(...){return false;}
        if(!value){auto found=constants.find(name);if(found==constants.end())return false;constants_storage.push_back(N_Value::integer(found->second));value=&constants_storage.back();}
        if(value->type!=global["type"].get<int>()||value->dynamic||value->external)return false;
        VshKernelValue slot;slot.type=value->type;
        if(value->type==N_STRING){slot.data=value->s.data();slot.size=value->s.size();}
        else if(value->type==N_DOUBLE)slot.real=value->d;
        else slot.integer=value->type==N_LONG?value->l:value->type==N_BOOL?value->b:value->type==N_CHAR?value->c:value->i;
        globals.push_back(slot);
    }
    VshKernelContext context;context.msvc=_MSC_VER;context.stl=(unsigned)(sizeof(std::string)|(_ITERATOR_DEBUG_LEVEL<<16));context.functions=bound.data();context.function_count=bound.size();context.globals=globals.data();context.global_count=globals.size();context.caller_depth=(int)s.users.size();context.host=&s;
    context.cancelled=[](void* pointer)->int{try{cancel_check(*static_cast<State*>(pointer));return 0;}catch(...){return 1;}};
    VshKernelResult output;int status=unit->entry(&context,&output);if(status<0)return false;++unit->calls;
    struct Release{VshKernelRelease fn;VshKernelResult& value;~Release(){fn(&value);}}release{unit->release,output};
    s.heap.advance_identity((size_t)output.logical_objects);RecordNativeGC((size_t)output.logical_objects,(size_t)output.aux_objects,(size_t)output.collections,(size_t)output.scanned,(size_t)output.reclaimed,output.gc_nanoseconds/1000000.0);
    if(!status){
        std::string message=output.error?std::string(output.error,output.error_size):"Native allocation failed";
        N_Value fault=make_error(s,message);std::string tail=fault.object->fields[3].s,trace;
        for(int i=0;i<output.frame_count;++i){const auto& frame=output.frames[i];auto location=native_location(s,*unit,frame.node);std::string file=location.first>=0&&(size_t)location.first<s.program.locations.size()?s.program.locations[location.first]:s.program.origin;
            std::string name=frame.function>=0&&(size_t)frame.function<s.program.user_functions.size()?s.program.user_functions[frame.function].name:"<native>";trace+="  at "+name+" ("+file+":"+std::to_string(location.second)+")\n";}
        auto location=native_location(s,*unit,output.node);s.statement_id=location.first;s.line=location.second;s.debug_expression=output.node>=0?output.node:-1;
        fault.object->fields[1]=N_Value::string(location.first>=0&&(size_t)location.first<s.program.locations.size()?s.program.locations[location.first]:s.program.origin);fault.object->fields[2]=N_Value::integer(location.second);fault.object->fields[3]=N_Value::string(trace+tail);
        s.fault=fault;s.error=message+"\n"+trace+tail;throw std::runtime_error(message);
    }
    const auto& value=output.value;if(value.type!=s.program.user_functions.at(function).type)throw std::runtime_error("Native result signature mismatch");
    result=N_Value(value.type);if(value.type==N_STRING)result.s.assign(value.data,value.size);else if(value.type==N_DOUBLE)result.d=value.real;else if(value.type==N_LONG)result.l=value.integer;else if(value.type==N_BOOL)result.b=value.integer!=0;else if(value.type==N_CHAR)result.c=(signed char)value.integer;else result.i=(int)value.integer;
    return true;
#endif
}
