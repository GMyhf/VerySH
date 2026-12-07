#include "native.h"
#include "package.h"
#include <climits>
#include <cstring>

bool compile_only=false;
bool compile_dll=false;

namespace native {
class Parser {
    const N_Read& source;
    Program program;
    size_t position,header;
    unsigned depth;
    struct Depth {
        unsigned& value;
        explicit Depth(unsigned& v):value(v){if(value>=256)throw std::runtime_error("Compiler nesting exceeds its bounded parser stack (256)");++value;}
        ~Depth(){--value;}
    };
    std::string take(N_Cursor& in){std::string word;if(!(in>>word))throw std::runtime_error("Unexpected end of statement");return word;}
    std::string peek(const N_Cursor& in){N_Cursor copy(in);std::string word;copy>>word;return word;}
    void require(N_Cursor& in,const std::string& word){if(take(in)!=word)throw std::runtime_error("Expected "+word);}
    int add(Expr e){program.expressions.push_back(std::move(e));return (int)program.expressions.size()-1;}
    int add(Statement s){program.statements.push_back(std::move(s));return (int)program.statements.size()-1;}
    std::vector<int> indices(N_Cursor& in){
        std::vector<int> values;require(in,"[");
        for(;;){values.push_back(expression(in));std::string token=take(in);if(token=="]")return values;if(token!=",")throw std::runtime_error("Expected comma in indices");}
    }
    int reference(N_Cursor& in){
        std::string word=take(in);bool marked=word=="@";if(marked)word=take(in);
        Expr e(marked?StringRef:Name,0,word);
        if(peek(in)=="["){e.children=indices(in);if(!marked)e.kind=Array;}
        return add(std::move(e));
    }
    bool static_bool(int id){
        const Expr& e=program.expressions.at(id);
        if(e.kind==Name){if(e.text=="True"||e.text=="Compile")return true;if(e.text=="False")return false;}
        throw std::runtime_error("Load packing argument must be True, False, or the initial Compile setting");
    }
    int expression(N_Cursor& in){
        Depth guard(depth);std::string word=take(in);Expr e;
        if(word=="&"&&!peek(in).empty()&&peek(in)[0]=='"'){
            e.kind=String;char c;while(in.get(c)&&c!='"'){}
            if(!in)throw std::runtime_error("Quoted string expected");bool closed=false;
            while(in.get(c)){
                if(c=='"'){closed=true;break;}
                if(c=='$'){
                    if(!in.get(c))break;
                    switch(c){case 'a':c='\a';break;case 'b':c='\b';break;case 'n':c='\n';break;case 't':c='\t';break;}
                }
                e.text+=c;
            }
            if(!closed)throw std::runtime_error("Unclosed quoted string");return add(std::move(e));
        }
        if(word=="@"){
            e.kind=StringRef;e.text=take(in);if(peek(in)=="[")e.children=indices(in);return add(std::move(e));
        }
        if(word=="$"){e.kind=ToString;e.children.push_back(expression(in));return add(std::move(e));}
        auto t=types.find(word);
        if(t!=types.end()){e.kind=Cast;e.aux=t->second;e.children.push_back(expression(in));return add(std::move(e));}
        if(word=="Random")return add(Expr(Random));
        if(word=="!"){e.kind=Not;e.children.push_back(expression(in));return add(std::move(e));}
        auto op=operators.find(word);
        if(op!=operators.end()){e.kind=Binary;e.aux=op->second;e.children.push_back(expression(in));e.children.push_back(expression(in));return add(std::move(e));}
        e.text=word;std::string next=peek(in);
        if(next=="("||next=="()"){
            e.kind=Call;take(in);
            if(next=="("){
                if(peek(in)==")")take(in);
                else for(;;){e.children.push_back(expression(in));std::string separator=take(in);if(separator==")")break;if(separator!=",")throw std::runtime_error("Expected comma in call to "+word);}
            }
            if(word=="Load"){
                if(e.children.size()!=1&&e.children.size()!=2)throw std::runtime_error("Load needs one or two arguments");
                bool pack=e.children.size()==1||static_bool(e.children[1]);e.aux=pack?1:0;
                if(e.children.size()==2){ // The optional flag is a build-time setting.
                    Expr constant(Number,0,pack?"1":"0");e.children[1]=add(std::move(constant));
                }
                if(pack){const Expr& library=program.expressions.at(e.children[0]);
                    if(library.kind!=String)throw std::runtime_error("Packed Load requires a literal library name; use False for dynamic loading");
                    CollectLibrary(program,library.text);
                }
            }
            return add(std::move(e));
        }
        if(next=="["){e.kind=Array;e.children=indices(in);return add(std::move(e));}
        std::istringstream literal(word);double n;
        e.kind=(literal>>n)?Number:Name;return add(std::move(e));
    }
    int statement(){
        Depth guard(depth);if(position>=source.Size())throw std::runtime_error("Missing control-flow body");
        const size_t line=position++;N_Cursor in(source.CachedLine(line));std::string token=peek(in);Statement s(Empty,(int)line+1);
        if(token.empty()||token=="#"||line==header)return add(std::move(s));
        take(in);
        if(token=="##"){
            position=source.StatementEnd(line);return add(std::move(s));
        }
        if(token=="("){
            const size_t end=source.StatementEnd(line);s.kind=Block;
            while(position+1<end)s.children.push_back(statement());
            if(position+1!=end)throw std::runtime_error("Inconsistent block boundary");position=end;return add(std::move(s));
        }
        if(token=="Var"){
            std::string type=take(in);auto found=types.find(type);if(found==types.end())throw std::runtime_error("Variable type expected");
            s.kind=Declare;
            while(!peek(in).empty()){
                Statement decl(Declare,(int)line+1);decl.type=found->second;decl.name=take(in);
                if(decl.name=="@"){decl.name=take(in);decl.expressions=indices(in);}
                s.children.push_back(add(std::move(decl)));
            }
            return add(std::move(s));
        }
        if(token=="Assign"){s.kind=Assign;s.expressions.push_back(reference(in));s.expressions.push_back(expression(in));}
        else if(token=="-"){s.kind=Evaluate;s.expressions.push_back(expression(in));}
        else if(token=="If"||token=="Else"||token=="While"||token=="For"){
            s.kind=token=="If"?If:token=="Else"?Else:token=="While"?While:For;
            if(s.kind==If||s.kind==While)s.expressions.push_back(expression(in));
            if(s.kind==For){
                while(!peek(in).empty()){
                    std::string field=take(in);
                    if(field=="Vf")s.name=take(in);
                    else {int f=field=="Sf"?0:field=="Ef"?1:field=="Step"?2:-1;
                        if(f<0)throw std::runtime_error("Unknown For field: "+field);s.fields.push_back(f);s.expressions.push_back(expression(in));}
                }
            }
            position=source.NextStatement(position);s.children.push_back(statement());
        }
        else if(token=="Gap")s.kind=Gap;
        else if(token=="Break")s.kind=Break;
        else if(token=="Exit")s.kind=Exit;
        else throw std::runtime_error("Unknown statement: "+token);
        // The recovered interpreter ignores trailing tokens in these statements.
        return add(std::move(s));
    }
public:
    Parser(const std::string& path,const N_Read& input):source(input),position(0),header(ReadHeader(input).line),depth(0){program.source=path;program.origin=AbsolutePath(path);}
    Program parse(){
        try{while(position<source.Size())program.roots.push_back(statement());}
        catch(const std::exception& e){throw std::runtime_error(program.source+":"+std::to_string(position)+": "+e.what());}
        return std::move(program);
    }
};
Program Parse(const std::string& path,const N_Read& source){return IsPrefix(source)?ParsePrefix(path,source):Parser(path,source).parse();}

// A deliberately small x86 emitter. Generated code contains direct expression
// calls and native branches; it has no opcode dispatch loop or source parser.
class X86 {
    Program& program;
    std::vector<unsigned char> code;
    std::vector<size_t> labels;
    struct Fixup {size_t at;int target;};
    std::vector<Fixup> fixups;
    std::vector<int> expr_labels,statement_labels;
    int error_label,return_label;
    void byte(unsigned char b){code.push_back(b);}
    void word(unsigned int v){for(int i=0;i<4;++i)byte((unsigned char)(v>>(8*i)));}
    int label(){labels.push_back((size_t)-1);return (int)labels.size()-1;}
    void bind(int id){labels.at(id)=code.size();}
    void relative(int id){Fixup f={code.size(),id};fixups.push_back(f);word(0);}
    void jump(int id){byte(0xe9);relative(id);}
    void je(int id){byte(0x0f);byte(0x84);relative(id);}
    void jne(int id){byte(0x0f);byte(0x85);relative(id);}
    void propagate(){cmp(1);jne(return_label);}
    void clean_scope(){eax_slot(12);helper(LeaveScope);byte(0x8b);byte(0x44);byte(0x24);byte(12);}
    void failed(){byte(0x85);byte(0xc0);je(error_label);}
    void cmp(int value){byte(0x83);byte(0xf8);byte((unsigned char)value);}
    void context(){byte(0x89);byte(0x1c);byte(0x24);} // mov [esp],ebx
    void slot(int offset,int value){byte(0xc7);byte(0x44);byte(0x24);byte((unsigned char)offset);word(value);}
    void eax_slot(int offset){byte(0x89);byte(0x44);byte(0x24);byte((unsigned char)offset);}
    void helper(Api id,int a=0,int b=0,bool incoming=false){
        context();slot(4,a);
        if(incoming){byte(0x8b);byte(0x45);byte(0x0c);eax_slot(8);}else slot(8,b);
        byte(0x8b);byte(0x03); // mov eax,[ebx] (named helper table)
        byte(0xff);byte(0x90);word(id*4);failed();
    }
    void call(int target,int expected=0,bool dynamic=false){
        context();if(dynamic)eax_slot(4);else slot(4,expected);
        byte(0xe8);relative(target);failed();
    }
    void decoded_expected(){byte(0x2d);word(128);} // sub eax,128
    void start(int id){
        bind(id);error_label=label();return_label=label();
        byte(0x55);byte(0x89);byte(0xe5);byte(0x53); // push ebp;mov ebp,esp;push ebx
        byte(0x83);byte(0xe4);byte(0xf0);byte(0x83);byte(0xec);byte(0x10); // align outgoing stack
        byte(0x8b);byte(0x5d);byte(0x08); // mov ebx,[ebp+8]
    }
    void result(int value){byte(0xb8);word(value);jump(return_label);}
    void end(){
        result(1);bind(error_label);byte(0x31);byte(0xc0);bind(return_label);
        byte(0x8d);byte(0x65);byte(0xfc);byte(0x5b);byte(0x5d);byte(0xc3);
    }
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
            case Gap:helper(SetGap);break;
            case Break:helper(SetBreak);break;
            case Block:
                helper(EnterBlock);for(int child:s.children)call(statement_labels[child]);helper(LeaveScope);break;
            case Declare:
                if(s.name.empty()){for(int child:s.children)call(statement_labels[child]);}
                else{for(int e:s.expressions)call(expr_labels[e]);helper(DeclareVariable,id);}break;
            case Assign:
                call(expr_labels[s.expressions.at(0)],-100);helper(BeginAssignment);decoded_expected();
                call(expr_labels[s.expressions.at(1)],0,true);helper(AssignVariable);break;
            case Evaluate:call(expr_labels[s.expressions.at(0)]);helper(Discard);break;
            case If:case Else:{
                if(s.kind==If){call(expr_labels[s.expressions.at(0)]);helper(TestIf);}else helper(TestElse);
                cmp(1);int after=label();je(after);call(statement_labels[s.children.at(0)]);bind(after);break;
            }
            case For:{
                helper(BeginFor,id);for(size_t i=0;i<s.expressions.size();++i){call(expr_labels[s.expressions[i]]);helper(SetForField,s.fields.at(i));}
                if(s.type==N_INT){
                    helper(EnterLoop);int again=label(),advance=label(),after=label();bind(again);helper(SetLine,id);helper(TestFor);cmp(1);je(after);
                    call(statement_labels[s.children.at(0)]);cmp(4);je(after);cmp(5);je(advance);cmp(1);je(advance);
                    eax_slot(12);helper(EndFor);byte(0x8b);byte(0x44);byte(0x24);byte(12);jump(return_label);
                    bind(advance);helper(AdvanceFor);jump(again);bind(after);helper(EndFor);break;
                }
                helper(EnterLoop);int again=label(),after=label();bind(again);helper(SetLine,id);helper(TestFor);cmp(1);je(after);
                call(statement_labels[s.children.at(0)]);helper(AdvanceFor);cmp(1);je(after);jump(again);bind(after);helper(EndFor);break;
            }
            case While:{
                helper(EnterLoop);int again=label(),after=label();bind(again);
                helper(SetLine,id);call(expr_labels[s.expressions.at(0)]);helper(TestCondition,id);cmp(1);je(after);
                call(statement_labels[s.children.at(0)]);helper(TestBreak);cmp(1);je(after);jump(again);bind(after);helper(LeaveScope);break;
            }
            default:throw std::runtime_error("Unsupported statement");
        }
        bind(skip);end();
    }
