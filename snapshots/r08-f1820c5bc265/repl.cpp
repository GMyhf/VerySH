#include "native.h"
#include "docs.h"
#include <set>

namespace {
native::Program parse(const std::string& source){std::istringstream input(source);N_Read reader;reader.CreateRead(input);return native::ParsePrefix("repl.verysh",reader);}
bool incomplete(const std::string& message){return message.find("Unexpected end")!=std::string::npos||message.find("Missing control-flow body")!=std::string::npos||message.find("Unclosed ##")!=std::string::npos;}
bool string_expression(const native::Program& p,int id){const native::Expr& e=p.expressions.at(id);
    if(e.kind==native::String||e.kind==native::StringRef||(e.kind==native::Cast&&e.aux==N_STRING))return true;
    if(e.kind==native::Binary&&e.aux==1)return string_expression(p,e.children[0])||string_expression(p,e.children[1]);
    if(e.kind==native::UserCall)return p.user_functions.at(e.aux).type==N_STRING;
    if(e.kind==native::Call){auto f=functions.find(e.text);return f!=functions.end()&&f->second.result_type==N_STRING;}return false;
}
std::string trim(const std::string& line){size_t a=line.find_first_not_of(" \t\r\n"),b=line.find_last_not_of(" \t\r\n");return a==std::string::npos?"":line.substr(a,b-a+1);}
void help(){std::cout<<"Prefix REPL: statements execute once; expressions print their value.\n"
    "Var Int X 1 | Assign X + X 1 | + X 2\n"
    "Def Int Twice Int N EndDef Return * N 2\n"
    "Incomplete statements continue on the next line.\n"
    ":help  commands | :syntax  language help | :abort  discard pending input\n"
    ":quit / :exit / Exit  leave | EOF  leave\n"
    "io is loaded. Compile/Library/Export and ThreadStart require script files.\n";}
}
int RunRepl(){
    initial_compile_mode=false;N_Value name=N_Value::string("io"),loaded(N_BOOL);void* load_args[]={name.pointer()};LoadDll(load_args,loaded.pointer());
    const funcstru read=functions.at("TryReadLine");DWORD mode=0;bool interactive=GetConsoleMode(GetStdHandle(STD_INPUT_HANDLE),&mode)!=0;
    std::string source="Prefix\n",pending;native::Program program=parse(source);native::Generate(program);
    std::unique_ptr<native::Module,void(*)(native::Module*)> module(native::OpenModule(program),native::CloseModule);
    if(interactive)std::cout<<"VerySh REPL (:help for commands)\n";
    const std::set<std::string> statements={"Var","Assign","Do","If","While","Scope","Gap","Break","Exit","Def","Struct","Class","Import","Document","Library","Export","=-=","##"};
    for(;;){
        if(interactive)std::cout<<(pending.empty()?">>> ":"... ")<<std::flush;
        std::string line;bool ok=false;void* args[]={&line};read.function(args,&ok);
        if(!ok){if(!pending.empty()){std::cerr<<"REPL: incomplete input at EOF\n";return 1;}break;}
        std::string command=trim(line);
        if(command==":quit"||command==":exit")break;
        if(command==":abort"){pending.clear();continue;}
        if(command==":help"){help();continue;}
        if(command==":syntax"){std::cout<<FormatHelp("syntax");continue;}
        if(!command.empty()&&command[0]==':'){std::cerr<<"REPL: unknown command; use :help\n";continue;}
        if(pending.empty()&&(command.empty()||command=="Prefix"||(command[0]=='#'&&command.compare(0,2,"##")!=0)))continue;
        pending+=line+"\n";std::istringstream first(pending);std::string token;first>>token;
        std::string submission=statements.count(token)?pending:"Do EchoLine ( $ "+pending+" )\n";
        native::Program next;
        try{next=parse(source+submission);}catch(const std::exception& e){if(incomplete(e.what()))continue;std::cerr<<"REPL: "<<e.what()<<"\n";pending.clear();continue;}
        if(!statements.count(token)){auto& echo=next.expressions.at(next.statements.at(next.roots.back()).expressions.at(0));int value=next.expressions.at(echo.children.at(0)).children.at(0);if(string_expression(next,value))echo.children[0]=value;}
        size_t roots=program.roots.size();
        if(!next.module_name.empty()||std::any_of(next.user_functions.begin(),next.user_functions.end(),[](const native::UserFunction& f){return f.exported;})){std::cerr<<"REPL: Library/Export require a script file\n";pending.clear();continue;}
        source+=submission;pending.clear();
        try{if(native::UpdateRepl(module.get(),std::move(next),roots)==2)break;}
        catch(const std::exception& e){std::cerr<<"REPL: "<<e.what()<<"\n";}
    }
    return 0;
}
