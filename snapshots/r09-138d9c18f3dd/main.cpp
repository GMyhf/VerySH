// VerySh 主解释器恢复工程：保留原类名、前缀表达式及按行执行方式。
// 本文件是依据二进制行为整理的源码，不是找回的原始 main.cpp。
#include "verysh.h"
#include <cmath>
#include "native.h"
#include "objects.h"
#include "io_abi.h"
#include "package.h"
#include "docs.h"

std::map<std::string,funcstru> functions;
std::map<std::string,int> keywords,operators,constants,types;
static std::vector<HMODULE> libraries;
static std::map<HMODULE,std::string> library_names;
static std::string FunctionLibrary(Func function){
    if(!registering_library.empty())return registering_library;
    HMODULE module=NULL;
    if(GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,reinterpret_cast<LPCSTR>(function),&module)){
        auto owner=library_names.find(module);if(owner!=library_names.end())return owner->second;
    }
    return std::string();
}
unsigned long function_generation=0;
bool initial_compile_mode=false;

double N_Value::number() const {
    if(type>=6||type==0)throw std::runtime_error("Object is not a numeric value");
    switch(type){case N_BOOL:return b;case N_CHAR:return c;case N_INT:return i;case N_DOUBLE:return d;}
    throw std::runtime_error("Numeric value expected");
}
N_Value N_Value::integer(int x){N_Value v(N_INT);v.i=x;return v;}
N_Value N_Value::real(double x){N_Value v(N_DOUBLE);v.d=x;return v;}
N_Value N_Value::boolean(bool x){N_Value v(N_BOOL);v.b=x;return v;}
N_Value N_Value::string(const std::string& x){N_Value v(N_STRING);v.s=x;return v;}
N_Value N_Value::convert(int t) const {
    if(t>=6||type>=6||type==0)return ObjectConvert(*this,t);
    if(t==type)return *this;
    if(t==N_STRING)return string(text());
    double n=number();N_Value result(t);
    switch(t){case N_BOOL:result.b=n!=0;break;case N_CHAR:result.c=(signed char)(int)n;break;
    case N_INT:result.i=(int)n;break;case N_DOUBLE:result.d=n;break;default:throw std::runtime_error("Invalid type");}
    return result;
}
void* N_Value::pointer(){
    switch(type){case N_BOOL:return &b;case N_CHAR:return &c;case N_INT:return &i;case N_DOUBLE:return &d;case N_STRING:return &s;}
    throw std::runtime_error("Invalid value storage");
}
std::string N_Value::text() const {
    if(type>=6||type==0)return ObjectText(*this);
    std::ostringstream out;
    switch(type){case N_BOOL:return b?"True":"False";case N_CHAR:out<<(char)c;break;
    case N_INT:out<<i;break;case N_DOUBLE:out<<d;break;case N_STRING:return s;}
    return out.str();
}
void Create_func(std::string name,std::string signature,Func function){
    if(signature.empty()||!function)throw std::runtime_error("Invalid plugin registration: "+name);
    funcstru f;f.function=function;std::vector<int> parameters;f.result_type=SignatureType(signature[0]);
    for(size_t i=1;i<signature.size();++i){int t=SignatureType(signature[i]);parameters.push_back(std::isupper((unsigned char)signature[i])?-t:t);}
    f.parameters=std::make_shared<const std::vector<int> >(std::move(parameters));ForgetFunctionDocument(name,FunctionLibrary(function));functions[name]=f;++function_generation;
}
bool LoadDll(void* a[],void* result){
    const std::string name=*static_cast<std::string*>(a[0]);
    std::string path=PluginPath(name);
    HMODULE dll=NULL;
    // A compiled script DLL can carry its own packed io dependency. Reuse the
    // same compatible io implementation across modules so its input prefetch buffer is shared.
    if(CanonicalLibrary(name)=="io"){
        HMODULE existing=GetModuleHandleA("io.dll");char existing_path[32768];DWORD length=0;
        if(existing&&(length=GetModuleFileNameA(existing,existing_path,sizeof(existing_path)))>0&&length<sizeof(existing_path)){
            typedef unsigned (__cdecl *IoVersion)();IoVersion version=reinterpret_cast<IoVersion>(GetProcAddress(existing,"VeryShIoVersion"));
            if((version&&version()==VeryShIoAbiVersion())||ReadBytes(path)==ReadBytes(existing_path))dll=LoadLibraryA(existing_path);
        }
    }
    if(!dll)dll=packed_library_request?LoadLibraryExA(path.c_str(),NULL,LOAD_WITH_ALTERED_SEARCH_PATH):LoadLibraryA(path.c_str());
    if(!dll)throw std::runtime_error("Cannot load "+path+" (Windows error "+std::to_string(GetLastError())+")");
    Initfunc init=reinterpret_cast<Initfunc>(GetProcAddress(dll,"dllinit"));
    if(!init){FreeLibrary(dll);throw std::runtime_error("Missing dllinit: "+path);}
    libraries.push_back(dll);library_names[dll]=CanonicalLibrary(name);
    struct RegistrationScope {std::string previous;RegistrationScope(const std::string& name):previous(registering_library){registering_library=name;}~RegistrationScope(){registering_library=previous;}} scope(CanonicalLibrary(name));
    init(Create_func);
    Initconstants constant_registration=reinterpret_cast<Initconstants>(GetProcAddress(dll,"dllconstants"));if(constant_registration)constant_registration(RegisterLibraryConstant);
    Initdoc documentation=reinterpret_cast<Initdoc>(GetProcAddress(dll,"dlldoc"));if(documentation)documentation(RegisterDocument);
    *static_cast<bool*>(result)=false;return false;
}
void CloseDlls(){
    functions.clear();
    for(size_t i=libraries.size();i>0;--i){
        // The graphics module must stop its window thread before being unloaded.
        Func close=reinterpret_cast<Func>(GetProcAddress(libraries[i-1],"Eeg"));
        if(close){bool result=false;close(NULL,&result);}
        if(!FreeLibrary(libraries[i-1]))throw std::runtime_error("Plugin unload failed; extracted files retained");
        library_names.erase(libraries[i-1]);libraries.pop_back();
    }
    libraries.clear();++function_generation;ClearDocuments();CleanupPackedLibraries();
}
void initfunc(){Create_func("Load","bs",LoadDll);RegisterHelpFunctions();RegisterRuntimeFunctions();}
void initk(){
    const char* names[]={"Assign","Var","Exit","For","If","Else","While","Gap","Break"};
    for(int i=0;i<9;++i)keywords[names[i]]=i+1;
    keywords["#"]=-1;keywords["##"]=-2;keywords["("]=-3;keywords[")"]=-4;
    const char* names2[]={"Bool","Char","Int","Double","String"};
    for(int i=0;i<5;++i)types[names2[i]]=i+1;
    const char* op[]={"+","-","*","/","%","&","|","^",">",">=","<","<=","==","!=","&&","||","!","Random"};
    for(int i=0;i<18;++i)operators[op[i]]=i+1;
    constants["ENTER"]=13;constants["CTRL"]=17;constants["SHIFT"]=16;constants["BACK"]=8;
    // These names occur in a separate original keyword table. In a numeric
    // expression the shipped interpreter reads them as zero.
    constants["Ao"]=0;constants["kDown"]=0;constants["kUp"]=0;
    for(char c='A';c<='Z';++c)constants[std::string("k")+c]=c;
}

