#pragma once
// Internal typed loop tier. Included inside native after the shared runtime
// helpers. No source grammar, public IR, artifact or object ABI is changed.

struct NumericLoopPlan {
    struct Unsupported {};
    enum Op {Add,Sub,Mul,Div,Mod,BitAnd,BitOr,BitXor,Greater,GreaterEqual,Less,LessEqual,Equal,NotEqual,And,Or,Store,Move,Jump,JumpFalse,MapRead,MapWrite,MapHasKey,MapErase,Mark};
    struct Instruction {Op op;int out=0,a=0,b=0,c=0;};
    struct Register {int type=N_INT;double initial=0,min=INT_MIN,max=INT_MAX;bool constant=false;};
    struct Binding {int expression,reg,type;};
    struct MapBinding {int expression,type=N_INT;bool reads=false;};
    struct KeyPart {std::string text;int reg=-1,expression=-1;};
    using Key=std::vector<KeyPart>;
    std::vector<Register> registers;
    std::vector<Instruction> instructions;
    std::vector<Binding> bindings;
    std::vector<MapBinding> maps;
    std::vector<Key> keys;
    std::map<std::string,int> compiling_bindings;
    std::map<std::string,int> compiling_maps;
    std::map<int,int> constant_guards;
    unsigned long generation=function_generation;
    bool usable=false,is_for=false;int original_start=0,original_end=0,original_step=0;
    int control=-1,finish=-1,step=-1,induction=-1,loop_label=0,continue_label=0,exit_label=0;
    int statement=0;size_t native_runs=0,vm_runs=0,deopts=0;
    void* code=nullptr;size_t code_size=0;bool integer_code=false;
    ~NumericLoopPlan(){
#if defined(_WIN32) && defined(_WIN64)
        if(code)VirtualFree(code,0,MEM_RELEASE);
#endif
        const auto path=vsh::environment("VERYSH_NUMERIC_STATS");if(!path.empty()){try{std::ofstream out(std::filesystem::u8path(path),std::ios::app);out<<nlohmann::json{{"statement",statement},{"usable",usable},{"instructions",instructions.size()},{"code_bytes",code_size},{"native_runs",native_runs},{"vm_runs",vm_runs},{"deopts",deopts}}.dump()<<'\n';}catch(...){}}
    }
    int reg(int type,double value=0,bool constant=false,double low=INT_MIN,double high=INT_MAX){if(registers.size()>=2048)throw Unsupported{};registers.push_back({type,value,constant?value:low,constant?value:high,constant});return (int)registers.size()-1;}
    int number(double value,int type=N_INT){if(!std::isfinite(value))throw Unsupported{};return reg(type,value,true);}
    void emit(Op op,int out=0,int a=0,int b=0,int c=0){if(instructions.size()>=4096)throw Unsupported{};instructions.push_back({op,out,a,b,c});}
    static bool scalar(const N_Value& value){return !value.dynamic&&!value.external&&(value.type==N_INT||value.type==N_DOUBLE||value.type==N_BOOL);}
    int variable(State& s,int id){const auto& e=s.expr(id);if(e.kind!=Name||!e.children.empty())throw Unsupported{};if(!e.space.empty()){auto found=constants.find(e.text);if(found!=constants.end()){constant_guards[id]=found->second;return number(found->second);}throw Unsupported{};}N_Value* value=s.resolve_fast(id,e);if(!value){auto found=constants.find(e.text);if(found!=constants.end()){constant_guards[id]=found->second;return number(found->second);}throw Unsupported{};}if(!scalar(*value))throw Unsupported{};auto found=compiling_bindings.find(e.text);if(found!=compiling_bindings.end())return found->second;int slot=reg(value->type,0,false,value->type==N_BOOL?0:INT_MIN,value->type==N_BOOL?1:INT_MAX);bindings.push_back({id,slot,value->type});compiling_bindings[e.text]=slot;return slot;}
    int map(State& s,int id){const auto& e=s.expr(id);if(e.kind!=Name||!e.space.empty())throw Unsupported{};N_Value* value=s.resolve_fast(id,e);if(!value||value->dynamic||value->external||value->type!=MapType||!value->object||value->object->definition().base==MapType)throw Unsupported{};auto found=compiling_maps.find(e.text);if(found!=compiling_maps.end())return found->second;int type=N_INT;for(size_t i=0;i<value->object->fields.size();i+=2)if(value->object->fields[i].type){type=value->object->fields[i+1].type;break;}if(type!=N_INT&&type!=N_DOUBLE&&type!=N_BOOL)type=N_INT;int slot=(int)maps.size();maps.push_back({id,type,false});compiling_maps[e.text]=slot;return slot;}
    using Environment=std::map<std::string,int>;
    int key(State& s,int id,const Environment* env,int depth){Key parts;key_parts(s,id,parts,env,depth);keys.push_back(std::move(parts));return (int)keys.size()-1;}
    void key_parts(State& s,int id,Key& out,const Environment* env,int depth){if(depth>48)throw Unsupported{};const auto& e=s.expr(id);if(e.kind==String){out.push_back({e.text});return;}if(e.kind==Binary&&e.aux==1){key_parts(s,e.children[0],out,env,depth+1);key_parts(s,e.children[1],out,env,depth+1);return;}if(e.kind==ToString){int value=expression(s,e.children[0],env,depth+1);if(registers[value].type!=N_INT)throw Unsupported{};out.push_back({"",value});return;}if(e.kind==Name){N_Value* value=s.resolve_fast(id,e);if(value&&value->type==N_STRING&&!value->dynamic&&!value->external){out.push_back({"",-1,id});return;}}throw Unsupported{};}
    int binary(int operation,int left,int right){auto a=registers.at(left),b=registers.at(right);int type=operation>=9?N_BOOL:operation>=5?N_INT:(a.type==N_DOUBLE||b.type==N_DOUBLE?N_DOUBLE:std::max(a.type,b.type));
        double low=INT_MIN,high=INT_MAX;if(operation==5&&b.constant&&b.initial!=0&&b.initial>=INT_MIN&&b.initial<=INT_MAX){low=-std::abs(b.initial)+1;high=std::abs(b.initial)-1;}
        if(operation==1){low=a.min+b.min;high=a.max+b.max;}else if(operation==2){low=a.min-b.max;high=a.max-b.min;}else if(operation==3){double products[]={a.min*b.min,a.min*b.max,a.max*b.min,a.max*b.max};low=*std::min_element(products,products+4);high=*std::max_element(products,products+4);}else if(operation>=9){low=0;high=1;}
        int out=reg(type,0,false,low,high);emit((Op)(operation-1),out,left,right);return out;
    }
    bool has_collection(State& s,int id,int depth=0){if(depth>32)return true;const auto& e=s.expr(id);if(e.kind==Collection)return true;for(int child:e.children)if(has_collection(s,child,depth+1))return true;return false;}
    int expression(State& s,int id,const Environment* env=nullptr,int depth=0,bool boxed=false){if(depth>32)throw Unsupported{};const auto& e=s.expr(id);
        if(e.kind==Number){const auto& value=s.literals.at(id);if(!scalar(value))throw Unsupported{};return number(value.number(),value.type);}
        if(e.kind==Name){if(env){if(!e.space.empty())throw Unsupported{};auto found=env->find(e.text);if(found!=env->end())return found->second;throw Unsupported{};}return variable(s,id);}
        if(e.kind==Binary){int left=expression(s,e.children[0],env,depth+1,boxed);int right=expression(s,e.children[1],env,depth+1,boxed);int out=binary(e.aux,left,right);if(boxed)emit(Store,out,out);return out;}
        if(e.kind==UserCall){const auto& f=s.program.user_functions.at(e.aux);if(f.owner||!f.captures.empty()||e.children.size()!=1||f.types.size()!=1||depth>12)throw Unsupported{};const Statement* body=&s.program.statements.at(f.body);if(body->kind==Sequence&&body->children.size()==1)body=&s.program.statements.at(body->children[0]);if(body->kind!=Return)throw Unsupported{};Environment parameters;
            for(size_t i=0;i<e.children.size();++i){if(f.types[i]!=N_INT&&f.types[i]!=N_DOUBLE&&f.types[i]!=N_BOOL)throw Unsupported{};int value=expression(s,e.children[i],env,depth+1,boxed);auto range=registers[value];int slot=reg(f.types[i],0,false,f.types[i]==N_BOOL?0:range.type==f.types[i]?range.min:INT_MIN,f.types[i]==N_BOOL?1:range.type==f.types[i]?range.max:INT_MAX);emit(Store,slot,value);parameters[f.names[i]]=slot;}
            if(f.type!=N_INT&&f.type!=N_DOUBLE&&f.type!=N_BOOL)throw Unsupported{};int result=expression(s,body->expressions[0],&parameters,depth+1,false);if(!boxed&&registers[result].type==f.type)return result;auto range=registers[result];int slot=reg(f.type,0,false,f.type==N_BOOL?0:range.type==f.type?range.min:INT_MIN,f.type==N_BOOL?1:range.type==f.type?range.max:INT_MAX);emit(Store,slot,result);return slot;
        }
        if(!env&&e.kind==Collection&&(e.aux==MapGet||e.aux==MapHas||e.aux==MapRemove)){int receiver=map(s,e.children[0]),lookup=key(s,e.children[1],env,depth+1);int out=reg(e.aux==MapGet?maps[receiver].type:N_BOOL);if(e.aux==MapGet)maps[receiver].reads=true;emit(e.aux==MapGet?MapRead:e.aux==MapHas?MapHasKey:MapErase,out,receiver,lookup);return out;}
        throw Unsupported{};
    }
    std::vector<size_t> breaks,continues;
    void body(State& s,int id,int depth=0){if(depth>64)throw Unsupported{};const auto& st=s.program.statements.at(id);emit(Mark,id);
        if(st.kind==Empty)return;if(st.kind==Sequence||st.kind==Scope){for(int child:st.children)body(s,child,depth+1);return;}
        if(st.kind==Assign){int target=variable(s,st.expressions[0]);if(target==induction)throw Unsupported{};int value=expression(s,st.expressions[1],nullptr,0,has_collection(s,st.expressions[1]));emit(Store,target,value);return;}
        if(st.kind==Choice){int test=expression(s,st.expressions[0],nullptr,0,has_collection(s,st.expressions[0]));size_t condition=instructions.size();emit(JumpFalse,0,test);body(s,st.children[0],depth+1);size_t end=instructions.size();emit(Jump);instructions[condition].out=(int)instructions.size();body(s,st.children[1],depth+1);instructions[end].out=(int)instructions.size();return;}
        if(st.kind==StopLoop){breaks.push_back(instructions.size());emit(Jump);return;}if(st.kind==NextLoop){continues.push_back(instructions.size());emit(Jump);return;}
        if(st.kind==Evaluate){const auto& e=s.expr(st.expressions[0]);if(e.kind==Collection&&e.aux==MapSet){int receiver=map(s,e.children[0]),lookup=key(s,e.children[1],nullptr,0),value=expression(s,e.children[2],nullptr,0,true);if(maps[receiver].reads&&maps[receiver].type!=registers[value].type)throw Unsupported{};emit(MapWrite,receiver,lookup,value);return;}expression(s,st.expressions[0],nullptr,0,true);return;}
        throw Unsupported{};
    }
    NumericLoopPlan(State& s,int id,int start,int end,int stride,N_Value* target):is_for(s.program.statements.at(id).kind==For),original_start(start),original_end(end),original_step(stride),statement(id){
        try{const auto& st=s.program.statements.at(id);
            if(is_for){if(!target||!scalar(*target)||stride==0)throw Unsupported{};for(size_t i=0;i<s.program.expressions.size();++i){const auto& e=s.expr((int)i);if(e.kind==Name&&e.text==st.name){N_Value* value=nullptr;try{value=s.resolve_fast((int)i,e);}catch(...){continue;}if(value==target){induction=variable(s,(int)i);break;}}}if(induction<0)throw Unsupported{};
                control=induction;finish=reg(N_INT,end);step=reg(N_INT,stride);loop_label=(int)instructions.size();int condition=binary(stride>0?11:9,control,finish);emit(JumpFalse,0,condition);
                registers[induction].min=std::min(start,end);registers[induction].max=std::max(start,end);
                body(s,st.children[0]);continue_label=(int)instructions.size();int next=binary(1,control,step);long long low=std::min((long long)start,(long long)end),high=std::max((long long)start,(long long)end);if(stride>0)high=std::max(high,(long long)end-1+stride);else low=std::min(low,(long long)end+1+stride);if(low>=INT_MIN&&high<=INT_MAX){registers[next].min=(double)low;registers[next].max=(double)high;}emit(Store,control,next);emit(Jump,loop_label);exit_label=(int)instructions.size();instructions[1].out=exit_label;
            }else{loop_label=(int)instructions.size();int condition=expression(s,st.expressions[0]);size_t branch=instructions.size();emit(JumpFalse,0,condition);body(s,st.children[0]);continue_label=(int)instructions.size();emit(Jump,loop_label);exit_label=(int)instructions.size();instructions[branch].out=exit_label;}
            for(size_t at:breaks)instructions[at].out=exit_label;for(size_t at:continues)instructions[at].out=continue_label;
            // Every map read must keep a single scalar representation through
            // this loop, including writes appearing after the read.
            for(const auto& op:instructions)if(op.op==MapWrite&&maps[op.out].reads&&registers[op.b].type!=maps[op.out].type)throw Unsupported{};
            usable=true;compiling_bindings.clear();compiling_maps.clear();
        }catch(const Unsupported&){usable=false;}catch(const std::runtime_error&){usable=false;}
    }
    struct Prepared {std::vector<double> values;std::vector<N_Value*> variables;std::vector<std::shared_ptr<N_Object>> objects;std::vector<std::string> strings;};
    bool prepare(State& s,Prepared& out){if(!usable||generation!=function_generation)return false;for(const auto& guard:constant_guards){const auto& expression=s.expr(guard.first);auto found=constants.find(expression.text);if(found==constants.end()||found->second!=guard.second||(expression.space.empty()&&s.resolve_fast(guard.first,expression)))return false;}out.values.reserve(registers.size());for(const auto& r:registers)out.values.push_back(r.initial);
        for(const auto& b:bindings){N_Value* value=s.resolve_fast(b.expression,s.expr(b.expression));if(!value||!scalar(*value)||value->type!=b.type||!std::isfinite(value->number())||std::find(out.variables.begin(),out.variables.end(),value)!=out.variables.end())return false;out.variables.push_back(value);out.values[b.reg]=value->number();}
        for(const auto& b:maps){N_Value* value=s.resolve_fast(b.expression,s.expr(b.expression));if(!value||value->dynamic||value->external||value->type!=MapType||!value->object||value->object->definition().base==MapType)return false;map_refresh(*value->object);for(size_t i=0;i<value->object->fields.size();i+=2){const auto& key=value->object->fields[i];const auto& item=value->object->fields[i+1];if(key.type&&(item.object||item.external||(b.reads&&(!scalar(item)||item.type!=b.type||!std::isfinite(item.number())))))return false;}out.objects.push_back(value->object);}
        for(const auto& parts:keys)for(const auto& part:parts)if(part.expression>=0){N_Value* value=s.resolve_fast(part.expression,s.expr(part.expression));if(!value||value->dynamic||value->external||value->type!=N_STRING)return false;out.strings.push_back(value->s);}
        for(const auto& op:instructions)if(op.op==MapWrite)for(size_t i=0;i<maps.size();++i)if(maps[i].reads&&out.objects[i]==out.objects[op.out]&&maps[i].type!=registers[op.b].type)return false;
        return true;
    }
    void commit(Prepared& p){for(size_t i=0;i<bindings.size();++i){N_Value* value=p.variables[i];double number=p.values[bindings[i].reg];if(value->type==N_INT)value->i=(int)number;else if(value->type==N_DOUBLE)value->d=number;else value->b=number!=0;}}
    std::string text_key(State& s,const Prepared& p,int key){std::string result;char buffer[32];for(const auto& part:keys.at(key)){if(part.reg>=0){auto end=std::to_chars(buffer,buffer+sizeof(buffer),(int)p.values[part.reg]).ptr;result.append(buffer,end);}else if(part.expression>=0){auto* value=s.resolve_fast(part.expression,s.expr(part.expression));result+=value->s;}else result+=part.text;}return result;}
    static double cast(double value,int type){return type==N_INT?(double)(int)value:type==N_BOOL?(double)(value!=0):value;}
    static N_Value scalar_value(double value,int type){return type==N_INT?N_Value::integer((int)value):type==N_BOOL?N_Value::boolean(value!=0):N_Value::real(value);}
    void vm(State& s,Prepared& p){++vm_runs;auto& v=p.values;size_t pc=is_for?2:0;unsigned budget=0;
        // Counted loops dispatch only their body; bounds and stepping were
        // already evaluated once by the shared runtime. Break/Gap still use
        // the same resolved labels as the native kernel.
        const size_t body_end=is_for?(size_t)continue_label:instructions.size();
        try{for(;;){while(pc<body_end){const auto& op=instructions[pc++];if(++budget==4096){cancel_check(s);budget=0;}
            if(op.op<=Or){double a=v[op.a],b=v[op.b],result=0;switch(op.op){case Add:result=a+b;break;case Sub:result=a-b;break;case Mul:result=a*b;break;case Div:if(b==0)throw std::runtime_error("Division by zero");result=a/b;break;case Mod:if((int)b==0)throw std::runtime_error("Modulo by zero");result=(int)a%(int)b;break;case BitAnd:result=(int)a&(int)b;break;case BitOr:result=(int)a|(int)b;break;case BitXor:result=(int)a^(int)b;break;case Greater:result=a>b;break;case GreaterEqual:result=a>=b;break;case Less:result=a<b;break;case LessEqual:result=a<=b;break;case Equal:result=a==b;break;case NotEqual:result=a!=b;break;case And:result=a!=0&&b!=0;break;case Or:result=a!=0||b!=0;break;default:break;}v[op.out]=result;continue;}
            if(op.op==Store){double value=v[op.a];if(registers[op.out].type!=registers[op.a].type)value=cast(value,registers[op.a].type);v[op.out]=cast(value,registers[op.out].type);continue;}if(op.op==Move){v[op.out]=v[op.a];continue;}
            if(op.op==Jump){pc=op.out;continue;}if(op.op==JumpFalse){if(!v[op.a])pc=op.out;continue;}
            if(op.op==Mark){s.statement_id=op.out;s.line=s.program.statements[op.out].line;continue;}
            int receiver=op.op==MapWrite?op.out:op.a,lookup=op.op==MapWrite?op.a:op.b;auto& object=*p.objects.at(receiver);auto name=text_key(s,p,lookup);size_t at=map_position(object,name);bool found=at<object.fields.size();
            if(op.op==MapRead){if(!found)throw std::runtime_error("Missing Map key: "+name);v[op.out]=object.fields[at+1].number();}
            else if(op.op==MapHasKey)v[op.out]=found;
            else if(op.op==MapErase){if(found){object.map_index->erase(name);object.fields[at]=N_Value(0);object.fields[at+1]=N_Value(0);--object.map_size;if(++object.map_deleted>=4096&&(object.map_deleted>=object.map_size*8||object.map_size==0))map_compact(object);}v[op.out]=found;}
            else if(op.op==MapWrite){N_Value value=scalar_value(v[op.b],registers[op.b].type);if(found)object.fields[at+1]=std::move(value);else{if(object.fields.size()>=2000000)throw std::runtime_error("Map exceeds one million entries");size_t old=object.fields.capacity();object.fields.push_back(N_Value::string(std::move(name)));object.fields.push_back(std::move(value));map_inserted(object,at);s.heap.charge((object.fields.capacity()-old)*sizeof(N_Value)+64,false);}}
        }
        if(!is_for||pc==(size_t)exit_label)break;
        v[control]=(double)(int)((long long)(int)v[control]+(int)v[step]);
        if((v[step]>0&&v[control]>=v[finish])||(v[step]<0&&v[control]<=v[finish]))break;
        pc=2;
        }commit(p);}catch(...){commit(p);throw;}
    }
};

