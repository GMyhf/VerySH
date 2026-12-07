#include "native.h"
#include "docs.h"
#include "syntax_frontend.h"
#include "repl_editor.h"
#include <set>

namespace {
native::Program parse(const std::string& source){std::istringstream input(source);N_Read reader;reader.CreateRead(input);return native::ParsePrefix("repl.verysh",reader,true);}
bool incomplete(const std::string& message){return message.find("Unexpected end")!=std::string::npos||message.find("Missing control-flow body")!=std::string::npos||message.find("Unclosed ##")!=std::string::npos;}
bool string_expression(const native::Program& p,int id){const native::Expr& e=p.expressions.at(id);
    if(e.kind==native::String||e.kind==native::StringRef||(e.kind==native::Cast&&e.aux==N_STRING))return true;
    if(e.kind==native::Binary&&e.aux==1)return string_expression(p,e.children[0])||string_expression(p,e.children[1]);
    if(e.kind==native::UserCall)return p.user_functions.at(e.aux).type==N_STRING;
    if(e.kind==native::Call){auto f=functions.find(e.text);return f!=functions.end()&&f->second.result_type==N_STRING;}return false;
}
std::string trim(const std::string& line){size_t a=line.find_first_not_of(" \t\r\n"),b=line.find_last_not_of(" \t\r\n");return a==std::string::npos?"":line.substr(a,b-a+1);}
void help(){std::cout<<"Prefix REPL: parentheses contain lists; expressions print their value.\n"
    "Var Int X 1 | Assign X + X 1 | + X 2\n"
    "Def Int Twice ( Int N ) ( Return * N 2 ) | Call Twice ( 3 )\n"
    "Generic ( T ) ( Def T Identity ( T X ) ( Return X ) ) | Call Type Identity ( Int ) ( 3 )\n"
    "Var Type List ( Int ) Values List ( 1 2 )\n"
    "For Int I From 0 To 3 ( Do Call EchoLine ( $ I ) )\n"
    "Import Py & \"python\" | Call From From Py Json Loads ( ... )\n"
    "Var List L List ( 1 2 ) | ForEach ( Item ) L ( Do Call EchoLine ( $ Item ) )\n"
    "Try ( Throw & \"message\" ) Catch Error E ( Do Call EchoLine ( Member Message E ) )\n"
    "Generic ( T ) ( Def T Identity ( T X ) ( Return X ) ) | Call Type Identity ( Int ) ( 3 )\n"
    "Var Type List ( Int ) Values List ( 1 2 )\n"
    "Incomplete lists continue on the next line; () is empty.\n"
    ":help  commands | :syntax  language help | :abort  discard pending input\n"
    "Up/Down history (preserves draft), Tab complete; Tab twice lists matches.\n"
    ":history  list history | :clear-history  erase saved history\n"
    "Def can replace a global function; existing callers use its new definition.\n"
    ":quit / :exit / Exit  leave | EOF  leave\n"
    "io is loaded. Code/Compile/LoadArtifact work here; ThreadStart requires a script.\n";}
}
int RunRepl(){
    initial_compile_mode=false;N_Value name=N_Value::string("io"),loaded(N_BOOL);void* load_args[]={name.pointer()};LoadDll(load_args,loaded.pointer());
    const funcstru read=functions.at("TryReadLine");
#ifdef _WIN32
    DWORD mode=0,output_mode=0;bool interactive=GetConsoleMode(GetStdHandle(STD_INPUT_HANDLE),&mode)&&GetConsoleMode(GetStdHandle(STD_OUTPUT_HANDLE),&output_mode);
#else
    bool interactive=isatty(STDIN_FILENO)&&isatty(STDOUT_FILENO);
#endif
    ReplEditor editor(interactive);
    std::string source="Prefix\n",pending;native::Program program=parse(source);native::Generate(program);
    std::unique_ptr<native::Module,void(*)(native::Module*)> module(native::OpenModule(program),native::CloseModule);
    if(interactive)std::cout<<"VerySh Prefix REPL (:help for commands)\n";
    const std::set<std::string> statements={"Var","Assign","Do","If","While","For","ForEach","Try","Throw","Scope","Gap","Break","Exit","Generic","Def","Struct","Class","Import","Document","Library","Export","Nop","##"};
    for(;;){
        std::string line;bool ok=false;
        if(interactive){
            std::vector<std::string> names=native::ReplNames(module.get());
            const char* words[]={"Prefix","Return","From","To","Step","Field","Public","Private","Protected","Override","Extends","Init","New","Member","Call","Self","Base","Null","IsNull","IsA","True","False","Random",":help",":syntax",":abort",":quit",":exit",":history",":clear-history"};
            names.insert(names.end(),words,words+sizeof(words)/sizeof(words[0]));names.insert(names.end(),statements.begin(),statements.end());
            for(const auto& f:functions)names.push_back(f.first);for(const auto& c:constants)names.push_back(c.first);for(const auto& t:types)names.push_back(t.first);
            const char* additions[]={"Generic","Type","Catch","Error","List","Map","Pair","ListGet","ListSet","ListPush","ListPop","ListSize","MapGet","MapSet","MapHas","MapRemove","MapSize","Function","Func","Lambda","Code","ParseCode","Artifact","Module","Compile","EXE","DLL","Output","Target","X64","X86","Capture","Entry","LoadArtifact","Long","Any","Native","Python","Cpp","PythonObject","NativeObject","Value"};names.insert(names.end(),additions,additions+sizeof(additions)/sizeof(additions[0]));
            for(const auto& f:program.user_functions)if(!f.owner&&f.name.find("::")==std::string::npos&&f.name.find("__vshg_")==std::string::npos)names.push_back(f.name);
            for(const auto& t:program.object_types){if(t.name.find("::")==std::string::npos&&t.name.find("__vshg_")==std::string::npos)names.push_back(t.name);for(const auto& f:t.fields)names.push_back(f.name);for(const auto& m:t.methods)names.push_back(m.first);}
            if(!program.modules.empty())for(const auto& alias:program.modules[0].imports){names.push_back(alias.first);for(const auto& m:program.modules)if(m.path==alias.second)for(const auto& symbol:m.exports)names.push_back(symbol);}
            auto syntax=SyntaxTree(program.definitions);if(syntax.value("ok",false))for(const auto& node:syntax["nodes"])if(node["kind"]=="Generic"){const auto& definition=node["children"][1]["children"][0];size_t at=0;if(definition["kind"]=="Def"){while(at<definition["children"].size()&&definition["children"][at]["kind"]!="parameters")++at;if(at)--at;}if(at<definition["children"].size())names.push_back(definition["children"][at]["text"].get<std::string>());}
            std::cout<<std::flush;
            try{ok=editor.read(pending.empty()?">>> ":"... ",names,line);}catch(const std::exception& e){std::cerr<<"REPL: "<<e.what()<<"\n";continue;}
        }else{void* args[]={&line};read.function(args,&ok);}
        if(!ok){if(!pending.empty()){std::cerr<<"REPL: incomplete input at EOF\n";return 1;}break;}
        std::string command=trim(line);
        if(command==":quit"||command==":exit")break;
        if(command==":abort"){pending.clear();continue;}
        if(command==":help"){help();continue;}
        if(command==":syntax"){std::cout<<FormatHelp("syntax");continue;}
        if(command==":history"){editor.show();continue;}
        if(command==":clear-history"){editor.clear();continue;}
        if(!command.empty()&&command[0]==':'){std::cerr<<"REPL: unknown command; use :help\n";continue;}
        if(pending.empty()&&command=="Prefix")continue;
        if(pending.empty()&&(command.empty()||(command[0]=='#'&&command.compare(0,2,"##")!=0)))continue;
        pending+=line+"\n";std::istringstream first(pending);std::string token;first>>token;
        bool is_statement=statements.count(token)||(!token.empty()&&token[0]=='(');
        std::string submission=is_statement?pending:"Do Call EchoLine ( $ "+pending+" )\n";
        native::Program next;
        try{next=parse(source+submission);}catch(const std::exception& e){if(incomplete(e.what()))continue;std::cerr<<"REPL: "<<e.what()<<"\n";pending.clear();continue;}
        if(!is_statement){auto& echo=next.expressions.at(next.statements.at(next.roots.back()).expressions.at(0));int value=next.expressions.at(echo.children.at(0)).children.at(0);if(string_expression(next,value))echo.children[0]=value;}
        size_t roots=program.roots.size();
        if(!next.module_name.empty()||std::any_of(next.user_functions.begin(),next.user_functions.end(),[](const native::UserFunction& f){return f.exported;})){std::cerr<<"REPL: Library/Export require a script file\n";pending.clear();continue;}
        source+=submission;pending.clear();
        try{if(native::UpdateRepl(module.get(),std::move(next),roots)==2)break;}
        catch(const std::exception& e){std::cerr<<"REPL: "<<e.what()<<"\n";}
    }
    return 0;
}
