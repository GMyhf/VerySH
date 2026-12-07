// VerySh 主解释器恢复工程：保留原类名、前缀表达式及按行执行方式。

// 本文件是依据二进制行为整理的源码，不是找回的原始 main.cpp。

#include "verysh.h"

#include <cmath>
#include <climits>
#include <csignal>

#include "native.h"

#include "objects.h"

#include "../include/io_abi.h"

#include "package.h"

#include "docs.h"



std::map<std::string,funcstru> functions;

std::map<std::string,int> keywords,operators,constants,types;
std::map<std::string,unsigned> function_effects;
void RegisterFunctionEffects(std::string name,unsigned effects){
    if(!functions.count(name))throw std::runtime_error("Effects require a registered function: "+name);
    function_effects[name]=effects;++function_generation;
}

static std::vector<HMODULE> libraries;

static std::map<HMODULE,std::string> library_names;

static std::string FunctionLibrary(Func function){

    if(!registering_library.empty())return registering_library;

    return std::string();

}

unsigned long function_generation=0;

bool initial_compile_mode=false;



double N_Value::number() const {

    if((type>=6&&type!=N_LONG)||type==0)throw std::runtime_error("Object is not a numeric value");

    switch(type){case N_BOOL:return b;case N_CHAR:return c;case N_INT:return i;case N_DOUBLE:return d;case N_LONG:return (double)l;}

    throw std::runtime_error("Numeric value expected");

}

N_Value N_Value::long_integer(long long x){N_Value v(N_LONG);v.l=x;return v;}
N_Value N_Value::integer(int x){N_Value v(N_INT);v.i=x;return v;}

N_Value N_Value::real(double x){N_Value v(N_DOUBLE);v.d=x;return v;}

N_Value N_Value::boolean(bool x){N_Value v(N_BOOL);v.b=x;return v;}

N_Value N_Value::string(std::string x){N_Value v(N_STRING);v.s=std::move(x);return v;}

N_Value N_Value::convert(int t) const {

    if(t==127){N_Value v=IsStructValue(*this)?ObjectConvert(*this,type):*this;v.dynamic=true;return v;}
    if((t>=6&&t!=N_LONG)||(type>=6&&type!=N_LONG)||type==0){N_Value v=ObjectConvert(*this,t);v.dynamic=false;return v;}
    if(t==type){N_Value v=*this;v.dynamic=false;return v;}
    if(t==N_LONG){auto v=long_integer((long long)number());v.external=external;return v;}

    if(t==type){N_Value v=*this;v.dynamic=false;return v;}

    if(t==N_STRING){auto v=string(text());v.external=external;return v;}

    double n=number();N_Value result(t);

    switch(t){case N_BOOL:result.b=n!=0;break;case N_CHAR:result.c=(signed char)(int)n;break;

    case N_INT:result.i=(int)n;break;case N_DOUBLE:result.d=n;break;default:throw std::runtime_error("Invalid type");}

    result.external=external;return result;

}

void* N_Value::pointer(){

    switch(type){case N_BOOL:return &b;case N_CHAR:return &c;case N_INT:return &i;case N_DOUBLE:return &d;case N_STRING:return &s;case N_LONG:return &l;}

    throw std::runtime_error("Invalid value storage");

}

std::string N_Value::text() const {

    if((type>=6&&type!=N_LONG)||type==0)return ObjectText(*this);

    std::ostringstream out;

    switch(type){case N_BOOL:return b?"True":"False";case N_CHAR:return std::string(1,c);

    case N_INT:return std::to_string(i);case N_DOUBLE:out<<d;break;case N_STRING:return s;case N_LONG:return std::to_string(l);}

    return out.str();

}

int SignatureType(char c){

    switch(std::tolower((unsigned char)c)){case 'b':return N_BOOL;case 'c':return N_CHAR;case 'i':return N_INT;case 'd':return N_DOUBLE;case 's':return N_STRING;case 'l':return N_LONG;case 'a':return 127;}

    throw std::runtime_error("Invalid plugin signature type");

}

