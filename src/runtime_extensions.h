// Included in native.cpp after the core runtime helpers, inside namespace native.
static N_Value copy_value(const N_Value& v){N_Value copy=v.type>=6&&v.type!=N_LONG?v.convert(v.type):v;copy.dynamic=v.dynamic;return copy;}
static void map_refresh(N_Object& object){
    if(object.map_fields==object.fields.size()&&(object.fields.empty()||object.map_index))return;
    object.map_index=std::make_unique<std::unordered_map<std::string,size_t>>();object.map_index->reserve(object.fields.size()/2);object.map_size=0;object.map_deleted=0;
    for(size_t i=0;i<object.fields.size();i+=2){if(object.fields[i].type==0){++object.map_deleted;continue;}object.map_index->emplace(object.fields[i].s,i);++object.map_size;}
    object.map_fields=object.fields.size();
}
static size_t map_position(N_Object& object,const std::string& name){
    map_refresh(object);if(!object.map_index)return 0;
    auto found=object.map_index->find(name);return found==object.map_index->end()?object.fields.size():found->second;
}
static void map_inserted(N_Object& object,size_t at){
    if(!object.map_index)object.map_index=std::make_unique<std::unordered_map<std::string,size_t>>();
    object.map_index->emplace(object.fields[at].s,at);object.map_fields=object.fields.size();++object.map_size;
}
static void map_compact(N_Object& object){
    std::vector<N_Value> fields;fields.reserve(object.map_size*2);
    for(size_t i=0;i<object.fields.size();i+=2)if(object.fields[i].type!=0){fields.push_back(std::move(object.fields[i]));fields.push_back(std::move(object.fields[i+1]));}
    object.fields.swap(fields);object.map_fields=0;object.map_deleted=0;object.map_index.reset();
}
static int value_operation(State& s,int id,int){
    const Expr& e=s.expr(id);size_t base=s.frame().base;N_Value result;
    if(e.kind==CompileValue){result=compile_value(s,e,base);}
    else if(e.kind==LoadArtifactValue){result=load_artifact(s,s.values.at(base).value);}
    else if(e.kind==DynamicCall){result=dynamic_call(s,e,base);}
    else if(e.kind==ForeignCall){result=foreign_call(s,e,base);}
    else if(e.kind==FunctionValue||e.kind==LambdaValue){result=s.heap.make(FuncType);result.object->text=e.text;for(size_t i=0;i<e.children.size();++i)result.object->fields.push_back(copy_value(s.values.at(base+i).value));}
    else if(e.kind==ValueCall){
        const N_Value closure=s.values.at(base).value;if(closure.type!=FuncType||!closure.object)throw std::runtime_error("Call Value requires a non-null Func");
        if(closure.object->resource){result=external_function(s,closure,e,base);s.finish(ResultValue(std::move(result)));return 1;}
        int index=-1;for(size_t i=0;i<s.program.user_functions.size();++i)if(s.program.user_functions[i].name==closure.object->text)index=(int)i;
        if(index<0)throw std::runtime_error("Function is no longer available: "+closure.object->text);
        std::vector<N_Value> args;for(size_t i=1;i<e.children.size();++i)args.push_back(std::move(s.values.at(base+i).value));
        result=call_generated(s,index,std::move(args),N_Value(),&closure.object->fields);
    }
    else if(e.kind==CodeValue){result=s.heap.make(CodeType);result.object->text=e.text;result.object->origin=e.space;}
    else if(e.kind==ParseCodeValue){const N_Value& source=s.values.at(base).value;const N_Value& origin=s.values.at(base+1).value;if(source.type!=N_STRING||origin.type!=N_STRING)throw std::runtime_error("ParseCode requires two Strings");result=s.heap.make(CodeType);result.object->text=source.s;result.object->origin=origin.s;}
    else throw std::runtime_error("Unsupported dynamic value operation");
    s.finish(ResultValue(std::move(result)));return 1;
}
static std::string source_file(State& s,int statement){return statement>=0&&(size_t)statement<s.program.locations.size()?s.program.locations[statement]:s.program.source;}
static N_Value make_error(State& s,const std::string& message){
    N_Value result=s.heap.make(ErrorType);auto& f=result.object->fields;
    f[0]=N_Value::string(message);f[1]=N_Value::string(source_file(s,s.statement_id));f[2]=N_Value::integer(s.line);
    std::string trace;int statement=s.statement_id,line=s.line;
    for(int i=(int)s.users.size();i>=0;--i){std::string name="<main>";if(i&&s.users[i-1].function>=0){name=s.program.user_functions.at(s.users[i-1].function).name;size_t at=name.rfind("::");if(at!=std::string::npos)name=name.substr(at+2);}
        trace+="  at "+name+" ("+source_file(s,statement)+":"+std::to_string(line)+")\n";
        if(i){statement=s.users[i-1].statement;line=s.users[i-1].line;}}
    f[3]=N_Value::string(trace);return result;
}
static void set_error(State& s,const N_Value& fault){if(s.error.empty())debug_error(s,fault.object->fields[0].s);s.fault=fault;s.error=fault.object->fields[0].s+"\n"+fault.object->fields[3].s;}
static void capture_error(State& s,const std::string& message){if(!s.error.empty())return;try{set_error(s,make_error(s,message));}catch(...){s.error=message;}}
static int collection_operation(State& s,int id,int){
    const Expr& e=s.expr(id);size_t base=s.frame().base;auto value=[&](int i)->const N_Value&{return s.values.at(base+i).value;};N_Value result;
    if(e.aux==MakeError){result=make_error(s,value(0).s);s.finish(ResultValue(std::move(result)));return 1;}
    if(e.aux==MakeList||e.aux==MakeMap){
        if(e.children.size()>(e.aux==MakeList?1000000u:2000000u))throw std::runtime_error("Container exceeds its item limit");
        result=s.make_object(e.aux==MakeList?ListType:MapType,id);
        if(e.aux==MakeList){for(size_t i=0;i<e.children.size();++i)result.object->fields.push_back(copy_value(value((int)i)));}
        else for(size_t i=0;i<e.children.size();i+=2){if(value((int)i).type!=N_STRING)throw std::runtime_error("Map key must be String");auto& fields=result.object->fields;size_t at=map_position(*result.object,value((int)i).s);if(at==fields.size()){fields.push_back(value((int)i));fields.push_back(copy_value(value((int)i+1)));map_inserted(*result.object,at);}else fields[at+1]=copy_value(value((int)i+1));}
        s.heap.charge(result.object->fields.capacity()*sizeof(N_Value)+(e.aux==MakeMap?result.object->map_size*64:0));
        s.finish(ResultValue(std::move(result)));return 1;
    }
    const N_Value receiver=value(0);bool list=e.aux>=ListGet&&e.aux<=ListSize;
    if(!receiver.object||ContainerKind(receiver)!=(list?ListType:MapType))throw std::runtime_error(list?"List operation requires a non-null List":"Map operation requires a non-null Map");
    auto& fields=receiver.object->fields;
    if(!list&&e.children.size()>1&&value(1).type!=N_STRING)throw std::runtime_error("Map key must be String");
    if(e.aux==ListSize||e.aux==MapSize){if(!list)map_refresh(*receiver.object);result=N_Value::integer((int)(list?fields.size():receiver.object->map_size));}
    else if(e.aux==ListPush){if(fields.size()>=1000000)throw std::runtime_error("List exceeds one million items");auto old=fields.capacity();CheckContainerWrite(*receiver.object,value(1));fields.push_back(copy_value(value(1)));s.heap.charge((fields.capacity()-old)*sizeof(N_Value));result=N_Value::integer((int)fields.size());}
    else if(e.aux==ListPop){if(fields.empty())throw std::runtime_error("ListPop on an empty List");result=copy_value(fields.back());fields.pop_back();}
    else if(list){double n=value(1).number();if(!(n>=0&&n<fields.size())||n!=(size_t)n)throw std::runtime_error("List index out of range or not an integer");size_t at=(size_t)n;
        if(e.aux==ListGet)result=copy_value(fields[at]);else{CheckContainerWrite(*receiver.object,value(2));fields[at]=copy_value(value(2));result=N_Value::boolean(true);}}
    else{const std::string& name=value(1).s;size_t at=map_position(*receiver.object,name);bool found=at<fields.size();
        if(e.aux==MapHas)result=N_Value::boolean(found);
        else if(e.aux==MapGet){if(!found)throw std::runtime_error("Missing Map key: "+name);result=copy_value(fields[at+1]);}
        else if(e.aux==MapRemove){if(found){receiver.object->map_index->erase(name);fields[at]=N_Value(0);fields[at+1]=N_Value(0);--receiver.object->map_size;if(++receiver.object->map_deleted>=4096&&(receiver.object->map_deleted>=receiver.object->map_size*8||receiver.object->map_size==0))map_compact(*receiver.object);}result=N_Value::boolean(found);}
        else{CheckContainerWrite(*receiver.object,value(2));if(!found){if(fields.size()>=2000000)throw std::runtime_error("Map exceeds one million entries");auto old=fields.capacity();fields.push_back(value(1));fields.push_back(copy_value(value(2)));map_inserted(*receiver.object,at);s.heap.charge((fields.capacity()-old)*sizeof(N_Value)+64+value(1).s.size()*2);}else fields[at+1]=copy_value(value(2));result=N_Value::boolean(true);}}
    if(s.frame().expected==N_STRING&&result.type!=N_STRING)throw std::runtime_error("String value expected; use $ to stringify");
    s.finish(ResultValue(std::move(result)));return 1;
}
static int enter_try(State& s,int,int){CatchFrame f={s.users.size(),s.frames.size(),s.values.size(),s.loops.size(),s.each.size(),s.assignments.size(),s.assignment_pins.size(),s.get_num(),s.line,s.statement_id};s.catches.push_back(f);return 1;}
static int leave_try(State& s,int,int){s.catches.pop_back();return 1;}
static int catch_error(State& s,int id,int){
    CatchFrame f=s.catches.back();s.catches.pop_back();N_Value fault=s.fault;if(!fault.object)fault=make_error(s,s.error);
    while(s.users.size()>f.users){while(s.get_num()>s.users.back().level)s.leave();s.LeaveFunctionScope();s.users.pop_back();}
    while(s.get_num()>f.level)s.leave();s.frames.erase(s.frames.begin()+f.frames,s.frames.end());s.values.resize(f.values);s.loops.resize(f.loops);s.each.resize(f.each);s.assignments.resize(f.assignments);s.assignment_pins.resize(f.pins);
    s.line=f.line;s.statement_id=f.statement;s.error.clear();s.fault=N_Value();s.level_create(1,0);
    const std::string& name=s.program.statements.at(id).name;s.Create_var(name,ErrorType,s.get_num(),{});s.GetVar(name,s.get_num(),{})=fault;return 1;
}
static int raise_error(State& s,int,int){N_Value value=s.pop();if(value.type==N_STRING)set_error(s,make_error(s,value.s));else if(value.type==ErrorType&&value.object)set_error(s,value);else throw std::runtime_error("Throw requires String or Error");return 0;}
static int enter_each(State& s,int,int){N_Value value=s.pop();if(!value.object||(ContainerKind(value)!=ListType&&ContainerKind(value)!=MapType))throw std::runtime_error("ForEach requires a non-null List or Map");EachFrame f;f.map=ContainerKind(value)==MapType;auto& fields=value.object->fields;
    if(f.map){for(size_t i=0;i<fields.size();i+=2){if(fields[i].type==0)continue;f.keys.push_back(fields[i]);f.values.push_back(copy_value(fields[i+1]));}}
    else for(size_t i=0;i<fields.size();++i){f.keys.push_back(N_Value::integer((int)i));f.values.push_back(copy_value(fields[i]));}
    s.each.push_back(std::move(f));s.level_create(2,0);return 1;
}
static int next_each(State& s,int id,int){EachFrame& f=s.each.back();if(f.position==f.values.size())return 1;const auto& names=s.program.statements.at(id).bindings;
    for(size_t i=0;i<names.size();++i){N_Value v=names.size()==1?(f.map?f.keys[f.position]:f.values[f.position]):i==0?f.keys[f.position]:f.values[f.position];s.Create_var(names[i],v.type,s.get_num(),{});s.GetVar(names[i],s.get_num(),{})=copy_value(v);}++f.position;return 2;
}
static int leave_each(State& s,int,int){s.each.pop_back();s.leave();return 1;}