// N_Read: original line-oriented execution, without introducing an AST/compiler.
void N_Read::CreateRead(std::istream& input){
    lines.clear();statement_ends.clear();position=0;std::string line;
    while(std::getline(input,line)){if(!line.empty()&&line.back()=='\r')line.pop_back();lines.push_back(N_SourceLine(line));}
}
const std::string& N_Read::Line(size_t p) const {return lines.at(p).text;}
std::string N_Read::First(size_t p) const {N_Cursor in(lines.at(p));std::string word;in>>word;return word;}
size_t N_Read::NextStatement(size_t p) const {
    while(p<Size()){std::string token=First(p);if(!token.empty()&&token!="#")break;++p;}return p;
}
size_t N_Read::StatementEnd(size_t p) const {
    if(p>=lines.size())return lines.size();
    if(statement_ends.empty())statement_ends.assign(lines.size(),(size_t)-1);
    if(statement_ends[p]!=(size_t)-1)return statement_ends[p];
    const std::string token=First(p);size_t end=p+1;
    if(token=="##"){
        while(end<Size()&&First(end++)!="##"){}
    }else if(token=="("){
        int depth=1;
        for(size_t i=p+1;i<lines.size();++i){
            std::string t=First(i);
            if(t=="##"){i=StatementEnd(i)-1;continue;}
            if(t=="(")++depth;
            else if(t==")"&&!--depth){end=i+1;break;}
        }
        if(depth)throw std::runtime_error("Unclosed block");
    }else if(token=="For"||token=="While"||token=="If"||token=="Else")end=StatementEnd(NextStatement(p+1));
    statement_ends[p]=end;return end;
}
void N_Var::Create_var(const std::string& name,int type,int space,const std::vector<int>& dimensions){
    varstru v;v.type=type;v.space=space;v.dimensions=dimensions;size_t count=1;
    for(size_t i=0;i<dimensions.size();++i){
        if(dimensions[i]<1||count>v.values.max_size()/dimensions[i])throw std::runtime_error("Invalid array dimensions");
        count*=dimensions[i];
    }
    v.values.assign(count,N_Value(type));if(variables.size()<=(size_t)space)variables.resize(space+1);variables[space][name]=std::move(v);
}
bool N_Var::Is_var(const std::string& name,int space)const{
    for(int i=space;i>=0;--i)if(visible(i)&&(size_t)i<variables.size()&&variables[i].count(name))return true;return false;
}
bool N_Var::Is_array(const std::string& name,int space)const{
    for(int i=space;i>=0;--i){if(!visible(i)||(size_t)i>=variables.size())continue;auto f=variables[i].find(name);if(f!=variables[i].end())return !f->second.dimensions.empty();}
    throw std::runtime_error("Unknown variable: "+name);
}
N_Value& N_Var::GetVar(const std::string& name,int space,const std::vector<int>& indices){
    for(int i=space;i>=0;--i){
        if(!visible(i)||(size_t)i>=variables.size())continue;auto f=variables[i].find(name);if(f==variables[i].end())continue;
        varstru& v=f->second;
        if(indices.size()!=v.dimensions.size())throw std::runtime_error("Array index count: "+name);
        size_t offset=0;
        for(size_t j=0;j<indices.size();++j){
            if(indices[j]<0||indices[j]>=v.dimensions[j])throw std::runtime_error("Array index out of range: "+name);
            offset=offset*v.dimensions[j]+indices[j];
        }
        return v.values.at(offset);
    }
    throw std::runtime_error("Unknown variable: "+name);
}
void N_Var::EraseSpace(int space){
    if((size_t)space<variables.size())variables[space].clear();
}