#if defined(_WIN32) && defined(_WIN64)
#include "numeric_integer_machine.h"
class NumericMachine {
    NumericLoopPlan& plan;std::vector<unsigned char> bytes;std::map<int,size_t> labels;struct Fix{size_t at;int label;};std::vector<Fix> fixes;int active=-1;static constexpr int Failure=-1,Success=-2,Yield=-3;
    void b(unsigned char value){bytes.push_back(value);}void d(unsigned value){for(int i=0;i<4;i++)b((unsigned char)(value>>(8*i)));}void rel(int label){fixes.push_back({bytes.size(),label});d(0);}void branch(unsigned char cc,int target){b(0x0f);b(cc);rel(target);}void jump(int target){b(0xe9);rel(target);}void bind(int id){labels[id]=bytes.size();active=-1;}
    std::map<int,int> hot;
    void load(int reg,int xmm=0){if(xmm==0&&active==reg)return;auto cached=hot.find(reg);if(cached!=hot.end()){b(0x66);b(0x0f);b(0x28);b((unsigned char)(0xc0+xmm*8+cached->second));}else{b(0xf2);b(0x0f);b(0x10);b((unsigned char)(0x81+xmm*8));d(reg*8);}if(!xmm)active=reg;}
    void save(int reg){auto cached=hot.find(reg);if(cached!=hot.end()){b(0x66);b(0x0f);b(0x28);b((unsigned char)(0xc0+cached->second*8));}else{b(0xf2);b(0x0f);b(0x11);b(0x81);d(reg*8);}active=reg;}
    void flush(){for(const auto& slot:hot){b(0xf2);b(0x0f);b(0x11);b((unsigned char)(0x81+slot.second*8));d(slot.first*8);}}
    void compare(){b(0x66);b(0x0f);b(0x2e);b(0xc1);}
    int constant(double value){return plan.number(value,N_DOUBLE);}
    void int_value(int type,bool already_integer=false){if(type==N_BOOL){load(constant(0),1);compare();b(0x0f);b(0x95);b(0xc0);b(0x0f);b(0xb6);b(0xc0);b(0xf2);b(0x0f);b(0x2a);b(0xc0);active=-1;return;}if(type!=N_INT)return;
        load(constant(INT_MIN),1);compare();branch(0x82,Failure);load(constant(INT_MAX),1);compare();branch(0x87,Failure);
        if(!already_integer){b(0xf2);b(0x0f);b(0x2c);b(0xc0);b(0xf2);b(0x0f);b(0x2a);b(0xc0);}active=-1;
    }
public:
    NumericMachine(NumericLoopPlan& p):plan(p){}
    bool build(){if(!plan.usable||!plan.maps.empty())return false;
        // Reg values tagged Int must stay exact integers; exceptional and wide
        // arithmetic deoptimizes before committing the current chunk.
        for(const auto& op:plan.instructions)if(op.op==NumericLoopPlan::Div&&plan.registers[op.out].type!=N_DOUBLE)return false;
        std::vector<std::pair<int,int>> candidates;for(const auto& binding:plan.bindings){int count=0;for(const auto& op:plan.instructions){if(op.op<=NumericLoopPlan::Or)count+=(op.a==binding.reg)+(op.b==binding.reg);if(op.op==NumericLoopPlan::Store||op.op==NumericLoopPlan::Move)count+=(op.a==binding.reg)+(op.out==binding.reg);if(op.op==NumericLoopPlan::JumpFalse)count+=op.a==binding.reg;}candidates.push_back({count,binding.reg});}std::sort(candidates.rbegin(),candidates.rend());for(size_t i=0;i<std::min(size_t(3),candidates.size());++i)hot[candidates[i].second]=3+(int)i;
        for(const auto& slot:hot){b(0xf2);b(0x0f);b(0x10);b((unsigned char)(0x81+slot.second*8));d(slot.first*8);}
        b(0x41);b(0xba);d(4096);const size_t original=plan.instructions.size();std::set<int> targets{plan.loop_label};std::vector<int> reads(plan.registers.size());for(const auto& op:plan.instructions){if(op.op==NumericLoopPlan::Jump||op.op==NumericLoopPlan::JumpFalse)targets.insert(op.out);if(op.op<=NumericLoopPlan::Or){reads[op.a]++;reads[op.b]++;}else if(op.op==NumericLoopPlan::Store||op.op==NumericLoopPlan::Move||op.op==NumericLoopPlan::JumpFalse)reads[op.a]++;}
        for(size_t i=0;i<original;++i){if(targets.count((int)i))bind((int)i);else labels[(int)i]=bytes.size();const auto& op=plan.instructions[i];
            if(op.op==NumericLoopPlan::Mark)continue;
            if(op.op==NumericLoopPlan::Jump){if(op.out==plan.loop_label){b(0x41);b(0xff);b(0xca);branch(0x84,Yield);}jump(op.out);continue;}
            if(op.op==NumericLoopPlan::JumpFalse){load(op.a);load(constant(0),1);compare();branch(0x84,op.out);continue;}
            if(op.op==NumericLoopPlan::Store){load(op.a);auto from=plan.registers[op.a],to=plan.registers[op.out];if(from.type!=to.type){int_value(from.type);int_value(to.type);}else if(to.type==N_BOOL&&(from.min<0||from.max>1))int_value(N_BOOL);save(op.out);continue;}if(op.op==NumericLoopPlan::Move){load(op.a);save(op.out);continue;}
            if(op.op>NumericLoopPlan::Or)return false;
            load(op.a);load(op.b,1);
            if(op.op>=NumericLoopPlan::Greater&&op.op<=NumericLoopPlan::NotEqual&&i+1<original&&plan.instructions[i+1].op==NumericLoopPlan::JumpFalse&&plan.instructions[i+1].a==op.out&&!targets.count((int)i+1)&&reads[op.out]==1){
                compare();static const unsigned char inverse[]={0x86,0x82,0x83,0x87,0x85,0x84};labels[(int)i+1]=bytes.size();branch(inverse[op.op-NumericLoopPlan::Greater],plan.instructions[i+1].out);++i;continue;
            }
            auto right=plan.registers[op.b];
            if(op.op==NumericLoopPlan::Mod&&right.constant&&right.initial>=1&&right.initial<=INT_MAX&&plan.registers[op.a].type!=N_DOUBLE){
                int divisor=(int)right.initial;
                // Multiply-high division by an upward-rounded reciprocal.
                // The quotient can exceed the exact value by at most one;
                // one signed remainder correction makes all Int inputs exact.
                b(0xf2);b(0x0f);b(0x2c);b(0xc0);b(0x41);b(0x89);b(0xc0);b(0x41);b(0xc1);b(0xf8);b(31);b(0x44);b(0x31);b(0xc0);b(0x44);b(0x29);b(0xc0);
                if((divisor&(divisor-1))==0){b(0x25);d((unsigned)divisor-1);}
                else{int shift=0;while((1u<<(shift+1))<=(unsigned)divisor)++shift;unsigned magic=(unsigned)(((1ull<<(32+shift))+(unsigned)divisor-1)/(unsigned)divisor);
                    b(0x41);b(0x89);b(0xc1);b(0xba);d(magic);b(0xf7);b(0xe2);b(0xc1);b(0xea);b((unsigned char)shift);b(0x69);b(0xd2);d(divisor);b(0x44);b(0x89);b(0xc8);b(0x29);b(0xd0);
                    int done=40000+(int)i*4;b(0x85);b(0xc0);branch(0x89,done);b(0x05);d(divisor);bind(done);
                }
                b(0x44);b(0x31);b(0xc0);b(0x44);b(0x29);b(0xc0);b(0xf2);b(0x0f);b(0x2a);b(0xc0);save(op.out);continue;
            }
            if(op.op==NumericLoopPlan::Mod||op.op==NumericLoopPlan::BitAnd||op.op==NumericLoopPlan::BitOr||op.op==NumericLoopPlan::BitXor){
                if(plan.registers[op.a].type==N_DOUBLE||plan.registers[op.b].type==N_DOUBLE)return false;
                b(0xf2);b(0x0f);b(0x2c);b(0xc0);b(0xf2);b(0x44);b(0x0f);b(0x2c);b(0xc1);
                if(op.op==NumericLoopPlan::Mod){b(0x45);b(0x85);b(0xc0);branch(0x84,Failure);b(0x3d);d(0x80000000u);int safe=10000+(int)i;branch(0x85,safe);b(0x41);b(0x83);b(0xf8);b(0xff);branch(0x84,Failure);bind(safe);b(0x99);b(0x41);b(0xf7);b(0xf8);b(0x89);b(0xd0);}
                else{b(0x44);b(op.op==NumericLoopPlan::BitAnd?0x21:op.op==NumericLoopPlan::BitOr?0x09:0x31);b(0xc0);}
                b(0xf2);b(0x0f);b(0x2a);b(0xc0);save(op.out);continue;
            }
            if(op.op>=NumericLoopPlan::Greater&&op.op<=NumericLoopPlan::NotEqual){compare();static const unsigned char conditions[]={0x97,0x93,0x92,0x96,0x94,0x95};b(0x0f);b(conditions[op.op-NumericLoopPlan::Greater]);b(0xc0);b(0x0f);b(0xb6);b(0xc0);b(0xf2);b(0x0f);b(0x2a);b(0xc0);save(op.out);continue;}
            if(op.op==NumericLoopPlan::And||op.op==NumericLoopPlan::Or)return false;
            if(op.op==NumericLoopPlan::Div){b(0x66);b(0x0f);b(0x57);b(0xd2);b(0x66);b(0x0f);b(0x2e);b(0xca);branch(0x84,Failure);}
            b(0xf2);b(0x0f);b(op.op==NumericLoopPlan::Add?0x58:op.op==NumericLoopPlan::Sub?0x5c:op.op==NumericLoopPlan::Mul?0x59:0x5e);b(0xc1);active=-1;
            if(plan.registers[op.out].type==N_INT){const auto& r=plan.registers[op.out];if(r.min<INT_MIN||r.max>INT_MAX)int_value(N_INT,true);}
            else if(plan.registers[op.out].type==N_DOUBLE){load(constant(DBL_MAX),1);compare();branch(0x87,Failure);branch(0x8a,Failure);load(constant(-DBL_MAX),1);compare();branch(0x82,Failure);}
            save(op.out);
        }
        bind((int)original);bind(Success);flush();b(0xb8);d(1);b(0xc3);bind(Yield);flush();b(0xb8);d(2);b(0xc3);bind(Failure);b(0x31);b(0xc0);b(0xc3);
        if(bytes.size()>65536)return false;for(const auto& fix:fixes){auto target=labels.find(fix.label);if(target==labels.end())return false;unsigned offset=(unsigned)(target->second-fix.at-4);for(int j=0;j<4;j++)bytes[fix.at+j]=(unsigned char)(offset>>(8*j));}
        void* code=VirtualAlloc(nullptr,bytes.size(),MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);if(!code)return false;std::memcpy(code,bytes.data(),bytes.size());DWORD previous;if(!VirtualProtect(code,bytes.size(),PAGE_EXECUTE_READ,&previous)||!FlushInstructionCache(GetCurrentProcess(),code,bytes.size())){VirtualFree(code,0,MEM_RELEASE);return false;}plan.code=code;plan.code_size=bytes.size();return true;
    }
};
#endif