public:
    explicit X86(Program& p):program(p){
        for(size_t i=0;i<p.expressions.size();++i)expr_labels.push_back(label());
        for(size_t i=0;i<p.statements.size();++i)statement_labels.push_back(label());
    }
    void generate(){
        int entry=label();start(entry);int done=label();
        for(int root:program.roots){call(statement_labels[root]);cmp(2);je(done);}
        result(1);bind(done);result(2);end();
        for(size_t i=0;i<program.expressions.size();++i)expression((int)i);
        for(size_t i=0;i<program.statements.size();++i)statement((int)i);
        if(code.size()>(size_t)INT_MAX)throw std::runtime_error("Native image exceeds x86 relative addressing");
        for(const Fixup& f:fixups){if(labels.at(f.target)==(size_t)-1)throw std::runtime_error("Unbound native label");
            unsigned int delta=(unsigned int)(labels[f.target]-(f.at+4));for(int i=0;i<4;++i)code[f.at+i]=(unsigned char)(delta>>(8*i));}
        program.entry=(unsigned int)labels[entry];for(UserFunction& f:program.user_functions)f.entry=(unsigned int)labels.at(statement_labels.at(f.body));program.code.swap(code);
    }
};
void Generate(Program& program){X86(program).generate();}
}
int CompileAndRun(const std::string& path,const N_Read& source){
    native::Program program=native::Parse(path,source);if(compile_dll&&program.module_name.empty())throw std::runtime_error("--dll requires a Prefix script with Library declaration");native::Generate(program);
    HMODULE module=GetModuleHandleA(NULL);HRSRC resource=FindResourceA(module,MAKEINTRESOURCEA(program.module_name.empty()?101:102),RT_RCDATA);
    if(!resource)throw std::runtime_error("Missing built-in native runtime template; rebuild the complete project");
    HGLOBAL loaded=LoadResource(module,resource);DWORD size=SizeofResource(module,resource);
    const unsigned char* image=static_cast<const unsigned char*>(LockResource(loaded));
    if(!image||!size)throw std::runtime_error("Cannot read built-in native runtime template");
    return PublishAndRun(path,program,image,size,!compile_only);
}