void Create_func(std::string name,std::string signature,Func function){

    if(signature.empty()||!function)throw std::runtime_error("Invalid plugin registration: "+name);

    funcstru f;f.function=function;std::vector<int> parameters;f.result_type=SignatureType(signature[0]);

    for(size_t i=1;i<signature.size();++i){int t=SignatureType(signature[i]);parameters.push_back(std::isupper((unsigned char)signature[i])?-t:t);}

    f.parameters=std::make_shared<const std::vector<int> >(std::move(parameters));ForgetFunctionDocument(name,FunctionLibrary(function));functions[name]=f;function_effects.erase(name);++function_generation;

}

bool LoadDll(void* a[],void* result){

    const std::string name=*static_cast<std::string*>(a[0]);

    std::string path=PluginPath(name);

    HMODULE dll=NULL;

    // A compiled script DLL can carry its own packed io dependency. Reuse the

    // same compatible io implementation across modules so its input prefetch buffer is shared.

    if(CanonicalLibrary(name)=="io"){
        HMODULE existing=vsh::loaded_library(std::string("io")+vsh::library_suffix());if(existing){using IoVersion=unsigned(__cdecl*)();auto version=reinterpret_cast<IoVersion>(vsh::symbol(existing,"VeryShIoVersion"));if(version&&version()==VeryShIoAbiVersion())dll=existing;else vsh::close_library(existing);}
    }
    if(!dll)dll=vsh::open_library(path);

    if(!dll)throw std::runtime_error("Cannot load "+path+": "+vsh::library_error());

    Initfunc init=reinterpret_cast<Initfunc>(vsh::symbol(dll,"dllinit"));

    if(!init){vsh::close_library(dll);throw std::runtime_error("Missing dllinit: "+path);}

    libraries.push_back(dll);library_names[dll]=CanonicalLibrary(name);

    struct RegistrationScope {std::string previous;RegistrationScope(const std::string& name):previous(registering_library){registering_library=name;}~RegistrationScope(){registering_library=previous;}} scope(CanonicalLibrary(name));

    init(Create_func);
    Initeffects effects=reinterpret_cast<Initeffects>(vsh::symbol(dll,"dlleffects"));if(effects)effects(RegisterFunctionEffects);

    Initconstants constant_registration=reinterpret_cast<Initconstants>(vsh::symbol(dll,"dllconstants"));if(constant_registration)constant_registration(RegisterLibraryConstant);

    Initdoc documentation=reinterpret_cast<Initdoc>(vsh::symbol(dll,"dlldoc"));if(documentation)documentation(RegisterDocument);

    *static_cast<bool*>(result)=false;return false;

}