N_Poccess::N_Poccess():compile_header((size_t)-1){
    level_create(1,0);std::vector<int> none;
    Create_var("True",N_BOOL,0,none);GetVar("True",0,none)=N_Value::boolean(true);
    Create_var("False",N_BOOL,0,none);GetVar("False",0,none)=N_Value::boolean(false);
}
bool N_Poccess::GetString(std::string& token,N_Cursor& input){return !(input>>token);}
std::vector<int> N_Poccess::GetXyz(N_Cursor& input){
    std::string token;if(GetString(token,input)||token!="[")throw std::runtime_error("Expected [");
    std::vector<int> indices;
    for(;;){indices.push_back((int)GetValue(input).number());if(GetString(token,input))throw std::runtime_error("Expected ]");
        if(token=="]")return indices;if(token!=",")throw std::runtime_error("Expected comma in indices");}
}
N_Value& N_Poccess::Reference(N_Cursor& input,const std::string& given){
    std::string name=given;
    if(name.empty()){if(GetString(name,input))throw std::runtime_error("Variable expected");if(name=="@"&&GetString(name,input))throw std::runtime_error("Variable expected");}
    std::vector<int> indices;if(Is_array(name,get_num()))indices=GetXyz(input);
    return GetVar(name,get_num(),indices);
}
int SignatureType(char c){
    switch(std::tolower((unsigned char)c)){case 'b':return N_BOOL;case 'c':return N_CHAR;case 'i':return N_INT;case 'd':return N_DOUBLE;case 's':return N_STRING;}
    throw std::runtime_error("Unknown plugin type");
}
N_Value N_Poccess::Call(const std::string& name,N_Cursor& input){
    const funcstru f=functions.at(name);size_t count=f.parameters->size();
    if(name=="Load"){
        std::string token;if(GetString(token,input)||token!="(")throw std::runtime_error("Expected ( after Load");
        N_Value library=GetFormatValue(N_STRING,input);bool pack=initial_compile_mode;
        if(GetString(token,input))throw std::runtime_error("Expected ) after Load");
        if(token==","){pack=GetValue(input).number()!=0;if(GetString(token,input))throw std::runtime_error("Expected ) after Load");}
        if(token!=")")throw std::runtime_error("Expected ) after Load");
        if(pack)throw std::runtime_error("DLL packing requires compile mode");
        void* args[]={library.pointer()};N_Value result(N_BOOL);LoadDll(args,result.pointer());return result;
    }
    std::vector<N_Value> storage(count);std::vector<void*> args(count);
    std::vector<N_Value*> references(count,NULL);
    std::string token;if(GetString(token,input))throw std::runtime_error("Function arguments expected: "+name);
    if(count==0){if(token=="()"){N_Value result(f.result_type);f.function(NULL,result.pointer());return result;}}
    if(token!="(")throw std::runtime_error("Expected ( after "+name);
    for(size_t i=0;i<count;++i){
        int t=std::abs((*f.parameters)[i]);
        if((*f.parameters)[i]<0){
            N_Value& ref=Reference(input);if(ref.type!=t)throw std::runtime_error("Reference parameter type mismatch");
            storage[i]=ref;references[i]=&ref;args[i]=storage[i].pointer();
        }else{storage[i]=GetFormatValue(t,input);args[i]=storage[i].pointer();}
        if(i+1<count){if(GetString(token,input)||token!=",")throw std::runtime_error("Expected comma after function argument");}
    }
    if(GetString(token,input)||token!=")")throw std::runtime_error("Expected ) after "+name);
    N_Value result(f.result_type);f.function(args.empty()?NULL:&args[0],result.pointer());
    for(size_t i=0;i<count;++i)if(references[i])*references[i]=storage[i];
    return result;
}
std::string N_Poccess::GetStringValue(N_Cursor& input){
    std::string token;if(GetString(token,input))throw std::runtime_error("String expression expected");
    if(token=="+"){std::string left=GetStringValue(input);std::string right=GetStringValue(input);return left+right;}
    if(token=="@"){N_Value& v=Reference(input);if(v.type!=N_STRING)throw std::runtime_error("String variable expected");return v.s;}
    if(token=="$")return GetValue(input).text();
    if(token=="&"){
        char c;while(input.get(c)&&c!='"'){}
        if(!input)throw std::runtime_error("Quoted string expected");
        std::string text;
        while(input.get(c)){
            if(c=='"')return text;
            if(c=='$'){
                if(!input.get(c))break;
                switch(c){case 'a':text+='\a';break;case 'b':text+='\b';break;case 'n':text+='\n';break;case 't':text+='\t';break;default:text+=c;}
            }else text+=c;
        }
        throw std::runtime_error("Unclosed quoted string");
    }
    auto function=functions.find(token);
    if(function!=functions.end()&&function->second.result_type==N_STRING)return Call(token,input).s;
    throw std::runtime_error("String expression must begin with &, @, $, or +");
}
N_Value N_Poccess::GetFormatValue(int type,N_Cursor& input){
    return type==N_STRING?N_Value::string(GetStringValue(input)):GetValue(input).convert(type);
}
N_Value N_Poccess::GetValue(N_Cursor& input){
    std::string token;if(GetString(token,input))throw std::runtime_error("Expression expected");
    if(types.count(token))return GetFormatValue(types[token],input);
    if(token=="Random")return N_Value::integer(std::rand());
    if(token=="!")return N_Value::boolean(GetValue(input).number()==0);
    if(operators.count(token)){
        N_Value left=GetValue(input);N_Value right=GetValue(input);
        return ApplyBinary(operators.at(token),left,right);
    }
    if(Is_var(token,get_num()))return Reference(input,token);
    if(constants.count(token))return N_Value::integer(constants[token]);
    if(functions.count(token))return Call(token,input);
    std::istringstream literal(token);
    if(token.find('.')!=std::string::npos){double value;if(literal>>value)return N_Value::real(value);}
    else{int value;if(literal>>value)return N_Value::integer(value);}
    throw std::runtime_error("Unknown value: "+token);
}
N_Value ApplyBinary(int operation,const N_Value& left,const N_Value& right){
        if(left.type>=6||right.type>=6||left.type==0||right.type==0){if(operation!=13&&operation!=14)throw std::runtime_error("Only == and != are supported for objects");bool equal=ObjectEqual(left,right);return N_Value::boolean(operation==13?equal:!equal);}
        double a=left.number(),b=right.number();int ai=(int)a,bi=(int)b;
        if(operation==9)return N_Value::boolean(a>b);if(operation==10)return N_Value::boolean(a>=b);
        if(operation==11)return N_Value::boolean(a<b);if(operation==12)return N_Value::boolean(a<=b);
        if(operation==13)return N_Value::boolean(a==b);if(operation==14)return N_Value::boolean(a!=b);
        if(operation==15)return N_Value::boolean(a!=0&&b!=0);if(operation==16)return N_Value::boolean(a!=0||b!=0);
        if(operation==5||operation==6||operation==7||operation==8){
            if(operation==5&&bi==0)throw std::runtime_error("Modulo by zero");
            int result=operation==5?ai%bi:operation==6?ai&bi:operation==7?ai|bi:ai^bi;return N_Value::integer(result);
        }
        if(operation==4&&b==0)throw std::runtime_error("Division by zero");
        int promoted=std::max(left.type,right.type);
        double result=operation==1?a+b:operation==2?a-b:operation==3?a*b:a/b;
        return N_Value::real(result).convert(promoted);
}
void N_Poccess::Leave(){EraseSpace(get_num());level_delete();}
int N_Poccess::pocess_(bool skip){
    if(GetPos()>=Size())return EXIT;
    size_t line=GetPos();SetPos(line+1);N_Cursor input(CachedLine(line));std::string token;if(GetString(token,input))return NORMAL;
    if(line==compile_header){std::vector<int> none;Create_var("Compile",N_BOOL,0,none);GetVar("Compile",0,none)=N_Value::boolean(initial_compile_mode);return NORMAL;}
    if(token=="#")return NORMAL;
    if(token=="##"){
        SetPos(StatementEnd(line));return NORMAL;
    }
    if(token=="("){
        level_create(1,GetPos());
        while(GetPos()<Size()&&First(GetPos())!=")"){
            int next=pocess_(skip||get_f(get_num(),1));
            (void)next; // Original blocks consume an inner Exit return value.
        }
        if(GetPos()>=Size()){Leave();throw std::runtime_error("Unclosed block");}
        SetPos(GetPos()+1);Leave();return NORMAL;
    }
    if(skip){
        if(token=="If"||token=="Else"||token=="For"||token=="While")SetPos(StatementEnd(NextStatement(GetPos())));
        return NORMAL;
    }
    if(token=="Exit")return EXIT;
    if(token=="Gap"||token=="Break"){
        int current=get_num(),loop=current;
        while(loop>=0&&levels[loop].type!=2){
            set_f(token=="Gap"?loop:current,1,true);--loop;
        }
        if(token=="Break"&&loop>=0)set_f(loop,2,true);
        return NORMAL;
    }
    if(token=="-"){GetValue(input);return NORMAL;}
    if(token=="Var"){
        std::string type,name;if(GetString(type,input)||!types.count(type))throw std::runtime_error("Variable type expected");
        while(!GetString(name,input)){
            std::vector<int> dims;if(name=="@"){if(GetString(name,input))throw std::runtime_error("Array name expected");dims=GetXyz(input);}
            Create_var(name,types[type],get_num(),dims);
        }return NORMAL;
    }
    if(token=="Assign"){
        N_Value& target=Reference(input);N_Value value=GetFormatValue(target.type,input);Change_var(target,value);return NORMAL;
    }
    if(token=="If"||token=="Else"){
        bool execute=token=="If"?GetValue(input).number()!=0:get_f(get_num(),0);
        if(token=="If")set_f(get_num(),0,!execute);
        SetPos(NextStatement(GetPos()));pocess_(!execute);return NORMAL;
    }
    if(token=="For"||token=="While"){
        const size_t body=NextStatement(GetPos()),end=StatementEnd(body);
        int start=0,finish=0,step=1;std::string variable;
        const size_t condition=input.tellg();
        if(token=="For"){
            std::string field;
            while(!GetString(field,input)){
                if(field=="Vf"){if(GetString(variable,input))throw std::runtime_error("Vf needs a variable");}
                else if(field=="Sf")start=(int)GetValue(input).number();
                else if(field=="Ef")finish=(int)GetValue(input).number();
                else if(field=="Step")step=(int)GetValue(input).number();
                else throw std::runtime_error("Unknown For field: "+field);
            }
            if(step==0)throw std::runtime_error("For Step cannot be zero");
        }
        level_create(2,body);int current=start;
        for(;;){
            bool execute;
            if(token=="For")execute=step>0?current<finish:current>finish;
            else{N_Cursor test(CachedLine(line),condition);execute=GetValue(test).number()!=0;}
            if(!execute)break;
            if(!variable.empty()){
                if(Is_array(variable,get_num()))throw std::runtime_error("Expected [");N_Value& target=GetVar(variable,get_num(),std::vector<int>());Change_var(target,N_Value::integer(current));
            }
            SetPos(body);pocess_();if(get_f(get_num(),2))break;
            if(token=="For")current+=step;
        }
        Leave();SetPos(end);return NORMAL;
    }
    throw std::runtime_error("Unknown statement: "+token);
}
void N_EXE::Start(const std::string& path){
    filename=path;std::ifstream input(path.c_str());if(!input)throw std::runtime_error("Cannot open script: "+path);CreateRead(input);
    HeaderSetting header=ReadHeader(*this);compile_header=header.line;initial_compile_mode=header.enabled;
}
int N_EXE::Exe(){
    try{while(GetPos()<Size())if(pocess_()==EXIT)break;return 0;}
    catch(const std::exception& e){std::cerr<<filename<<":"<<GetPos()<<": "<<e.what()<<"\n";return 1;}
}
int main(int argc,char** argv){
    int result=1;
    try{
        initk();initfunc();SetRuntimeArguments(argc,argv,1);
        if(RunEmbedded(result))return result;
#ifndef VERYSH_RUNTIME_ONLY
        if(argc==1||(argc==2&&std::string(argv[1])=="--repl")){result=RunRepl();CloseDlls();return result;}
        if(argc==2&&(std::string(argv[1])=="--v"||std::string(argv[1])=="-v")){
            std::cout<<"版本-1.-1.-1，开发者:Very123456\n";return 0;
        }
        if(argc>=2&&std::string(argv[1])=="--help"){
            if(argc>4)throw std::runtime_error("Usage: vwtcc --help [library [function]]");
            if(argc>=3&&std::string(argv[2])!="syntax"&&std::string(argv[2])!="language"&&std::string(argv[2])!="core"){N_Value name=N_Value::string(argv[2]),value(N_BOOL);void* a[]={name.pointer()};LoadDll(a,value.pointer());}
            std::cout<<(argc==2?std::string("Usage: vwtcc [--repl] | [--compile-only | --dll] script.verysh\nHelp: vwtcc --help [library [function]]\n")+FormatHelp("syntax")+FormatHelp(""):FormatHelp(argv[argc==4?3:2]));
            CloseDlls();return 0;
        }
        if(argc==3&&(std::string(argv[1])=="--compile-only"||std::string(argv[1])=="--dll")){compile_only=true;bool dll=std::string(argv[1])=="--dll";compile_dll=dll;argv[1]=argv[2];argc=2;if(dll)initial_compile_mode=true;}
        if(argc<2){std::cout<<"Usage: vwtcc [--repl] | [--compile-only | --dll] script.verysh\n";return argc==1?0:1;}
        {bool dll_mode=initial_compile_mode;SetRuntimeArguments(argc,argv,2);N_EXE program;program.Start(argv[1]);if(dll_mode)initial_compile_mode=true;if(compile_only&&!program.CompileRequested())throw std::runtime_error("--compile-only requires Prefix / Compile True or Var Bool Compile = True");if(program.CompileRequested())result=CompileAndRun(argv[1],program);else if(native::IsPrefix(program)){native::Program p=native::ParsePrefix(argv[1],program);native::Generate(p);result=native::Execute(p);}else result=program.Exe();}
#else
        throw std::runtime_error("Missing compiled program payload");
#endif
    }catch(const std::exception& e){std::cerr<<e.what()<<"\n";}
    try{CloseDlls();}catch(const std::exception& e){std::cerr<<e.what()<<"\n";result=1;}
    return result;
}