static bool numeric_loop(State& s,int id,int* current=nullptr,int finish=0,int step=0,N_Value* induction=nullptr){
    if(DebugRequested()||s.worker||!s.session||s.session->running()||vsh::environment("VERYSH_NUMERIC_JIT")=="0")return false;
    if(s.numeric_loops.size()>=128&&!s.numeric_loops.count(id))return false;
    auto& cached=s.numeric_loops[id];if(!cached||cached->generation!=function_generation||(current&&(cached->original_start!=*current||cached->original_end!=finish||cached->original_step!=step))){cached=std::make_shared<NumericLoopPlan>(s,id,current?*current:0,finish,step,induction);
#if defined(_WIN32) && defined(_WIN64)
        try{NumericIntegerMachine integer(*cached);if(!integer.build()){NumericMachine machine(*cached);machine.build();}}catch(const NumericLoopPlan::Unsupported&){}
#endif
    }
    if(!cached->usable)return false;NumericLoopPlan::Prepared prepared;try{if(!cached->prepare(s,prepared))return false;}catch(const std::runtime_error&){return false;}
    if(current){prepared.values[cached->control]=*current;prepared.values[cached->finish]=finish;prepared.values[cached->step]=step;}
#if defined(_WIN32) && defined(_WIN64)
    if(cached->code){std::vector<int> integers;if(cached->integer_code){integers.reserve(prepared.values.size());for(double value:prepared.values)integers.push_back((int)value);}for(;;){++cached->native_runs;int status=cached->integer_code?reinterpret_cast<int(*)(int*)>(cached->code)(integers.data()):reinterpret_cast<int(*)(double*)>(cached->code)(prepared.values.data());if(!status){++cached->deopts;return false;}if(cached->integer_code)for(size_t i=0;i<integers.size();++i)prepared.values[i]=(double)integers[i];cached->commit(prepared);if(current)*current=(int)prepared.values[cached->control];if(status==1)return true;cancel_check(s);}}
#endif
    cached->vm(s,prepared);return true;
}
