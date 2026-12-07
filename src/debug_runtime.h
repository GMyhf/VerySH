#pragma once
// Included after State, inside native. Debug transport never uses program stdin.
using DebugJson=nlohmann::json;
struct SourceDebugger {
    std::filesystem::path directory;
    unsigned command=1;bool stepping=true,paused=false;unsigned long long epoch=0;
    std::thread::id owner=std::this_thread::get_id();
    std::chrono::steady_clock::time_point checked{};
    DebugJson breakpoints=DebugJson::array();
    std::vector<std::shared_ptr<N_Object>> objects;
    SourceDebugger(){auto path=vsh::environment("VERYSH_DEBUG_DIR");if(!path.empty()){directory=std::filesystem::u8path(path);vsh::environment("VERYSH_DEBUG_DIR",static_cast<const std::string*>(nullptr));}}
    bool enabled(const State& s)const{return !directory.empty()&&!s.worker&&std::this_thread::get_id()==owner;}
    static std::string canonical(std::string s){for(char& c:s){if(c=='\\')c='/';else if((unsigned char)c<128)c=(char)std::tolower((unsigned char)c);}return s;}
    void emit(DebugJson event){event["epoch"]=epoch;std::ofstream out(directory/"events.jsonl",std::ios::binary|std::ios::app);out<<event.dump(-1,' ',false,DebugJson::error_handler_t::replace)<<'\n';out.flush();if(!out)std::exit(131);}
    DebugJson location(const State& s,const DebugSpan& span){auto it=s.program.debug_sources.find(span.file);return {{"file",span.file},{"start",span.start},{"end",span.end},{"line",span.line},{"source",it==s.program.debug_sources.end()?"":it->second}};}
    DebugSpan statement(const State& s,int id){return id>=0&&(size_t)id<s.program.debug_statements.size()?s.program.debug_statements[id]:DebugSpan{s.program.source,0,0,s.line};}
    std::string type(const N_Value& v){static const char* primitive[]={"Null","Bool","Char","Int","Double","String"};if(v.type>=0&&v.type<=5)return primitive[v.type];if(v.type==N_LONG)return "Long";if(v.object)return v.object->definition().name;return "Null";}
    DebugJson value(const N_Value& v){DebugJson out={{"type",type(v)}};
        if(v.type<=5||v.type==N_LONG){auto text=v.text();out["preview"]=text.substr(0,2048);out["truncated"]=text.size()>2048;return out;}
        if(!v.object){out["preview"]="Null";return out;}
        auto found=std::find(objects.begin(),objects.end(),v.object);size_t id=found-objects.begin();if(found==objects.end())objects.push_back(v.object);
        out["handle"]=id;out["count"]=v.object->fields.size();out["preview"]=type(v)+" #"+std::to_string(id)+" ("+std::to_string(v.object->fields.size())+")";return out;
    }
    DebugJson variables(const State& s,int low,int high){DebugJson out=DebugJson::array();const auto& scopes=s.DebugVariables();for(int level=high;level>=low;--level){if(level<0||(size_t)level>=scopes.size())continue;for(const auto& pair:scopes[level]){
        const auto& slot=pair.second;DebugJson row={{"name",pair.first},{"scope",level}};
        if(slot.alias)row["value"]=value(*slot.alias);else if(slot.values.size()==1)row["value"]=value(slot.values[0]);else{row["value"]={{"type","Array"},{"preview",std::to_string(slot.values.size())+" items"}};row["items"]=DebugJson::array();for(size_t i=0;i<std::min(size_t(100),slot.values.size());++i)row["items"].push_back(value(slot.values[i]));}
        out.push_back(row);if(out.size()>=500)return out;
    }}return out;}
    DebugJson snapshot(State& s,const DebugSpan& where,const std::string& reason,const std::string& error){
        objects.clear();DebugJson frames=DebugJson::array();int high=s.get_num();DebugSpan at=where;
        for(int i=(int)s.users.size();i>=0;--i){int low=i?s.users[i-1].level+1:0;std::string name=i?s.program.user_functions.at(s.users[i-1].function).name:"<main>";
            DebugJson frame={{"name",name},{"location",location(s,at)},{"variables",variables(s,low,high)}};
            if(i&&s.users[i-1].receiver.object)frame["variables"].push_back({{"name","Self"},{"scope",low},{"value",value(s.users[i-1].receiver)}});
            frames.push_back(frame);if(i){at=statement(s,s.users[i-1].statement);high=s.users[i-1].level;}
        }
        return {{"event","paused"},{"reason",reason},{"error",error},{"location",location(s,where)},{"frames",frames},{"globals",variables(s,0,0)}};
    }
    void commands(State& s){
        for(;;){auto file=directory/(std::to_string(command)+".json");std::ifstream input(file,std::ios::binary);if(!input)return;DebugJson message;
            try{input>>message;}catch(...){return;}input.close();std::error_code ec;std::filesystem::remove(file,ec);++command;
            const auto op=message.value("op","");
            if(op=="breakpoints"&&message["points"].is_array())breakpoints=message["points"];
            else if(op=="pause")stepping=true;
            else if((op=="continue"||op=="step")&&paused){stepping=op=="step";paused=false;emit({{"event","running"}});objects.clear();}
            else if(op=="stop")std::exit(130);
            else if(op=="inspect"&&paused&&message.value("epoch",0ull)==epoch){size_t handle=message.value("handle",size_t(-1)),offset=message.value("offset",size_t(0));DebugJson rows=DebugJson::array();size_t total=0;
                if(handle<objects.size()){auto object=objects[handle];const auto& definition=object->definition();for(size_t i=0;i<object->fields.size()&&rows.size()<100;++i){if(ContainerKind(object->definition())==MapType&&object->fields[i].type==0)continue;if(total++<offset)continue;std::string name=!ContainerKind(definition)&&i<definition.fields.size()?definition.fields[i].name:std::to_string(i);if(ContainerKind(object->definition())==MapType)name=(i%2?"value ":"key ")+std::to_string(i/2);rows.push_back({{"name",name},{"value",value(object->fields[i])}});}if(ContainerKind(object->definition())==MapType)total=object->map_size*2;}
                emit({{"event","inspect"},{"request",message.value("request",0)},{"handle",handle},{"offset",offset},{"total",total},{"items",rows}});
            }
        }
    }
    void point(State& s,const DebugSpan& span,bool is_statement,const std::string& error=""){
        if(!enabled(s)||span.file.empty())return;
        if(!paused&&std::chrono::steady_clock::now()-checked>std::chrono::milliseconds(25)){commands(s);checked=std::chrono::steady_clock::now();}
        bool hit=false;for(const auto& b:breakpoints){if(canonical(b.value("file",""))!=canonical(span.file))continue;if(b.contains("start")){if(b.value("start",size_t(-1))==span.start&&b.value("end",size_t(-1))==span.end)hit=true;}else if(is_statement&&b.value("line",0)==span.line)hit=true;}
        if(error.empty()&&!hit&&!(stepping&&is_statement))return;
        ++epoch;paused=true;emit(snapshot(s,span,!error.empty()?"error":hit?"breakpoint":epoch==1?"entry":"step",error));
        while(paused){commands(s);if(paused)std::this_thread::sleep_for(std::chrono::milliseconds(10));}
    }
};
static SourceDebugger source_debugger;
static void debug_error(State& s,const std::string& message){
    DebugSpan span=source_debugger.statement(s,s.statement_id);if(s.debug_expression>=0&&(size_t)s.debug_expression<s.program.debug_expressions.size()&&!s.program.debug_expressions[s.debug_expression].file.empty())span=s.program.debug_expressions[s.debug_expression];
    source_debugger.point(s,span,false,message);
}
