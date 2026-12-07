#include "native.h"
#include "package.h"
#include <climits>
#include <cstring>
#include "ir.h"
#include "machine.h"

bool compile_only=false;
bool compile_dll=false;

namespace native {
// One lowering for the shared IR executor and optional machine-code backend.
// Language semantics stay in the runtime helpers, independent of dispatch.
class IRBuilder {
    Program& program;IR ir;int error_label,return_label;std::vector<int> expr_labels,statement_labels,fusion,statement_fusion;
    bool statement_fusible(int id){
        int& cached=statement_fusion.at(id);if(cached>=0)return cached!=0;cached=0;const Statement& s=program.statements.at(id);bool supported=s.kind==Empty||s.kind==Sequence||s.kind==Assign||s.kind==Evaluate||s.kind==Choice||s.kind==Return||s.kind==StopLoop||s.kind==NextLoop||s.kind==Exit||s.kind==Scope||s.kind==For||s.kind==PrefixWhile;
        if(s.kind==Assign&&program.expressions.at(s.expressions.at(0)).kind!=Name)supported=false;
        if(supported)for(int expression:s.expressions)if(!fusible(expression)){supported=false;break;}
        if(supported)for(int child:s.children)if(!statement_fusible(child)){supported=false;break;}
        cached=supported?1:0;return supported;
    }
    bool fusible(int id){
        int& cached=fusion.at(id);if(cached>=0)return cached!=0;cached=0;const Expr& e=program.expressions.at(id);bool supported=e.kind==Number||e.kind==String||e.kind==Name||e.kind==Binary||e.kind==ToString||e.kind==UserCall;
        if(e.kind==Collection&&e.aux>=MakeList&&e.aux<=MapSize)supported=true;
        if(e.kind==UserCall){const UserFunction& f=program.user_functions.at(e.aux);if(f.owner||!f.captures.empty()||!statement_fusible(f.body))supported=false;for(int type:f.types)if((type<1||type>5)&&type!=N_LONG)supported=false;if((f.type<1||f.type>5)&&f.type!=N_LONG)supported=false;}
        if(supported)for(int child:e.children)if(!fusible(child)){supported=false;break;}
        cached=supported?1:0;return supported;
    }
    int label(){return ir.labels++;}
    void op(IROp o,int a=0,int b=0,int c=0,bool f=false){ir.instructions.emplace_back(o,a,b,c,f);}
    void bind(int id){op(IROp::Bind,id);}void jump(int id){op(IROp::Jump,id);}void je(int id){op(IROp::Equal,id);}void jne(int id){op(IROp::NotEqual,id);}
    void cmp(int n){op(IROp::Compare,n);}void propagate(){cmp(1);jne(return_label);}
    void save(){op(IROp::Save);}void restore(){op(IROp::Restore);}
    void clean_scope(){save();helper(LeaveScope);restore();}
    void helper(Api api,int a=0,int b=0,bool incoming=false){op(IROp::Helper,(int)api,a,b,incoming);}
    void call(int id,int expected=0,bool dynamic=false,bool checked=true){op(IROp::Call,id,expected,checked?1:0,dynamic);}
    void decoded_expected(){op(IROp::Decode);}
    void start(int id){error_label=label();return_label=label();op(IROp::Start,id,error_label,return_label);}
    void result(int value){op(IROp::Immediate,value);jump(return_label);}void end(){op(IROp::End);}
    void expression(int id){
        const Expr& e=program.expressions.at(id);start(expr_labels[id]);helper(BeginExpr,id,0,true);bool fast=fusible(id);
        bool native=e.kind==UserCall&&e.children.empty()&&!program.user_functions.at(e.aux).owner&&program.user_functions.at(e.aux).captures.empty()&&(program.user_functions.at(e.aux).type<=5||program.user_functions.at(e.aux).type==N_LONG);
        bool attempt=fast||native;int done=attempt?label():0;
        if(attempt){helper(FusedValue,id,native?(fast?2:1):0);cmp(2);je(done);}
        for(size_t child=0;child<e.children.size();++child){
            helper(ChildExpected,id,(int)child);decoded_expected();call(expr_labels[e.children[child]],0,true);
            if(e.kind==Call||e.kind==UserCall||e.kind==NewObject||(e.kind==MethodCall&&child>0))helper(ArgumentReady,id,(int)child);
        }
        if(e.kind==UserCall){helper(EnterFunction,id);call(statement_labels[program.user_functions.at(e.aux).body]);helper(LeaveFunction,id);if(attempt)bind(done);end();return;}
        if(e.kind>=NewObject){helper(ObjectOperation,id);if(fast)bind(done);end();return;}
        Api finish=Literal;
        switch(e.kind){
            case Number:case String:finish=Literal;break;
            case Name:case Array:finish=Variable;break;
            case StringRef:finish=StringVariable;break;
            case Cast:finish=Convert;break;
            case ToString:finish=Stringify;break;
            case Not:finish=Negate;break;
            case Random:finish=RandomValue;break;
            case Call:finish=Invoke;break;
            case Binary:finish=(Api)(Add+e.aux-1);break;
            default:throw std::runtime_error("Unsupported expression");
        }
        helper(finish,id);if(fast)bind(done);end();
    }
    void statement(int id){
        const Statement& s=program.statements.at(id);start(statement_labels[id]);helper(BeginStatement,id);cmp(1);int skip=label();je(skip);bool fast=statement_fusible(id);int done=fast?label():0;
        if(fast){helper(FusedStatement,id);cmp(2);je(done);}
        switch(s.kind){
            case Empty:break;
            case Sequence:for(int child:s.children){call(statement_labels[child]);propagate();}break;
            case Scope:helper(EnterBlock);call(statement_labels[s.children.at(0)]);clean_scope();propagate();break;
            case Return:helper(ReturnExpected);decoded_expected();call(expr_labels[s.expressions.at(0)],0,true);helper(SetReturn);result(3);break;
            case StopLoop:result(4);break;
            case NextLoop:result(5);break;
            case Choice:{
                call(expr_labels[s.expressions.at(0)]);helper(TestCondition,id);cmp(1);int other=label(),after=label();je(other);
                call(statement_labels[s.children.at(0)]);propagate();jump(after);bind(other);call(statement_labels[s.children.at(1)]);propagate();bind(after);break;
            }
            case PrefixWhile:{
                helper(EnterLoop);int again=label(),after=label(),normal=label();bind(again);helper(SetLine,id);
                call(expr_labels[s.expressions.at(0)]);helper(TestCondition,id);cmp(1);je(normal);
                call(statement_labels[s.children.at(0)]);cmp(4);je(normal);cmp(5);je(again);cmp(1);je(again);
                clean_scope();jump(return_label);bind(normal);helper(LeaveScope);bind(after);break;
            }
            case Exit:result(2);break;
            case Throw:call(expr_labels[s.expressions.at(0)],AnyValue);helper(RaiseError);break;
            case TryCatch:{
                helper(EnterTry,id);call(statement_labels[s.children.at(0)],0,false,false);cmp(0);int caught=label(),after=label();je(caught);
                save();helper(LeaveTry);restore();jump(after);
                bind(caught);helper(CatchError,id);call(statement_labels[s.children.at(1)]);clean_scope();bind(after);propagate();break;
            }
            case ForEach:{
                call(expr_labels[s.expressions.at(0)],AnyValue);helper(EnterEach,id);int again=label(),after=label();bind(again);helper(SetLine,id);helper(NextEach,id);cmp(1);je(after);
                call(statement_labels[s.children.at(0)]);cmp(4);je(after);cmp(5);je(again);cmp(1);je(again);
                save();helper(LeaveEach);restore();jump(return_label);bind(after);helper(LeaveEach);break;
            }
            case Declare:
                if(s.name.empty()){for(int child:s.children)call(statement_labels[child]);}
                else{for(int e:s.expressions)call(expr_labels[e]);helper(DeclareVariable,id);}break;
            case Assign:
                call(expr_labels[s.expressions.at(0)],-100);helper(BeginAssignment);decoded_expected();
                call(expr_labels[s.expressions.at(1)],0,true);helper(AssignVariable);break;
            case Evaluate:call(expr_labels[s.expressions.at(0)]);helper(Discard);break;
            case For:{
                helper(BeginFor,id);for(size_t i=0;i<s.expressions.size();++i){call(expr_labels[s.expressions[i]]);helper(SetForField,s.fields.at(i));}
                helper(EnterLoop);int again=label(),advance=label(),after=label();bind(again);helper(SetLine,id);helper(TestFor);cmp(1);je(after);
                call(statement_labels[s.children.at(0)]);cmp(4);je(after);cmp(5);je(advance);cmp(1);je(advance);
                save();helper(EndFor);restore();jump(return_label);
                bind(advance);helper(AdvanceFor);jump(again);bind(after);helper(EndFor);break;
            }
            default:throw std::runtime_error("Unsupported statement");
        }
        if(fast){bind(done);helper(FusedStatus);jump(return_label);}
        bind(skip);end();
    }
public:
    explicit IRBuilder(Program& p):program(p){
        for(size_t i=0;i<p.expressions.size();++i)expr_labels.push_back(label());
        for(size_t i=0;i<p.statements.size();++i)statement_labels.push_back(label());fusion.assign(p.expressions.size(),-1);statement_fusion.assign(p.statements.size(),-1);
    }
    void generate(){
        int entry=label();start(entry);int done=label();
        for(int root:program.roots){call(statement_labels[root]);cmp(2);je(done);}
        result(1);bind(done);result(2);end();
        for(size_t i=0;i<program.expressions.size();++i)expression((int)i);
        for(size_t i=0;i<program.statements.size();++i)statement((int)i);
        ir.entry=entry;for(const auto& f:program.user_functions)ir.functions.push_back(statement_labels.at(f.body));
        program.ir=ir;
#ifdef _WIN32
        Machine(program,program.target_bits==64).emit(ir);
#endif
    }
};
void Generate(Program& program){IRBuilder(program).generate();}
}
int CompileAndRun(const std::string& path,const N_Read& source){
    native::Program program=native::ParsePrefix(path,source);if(compile_dll&&program.module_name.empty())throw std::runtime_error("--dll requires a Prefix script with Library declaration");native::Generate(program);
    auto image=RuntimeTemplate(!program.module_name.empty());
    return PublishAndRun(path,program,image.data(),image.size(),!compile_only);
}
