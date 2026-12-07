// Object-graph snapshots for dynamic compilation. Opaque native/Python resources
// deliberately have no serializer; exporting one is an ordinary language Error.
struct GraphWriter {
    State& state;Json objects=Json::array();std::map<const N_Object*,size_t> ids;
    explicit GraphWriter(State& s):state(s){}
    Json value(const N_Value& v){
        if(v.external)throw std::runtime_error("Capture contains an external native handle; recreate the resource in the exported program");
        if(v.type<6||v.type==N_LONG)return Json{{"type",v.type},{"value",v.type==N_LONG?Json(std::to_string(v.l)):plain_json(state,v)},{"dynamic",v.dynamic}};
        if(!v.object)return Json{{"type",state.program.object_types.at(v.type-6).name},{"null",true}};
        if(v.object->resource||(v.type>=ArtifactType&&v.type<=NativeType))throw std::runtime_error("Capture contains a non-serializable external resource: "+v.object->definition().name);
        auto known=ids.find(v.object.get());size_t id;if(known!=ids.end())id=known->second;else{
            id=objects.size();ids[v.object.get()]=id;objects.push_back(nullptr);Json node={{"type",v.object->definition().name},{"text",v.object->text},{"origin",v.object->origin},{"names",v.object->names},{"fields",Json::array()}};
            for(const auto& field:v.object->fields)node["fields"].push_back(value(field));objects[id]=node;
        }return Json{{"ref",id},{"type",state.program.object_types.at(v.type-6).name},{"dynamic",v.dynamic}};
    }
};
static void restore_state(State& s,const std::string* override_graph=NULL){
    const std::string& source=override_graph?*override_graph:s.program.initial_graph;if(source.empty())return;Json graph=Json::parse(source);std::map<std::string,int> types;for(size_t i=0;i<s.program.object_types.size();++i)types[s.program.object_types[i].name]=(int)i+6;
    auto type=[&](const Json& name){auto found=types.find(name.get<std::string>());if(found==types.end())throw std::runtime_error("Captured type is unavailable: "+name.get<std::string>());return found->second;};
    std::vector<N_Value> objects;for(const auto& node:graph["objects"]){N_Value v=s.heap.make(type(node["type"]));v.object->text=node.value("text","");v.object->origin=node.value("origin","");v.object->names=node.value("names",std::vector<std::string>{});objects.push_back(v);}
    std::function<N_Value(const Json&)> read=[&](const Json& j){N_Value v;if(j.contains("ref")){v=objects.at(j["ref"].get<size_t>());v.type=type(j["type"]);}else if(j.value("null",false))v=N_Value(type(j["type"]));else{int t=j["type"].get<int>();v=t==0?N_Value(0):t==N_LONG?N_Value::long_integer(std::stoll(j["value"].get<std::string>())):json_value(s,j["value"]);if(t&&t!=N_LONG)v=v.convert(t);}v.dynamic=j.value("dynamic",false);return v;};
    for(size_t i=0;i<objects.size();++i){auto& f=objects[i].object->fields;f.clear();for(const auto& field:graph["objects"][i]["fields"])f.push_back(read(field));}
    for(auto it=graph["roots"].begin();it!=graph["roots"].end();++it){N_Value v=read(it.value());s.Create_var(it.key(),v.type,0,{});s.GetVar(it.key(),0,{})=v;s.frozen_bindings.insert(it.key());}
}
static N_Value compile_value(State& s,const Expr& e,size_t base){
    const auto unit=s.values.at(base).value;if(unit.type!=CodeType||!unit.object)throw std::runtime_error("Compile requires Code");
    Json request={{"kind",e.text},{"source",unit.object->text},{"origin",unit.object->origin},{"target",64},{"entry","Main"},{"output",""},{"libraries",Json::array()}};
    auto defs=s.program.definition_sources.find(unit.object->origin);request["definitions"]=defs==s.program.definition_sources.end()?s.program.definitions:defs->second;
    GraphWriter graph(s);Json roots=Json::object();std::istringstream keys(e.space);std::string option;size_t i=1;
    while(std::getline(keys,option)){const N_Value& value=s.values.at(base+i++).value;if(option.find("capture:")==0)roots[option.substr(8)]=graph.value(value);else request[option]=plain_json(s,value);}
    if(request["output"].get<std::string>().empty())throw std::runtime_error("Compile requires Output");request["output"]=std::filesystem::absolute(std::filesystem::u8path(request["output"].get<std::string>())).u8string();request["graph"]={{"roots",roots},{"objects",graph.objects}};
    if(defs!=s.program.definition_sources.end()&&unit.object->origin!=s.program.modules.front().path){const std::string prefix=unit.object->origin+"::";std::function<void(Json&)> remap=[&](Json& j){if(j.is_object()){for(auto it=j.begin();it!=j.end();++it){if((it.key()=="type"||it.key()=="text")&&it.value().is_string()){std::string text=it.value().get<std::string>();if(text.find(prefix)==0)it.value()=text.substr(prefix.size());}else remap(it.value());}}else if(j.is_array())for(auto& value:j)remap(value);};remap(request["graph"]);}
    std::set<std::string> libraries;for(const auto& f:functions){auto owner=FunctionOwner(f.first);if(!owner.empty()&&owner!="threads")libraries.insert(owner);}for(const auto& name:libraries)request["libraries"].push_back(name);
    std::string directory=std::filesystem::temp_directory_path().u8string()+"/verysh-build-"+std::to_string(GetCurrentProcessId())+"-"+std::to_string(GetTickCount64())+"-"+std::to_string(GetCurrentThreadId());std::filesystem::create_directory(directory);
    struct Clean {std::string path;~Clean(){std::error_code e;std::filesystem::remove(path+"/request.json",e);std::filesystem::remove(path+"/response.json",e);std::filesystem::remove(path,e);}} clean={directory};
    {std::ofstream out(std::filesystem::u8path(directory+"/request.json"));out<<request.dump();}
    char configured[32768];DWORD n=GetEnvironmentVariableA("VERYSH_COMPILER",configured,sizeof(configured));std::string compiler=n&&n<sizeof(configured)?std::string(configured,n):support_path("vwtcc.exe");
    std::string command="\""+compiler+"\" --build-request \""+directory+"/request.json\" \""+directory+"/response.json\"";
    STARTUPINFOA si={};si.cb=sizeof(si);si.dwFlags=STARTF_USESHOWWINDOW;si.wShowWindow=SW_HIDE;PROCESS_INFORMATION pi={};std::vector<char> text(command.begin(),command.end());text.push_back(0);
    if(!CreateProcessA(NULL,text.data(),NULL,NULL,FALSE,CREATE_NO_WINDOW,NULL,NULL,&si,&pi))throw std::runtime_error("Cannot start compiler service; configure VERYSH_COMPILER");CloseHandle(pi.hThread);WaitForSingleObject(pi.hProcess,INFINITE);CloseHandle(pi.hProcess);
    std::ifstream in(std::filesystem::u8path(directory+"/response.json"));Json result;if(!(in>>result))throw std::runtime_error("Compiler service returned no result");if(!result.value("ok",false))throw std::runtime_error(result.value("error","Compilation failed"));
    N_Value artifact=s.heap.make(ArtifactType);artifact.object->text=result["path"].get<std::string>();artifact.object->origin=e.text;return artifact;
}
