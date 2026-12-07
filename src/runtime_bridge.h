// Native runtime bridge. Included after State and the core helpers.
using Json=nlohmann::json;
static Json plain_json(State& s,const N_Value& v,int depth=0){
    if(depth>64)throw std::runtime_error("Bridge value exceeds nesting limit");
    if(v.type==0)return nullptr;if(v.type==N_STRING)return v.s;if(v.type==N_BOOL)return v.b;if(v.type==N_INT)return v.i;if(v.type==N_LONG)return v.l;if(v.type==N_DOUBLE)return v.d;if(v.type==N_CHAR)return (int)v.c;
    if(!v.object)return nullptr;
    if(v.type==NativeType)return Json{{"$native",std::stoll(v.object->text)}};
    if(v.type==PythonType)return Json{{"$object",std::stoll(v.object->text)}};
    if(v.type==FuncType){for(size_t i=0;i<s.callbacks.size();++i)if(s.callbacks[i].object==v.object)return Json{{"$function",i}};s.callbacks.push_back(v);return Json{{"$function",s.callbacks.size()-1}};}
    if(ContainerKind(v)==ListType){Json a=Json::array();for(const auto& x:v.object->fields)a.push_back(plain_json(s,x,depth+1));return a;}
    if(ContainerKind(v)==MapType){Json a=Json::object();for(size_t i=0;i<v.object->fields.size();i+=2)if(v.object->fields[i].type!=0)a[v.object->fields[i].s]=plain_json(s,v.object->fields[i+1],depth+1);return a;}
    throw std::runtime_error("This value cannot be passed through a JSON library binding");
}
static Json python_json(State& s,const N_Value& v,int depth=0){
    if(depth>64)throw std::runtime_error("Python value exceeds nesting limit");
    if(ContainerKind(v)==ListType&&v.object){Json out=Json::array();for(const auto& item:v.object->fields)out.push_back(python_json(s,item,depth+1));return out;}
    if(ContainerKind(v)==MapType&&v.object){Json out=Json::object();bool tagged=false;for(size_t i=0;i<v.object->fields.size();i+=2){if(v.object->fields[i].type==0)continue;const auto& key=v.object->fields[i].s;tagged=tagged||key=="$object"||key=="$function"||key=="$vsh_map";out[key]=python_json(s,v.object->fields[i+1],depth+1);}if(tagged){Json pairs=Json::array();for(auto it=out.begin();it!=out.end();++it)pairs.push_back(Json::array({it.key(),it.value()}));return Json{{"$vsh_map",pairs}};}return out;}
    return plain_json(s,v,depth);
}
static N_Value json_value(State& s,const Json& j){
    if(j.is_null())return N_Value(0);if(j.is_boolean())return N_Value::boolean(j.get<bool>());if(j.is_string())return N_Value::string(j.get<std::string>());
    if(j.is_number_integer()){long long n=j.get<long long>();return n<INT_MIN||n>INT_MAX?N_Value::long_integer(n):N_Value::integer((int)n);}if(j.is_number())return N_Value::real(j.get<double>());
    if(j.is_object()&&j.size()==1&&j.contains("$vsh_map")){N_Value v=s.heap.make(MapType);for(const auto& pair:j["$vsh_map"]){v.object->fields.push_back(N_Value::string(pair.at(0).get<std::string>()));v.object->fields.push_back(json_value(s,pair.at(1)));}return v;}
    if(j.is_object()&&j.contains("$object")){N_Value v=s.heap.make(PythonType);v.object->text=std::to_string(j["$object"].get<long long>());v.object->origin=j.value("class","");v.object->resource=s.python;return v;}
    if(j.is_object()&&j.contains("$function")&&s.incoming_host.abi==2){N_Value v=s.heap.make(FuncType);v.object->text=std::to_string(j["$function"].get<uint64_t>());v.object->origin="$host";v.object->resource=std::make_shared<VshHost>(s.incoming_host);return v;}
    N_Value v=s.heap.make(j.is_array()?ListType:MapType);if(j.is_array())for(const auto& x:j)v.object->fields.push_back(json_value(s,x));else for(auto i=j.begin();i!=j.end();++i){v.object->fields.push_back(N_Value::string(i.key()));v.object->fields.push_back(json_value(s,i.value()));}return v;
}
static std::string support_path(const std::string& file){auto base=std::filesystem::u8path(vsh::executable()).parent_path();for(const auto& folder:{base,base.parent_path()}){auto p=folder/std::filesystem::u8path(file);if(std::filesystem::exists(p))return p.u8string();}return std::string(VSH_ROOT_DIR)+"/"+file;}
static N_Value foreign_call(State& s,const Expr& e,size_t base){
    if(e.children.empty()||s.values.at(base).value.type!=N_STRING)throw std::runtime_error("Native requires an operation String followed by its arguments");
    Json args=Json::array();for(size_t i=1;i<e.children.size();++i)args.push_back(e.space=="Python"?python_json(s,s.values.at(base+i).value):plain_json(s,s.values.at(base+i).value));
    if(e.space=="System"){
        const auto op=s.values.at(base).value.s;
        if(op=="platform")return N_Value::string(vsh::system_name());
        if(op=="architecture")return N_Value::string(vsh::architecture());
        if(args.empty()||!args[0].is_string())throw std::runtime_error("Environment name must be a String");
        auto name=args[0].get<std::string>();if(name.empty()||name.find_first_of("=\0",0,2)!=std::string::npos)throw std::runtime_error("Invalid environment variable name");
        if(op=="get_env"||op=="has_env"){bool exists=false;auto value=vsh::environment(name,&exists);return op=="has_env"?N_Value::boolean(exists):exists?N_Value::string(value):N_Value(0);}
        if(op=="set_env"||op=="unset_env"){
            bool remove=op=="unset_env";if(!remove&&(args.size()!=2||!args[1].is_string()))throw std::runtime_error("SetEnv requires a String value");auto value=remove?std::string():args[1].get<std::string>();vsh::environment(name,remove?nullptr:&value);
            if(s.python)s.python->call(Json{{"op","environment"},{"args",Json::array({name,remove?Json(nullptr):args[1]})}});
            return N_Value::boolean(true);
        }
        throw std::runtime_error("Unknown System operation: "+op);
    }
    if(e.space=="Cpp"){if(s.worker&&s.values.at(base).value.s=="graphics")throw std::runtime_error("Graphics belongs to the main thread");if(args.empty()||!args[0].is_string())throw std::runtime_error("Native Cpp requires a library and exported name");std::string function=args[0].get<std::string>();args.erase(args.begin());return cpp_call(s,s.values.at(base).value.s,function,args);}
    if(e.space=="Python"){
        if(!s.python){std::string interpreter=vsh::environment("VERYSH_PYTHON");
#ifdef _WIN32
            std::string bundled=support_path("python/python.exe"),fallback="python.exe";
#else
            std::string bundled=support_path("python/bin/python3"),fallback="python3";
#endif
            if(interpreter.empty())interpreter=std::filesystem::exists(std::filesystem::u8path(bundled))?bundled:fallback;
            s.python=std::make_shared<ProcessRpc>(std::vector<std::string>{interpreter,"-u",support_path("interop/python_worker.py")});}
        return json_value(s,s.python->call(Json{{"op",s.values.at(base).value.s},{"args",args}}));
    }
    throw std::runtime_error("Unknown Native backend: "+e.space);
}
