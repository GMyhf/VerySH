// Native runtime bridge. Included after State and the core helpers.
using Json=nlohmann::json;
static Json plain_json(State& s,const N_Value& v,int depth=0){
    if(depth>64)throw std::runtime_error("Bridge value exceeds nesting limit");
    if(v.type==0)return nullptr;if(v.type==N_STRING)return v.s;if(v.type==N_BOOL)return v.b;if(v.type==N_INT)return v.i;if(v.type==N_LONG)return v.l;if(v.type==N_DOUBLE)return v.d;if(v.type==N_CHAR)return (int)v.c;
    if(!v.object)return nullptr;
    if(v.type==NativeType)return Json{{"$native",std::stoll(v.object->text)}};
    if(v.type==PythonType)return Json{{"$object",std::stoll(v.object->text)}};
    if(v.type==FuncType){for(size_t i=0;i<s.callbacks.size();++i)if(s.callbacks[i].object==v.object)return Json{{"$function",i}};s.callbacks.push_back(v);return Json{{"$function",s.callbacks.size()-1}};}
    if(v.type==ListType){Json a=Json::array();for(const auto& x:v.object->fields)a.push_back(plain_json(s,x,depth+1));return a;}
    if(v.type==MapType){Json a=Json::object();for(size_t i=0;i<v.object->fields.size();i+=2)a[v.object->fields[i].s]=plain_json(s,v.object->fields[i+1],depth+1);return a;}
    throw std::runtime_error("This value cannot be passed through a JSON library binding");
}
static N_Value json_value(State& s,const Json& j){
    if(j.is_null())return N_Value(0);if(j.is_boolean())return N_Value::boolean(j.get<bool>());if(j.is_string())return N_Value::string(j.get<std::string>());
    if(j.is_number_integer()){long long n=j.get<long long>();return n<INT_MIN||n>INT_MAX?N_Value::long_integer(n):N_Value::integer((int)n);}if(j.is_number())return N_Value::real(j.get<double>());
    if(j.is_object()&&j.contains("$object")){N_Value v=s.heap.make(PythonType);v.object->text=std::to_string(j["$object"].get<long long>());v.object->origin=j.value("class","");v.object->resource=s.python;return v;}
    if(j.is_object()&&j.contains("$function")&&s.incoming_host.abi==2){N_Value v=s.heap.make(FuncType);v.object->text=std::to_string(j["$function"].get<uint64_t>());v.object->origin="$host";v.object->resource=std::make_shared<VshHost>(s.incoming_host);return v;}
    N_Value v=s.heap.make(j.is_array()?ListType:MapType);if(j.is_array())for(const auto& x:j)v.object->fields.push_back(json_value(s,x));else for(auto i=j.begin();i!=j.end();++i){v.object->fields.push_back(N_Value::string(i.key()));v.object->fields.push_back(json_value(s,i.value()));}return v;
}
static std::string support_path(const std::string& file){char path[32768];GetModuleFileNameA(NULL,path,sizeof(path));std::filesystem::path p=std::filesystem::u8path(path).parent_path()/std::filesystem::u8path(file);if(std::filesystem::exists(p))return p.u8string();return std::string(VSH_ROOT_DIR)+"/"+file;}
static N_Value foreign_call(State& s,const Expr& e,size_t base){
    if(e.children.empty()||s.values.at(base).value.type!=N_STRING)throw std::runtime_error("Native requires an operation String followed by its arguments");
    Json args=Json::array();for(size_t i=1;i<e.children.size();++i)args.push_back(plain_json(s,s.values.at(base+i).value));
    if(e.space=="Cpp"){if(s.worker&&s.values.at(base).value.s=="graphics")throw std::runtime_error("Graphics belongs to the main thread");if(args.empty()||!args[0].is_string())throw std::runtime_error("Native Cpp requires a library and exported name");std::string function=args[0].get<std::string>();args.erase(args.begin());return cpp_call(s,s.values.at(base).value.s,function,args);}
    if(e.space=="Python"){
        if(!s.python){char python[32768];DWORD n=GetEnvironmentVariableA("VERYSH_PYTHON",python,sizeof(python));std::string bundled=support_path("python/python.exe");std::string interpreter=n&&n<sizeof(python)?std::string(python,n):std::filesystem::exists(std::filesystem::u8path(bundled))?bundled:"python.exe";s.python=std::make_shared<ProcessRpc>("\""+interpreter+"\" -u \""+support_path("interop/python_worker.py")+"\"");}
        return json_value(s,s.python->call(Json{{"op",s.values.at(base).value.s},{"args",args}}));
    }
    throw std::runtime_error("Unknown Native backend: "+e.space);
}