void CloseDlls(){

    functions.clear();function_effects.clear();

    for(size_t i=libraries.size();i>0;--i){

        // The graphics module must stop its window thread before being unloaded.

        Func close=reinterpret_cast<Func>(vsh::symbol(libraries[i-1],"Eeg"));

        if(close){bool result=false;close(NULL,&result);}

        if(!vsh::close_library(libraries[i-1]))throw std::runtime_error("Plugin unload failed; extracted files retained");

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

    for(int i=0;i<5;++i)types[names2[i]]=i+1;types["Long"]=N_LONG;types["Any"]=127;

    const char* op[]={"+","-","*","/","%","&","|","^",">",">=","<","<=","==","!=","&&","||","!","Random"};

    for(int i=0;i<18;++i)operators[op[i]]=i+1;

    constants["ENTER"]=13;constants["CTRL"]=17;constants["SHIFT"]=16;constants["BACK"]=8;

    // These names occur in a separate original keyword table. In a numeric

    // expression the shipped interpreter reads them as zero.

    constants["Ao"]=0;constants["kDown"]=0;constants["kUp"]=0;

    for(char c='A';c<='Z';++c)constants[std::string("k")+c]=c;

}



// Source lines retain positions for diagnostics and header parsing.

void N_Read::CreateRead(std::istream& input){

    lines.clear();std::string line;

    while(std::getline(input,line)){if(lines.empty()&&line.compare(0,3,"\xef\xbb\xbf")==0)line.erase(0,3);if(!line.empty()&&line.back()=='\r')line.pop_back();lines.push_back(N_SourceLine(line));}

}

const std::string& N_Read::Line(size_t p) const {return lines.at(p).text;}

std::string N_Read::First(size_t p) const {N_Cursor in(lines.at(p));std::string word;in>>word;return word;}

size_t N_Read::StatementEnd(size_t p) const {

    size_t end=p+1;if(First(p)=="##")while(end<Size()&&First(end++)!="##"){}return end;

}

void N_Var::Create_var(const std::string& name,int type,int space,const std::vector<int>& dimensions){

    ++revision;varstru v;v.type=type;v.space=space;v.dimensions=dimensions;size_t count=1;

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

N_Value* N_Var::ResolveVar(const std::string& name,int space,const std::vector<int>& indices,bool expression_form){
    for(int i=space;i>=0;--i){
        if(!visible(i)||(size_t)i>=variables.size())continue;auto f=variables[i].find(name);if(f==variables[i].end())continue;
        varstru& v=f->second;bool array=!v.dimensions.empty();
        if(expression_form&&array!=!indices.empty())throw std::runtime_error(array?"Expected [":"Unexpected array index");
        if(v.alias){if(!indices.empty())throw std::runtime_error("Captured value is not an array");return v.alias;}
        if(indices.size()!=v.dimensions.size())throw std::runtime_error("Array index count: "+name);
        size_t offset=0;
        for(size_t j=0;j<indices.size();++j){
            if(indices[j]<0||indices[j]>=v.dimensions[j])throw std::runtime_error("Array index out of range: "+name);
            offset=offset*v.dimensions[j]+indices[j];
        }
        return &v.values.at(offset);
    }
    return nullptr;
}

N_Value& N_Var::GetVar(const std::string& name,int space,const std::vector<int>& indices){
    N_Value* value=ResolveVar(name,space,indices,false);if(!value)throw std::runtime_error("Unknown variable: "+name);return *value;
}

void N_Var::EraseSpace(int space){

    ++revision;if((size_t)space<variables.size())variables[space].clear();

}



N_Poccess::N_Poccess(){

    level_create(1,0);std::vector<int> none;

    Create_var("True",N_BOOL,0,none);GetVar("True",0,none)=N_Value::boolean(true);

    Create_var("False",N_BOOL,0,none);GetVar("False",0,none)=N_Value::boolean(false);

}

N_Value ApplyBinary(int operation,const N_Value& left,const N_Value& right){
        if(left.type==N_STRING||right.type==N_STRING){
            if(left.type!=N_STRING||right.type!=N_STRING||(operation!=13&&operation!=14))throw std::runtime_error("String comparison requires two Strings and == or !=");
            return N_Value::boolean(operation==13?left.s==right.s:left.s!=right.s);
        }


        if((left.type>=6&&left.type!=N_LONG)||(right.type>=6&&right.type!=N_LONG)||left.type==0||right.type==0){if(operation!=13&&operation!=14)throw std::runtime_error("Only == and != are supported for objects");bool equal=ObjectEqual(left,right);return N_Value::boolean(operation==13?equal:!equal);}

        if((left.type==N_LONG||right.type==N_LONG)&&left.type!=N_DOUBLE&&right.type!=N_DOUBLE){
            long long a=left.type==N_LONG?left.l:(long long)left.number(),b=right.type==N_LONG?right.l:(long long)right.number();
            if(operation>=9&&operation<=16){bool result=operation==9?a>b:operation==10?a>=b:operation==11?a<b:operation==12?a<=b:operation==13?a==b:operation==14?a!=b:operation==15?(a!=0&&b!=0):(a!=0||b!=0);return N_Value::boolean(result);}
            if((operation==4||operation==5)&&b==0)throw std::runtime_error("Division by zero");
            if((operation==4||operation==5)&&a==LLONG_MIN&&b==-1)throw std::runtime_error("Long overflow");
            unsigned long long x=(unsigned long long)a,y=(unsigned long long)b;long long result=operation==1?(long long)(x+y):operation==2?(long long)(x-y):operation==3?(long long)(x*y):operation==4?a/b:operation==5?a%b:operation==6?(a&b):operation==7?(a|b):(a^b);return N_Value::long_integer(result);
        }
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

        int promoted=(left.type==N_DOUBLE||right.type==N_DOUBLE)?N_DOUBLE:std::max(left.type,right.type);

        double result=operation==1?a+b:operation==2?a-b:operation==3?a*b:a/b;

        N_Value out(promoted);switch(promoted){case N_BOOL:out.b=result!=0;break;case N_CHAR:out.c=(signed char)(int)result;break;case N_INT:out.i=(int)result;break;case N_DOUBLE:out.d=result;break;default:throw std::runtime_error("Invalid type");}return out;

}

int BuildRequest(const std::string&,const std::string&);
int ExportCommand(int,char**);
int main(int argc,char** argv){

    int result=1;

    try{

#ifdef _WIN32
        SetConsoleCP(CP_UTF8);SetConsoleOutputCP(CP_UTF8);
#else
        std::signal(SIGPIPE,SIG_IGN);
#endif
        initk();initfunc();SetRuntimeArguments(argc,argv,1);

        if(RunEmbedded(result))return result;

#ifndef VERYSH_RUNTIME_ONLY
        if(argc==4&&std::string(argv[1])=="--build-request")return BuildRequest(argv[2],argv[3]);
        if(argc>=4&&std::string(argv[1])=="--export")return ExportCommand(argc,argv);

        if(argc==1||(argc==2&&std::string(argv[1])=="--repl")){result=RunRepl();CloseDlls();return result;}

        if(argc==2&&(std::string(argv[1])=="--v"||std::string(argv[1])=="-v")){

            std::cout<<"版本-1.-1.-1，开发者:Very123456\n";return 0;

        }

        if(argc>=2&&std::string(argv[1])=="--help"){

            if(argc>4)throw std::runtime_error("Usage: vwtcc --help [library [function]]");

            if(argc>=3&&(argc==4||!HasCoreHelpTopic(argv[2]))){N_Value name=N_Value::string(argv[2]),value(N_BOOL);void* a[]={name.pointer()};LoadDll(a,value.pointer());}

            std::cout<<(argc==2?std::string("Usage: vwtcc [--repl] | [--compile-only | --dll] script.verysh\nHelp: vwtcc --help [library [function]]\n")+FormatHelp("syntax")+FormatHelp(""):FormatHelp(argv[argc==4?3:2]));

            CloseDlls();return 0;

        }

        if(argc==3&&(std::string(argv[1])=="--compile-only"||std::string(argv[1])=="--dll")){compile_only=true;bool dll=std::string(argv[1])=="--dll";compile_dll=dll;argv[1]=argv[2];argc=2;if(dll)initial_compile_mode=true;}

        if(argc<2){std::cout<<"Usage: vwtcc [--repl] | [--compile-only | --dll] script.verysh\n";return argc==1?0:1;}

        {bool dll_mode=initial_compile_mode;SetRuntimeArguments(argc,argv,2);std::ifstream input(argv[1]);if(!input)throw std::runtime_error(std::string("Cannot open script: ")+argv[1]);N_Read source;source.CreateRead(input);initial_compile_mode=dll_mode||ReadHeader(source).enabled;if(compile_only&&!initial_compile_mode)throw std::runtime_error("--compile-only requires Compile True after Prefix");if(initial_compile_mode&&!native::DebugRequested())result=CompileAndRun(argv[1],source);else{native::Program p=native::ParsePrefix(argv[1],source);native::Generate(p);result=native::Execute(p);}}

#else

        throw std::runtime_error("Missing compiled program payload");

#endif

    }catch(const std::exception& e){std::cerr<<e.what()<<"\n";}

    try{CloseDlls();}catch(const std::exception& e){std::cerr<<e.what()<<"\n";result=1;}

    return result;

}

