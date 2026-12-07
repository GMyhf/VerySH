#include "native.h"
#include "package.h"
#include <climits>
#include <cstring>
#include "ir.h"
#include "machine.h"

bool compile_only=false;
bool compile_dll=false;

namespace native {
// A deliberately small x86 emitter. Generated code contains direct expression
// calls and native branches; it has no opcode dispatch loop or source parser.
class IRBuilder {
    Program& program;IR ir;int error_label,return_label;std::vector<int> expr_labels,statement_labels;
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
        const Expr& e=program.expressions.at(id);start(expr_labels[id]);helper(BeginExpr,id,0,true);
        for(size_t child=0;child<e.children.size();++child){
            helper(ChildExpected,id,(int)child);decoded_expected();call(expr_labels[e.children[child]],0,true);
            if(e.kind==Call||e.kind==UserCall||e.kind==NewObject||(e.kind==MethodCall&&child>0))helper(ArgumentReady,id,(int)child);
        }
        if(e.kind==UserCall){helper(EnterFunction,id);call(statement_labels[program.user_functions.at(e.aux).body]);helper(LeaveFunction,id);end();return;}
        if(e.kind>=NewObject){helper(ObjectOperation,id);end();return;}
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
        helper(finish,id);end();
    }
    void statement(int id){
        const Statement& s=program.statements.at(id);start(statement_labels[id]);helper(BeginStatement,id);cmp(1);int skip=label();je(skip);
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
        bind(skip);end();
    }
public:
    explicit IRBuilder(Program& p):program(p){
        for(size_t i=0;i<p.expressions.size();++i)expr_labels.push_back(label());
        for(size_t i=0;i<p.statements.size();++i)statement_labels.push_back(label());
    }
    void generate(){
        int entry=label();start(entry);int done=label();
        for(int root:program.roots){call(statement_labels[root]);cmp(2);je(done);}
        result(1);bind(done);result(2);end();
        for(size_t i=0;i<program.expressions.size();++i)expression((int)i);
        for(size_t i=0;i<program.statements.size();++i)statement((int)i);
        ir.entry=entry;for(const auto& f:program.user_functions)ir.functions.push_back(statement_labels.at(f.body));
        Machine(program,program.target_bits==64).emit(ir);
    }
};
void Generate(Program& program){IRBuilder(program).generate();}
}
int CompileAndRun(const std::string& path,const N_Read& source){
    native::Program program=native::ParsePrefix(path,source);if(compile_dll&&program.module_name.empty())throw std::runtime_error("--dll requires a Prefix script with Library declaration");native::Generate(program);
    HMODULE module=GetModuleHandleA(NULL);HRSRC resource=FindResourceA(module,MAKEINTRESOURCEA(program.module_name.empty()?101:102),RT_RCDATA);
    if(!resource)throw std::runtime_error("Missing built-in native runtime template; rebuild the complete project");
    HGLOBAL loaded=LoadResource(module,resource);DWORD size=SizeofResource(module,resource);
    const unsigned char* image=static_cast<const unsigned char*>(LockResource(loaded));
    if(!image||!size)throw std::runtime_error("Cannot read built-in native runtime template");
    return PublishAndRun(path,program,image,size,!compile_only);
}
