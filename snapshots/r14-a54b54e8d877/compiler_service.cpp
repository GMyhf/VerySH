#include "native.h"
#include "package.h"
#include "third_party/json.hpp"
#include <filesystem>
#include <fstream>
#include <functional>
#include <set>
#include "syntax_frontend.h"
using Json=nlohmann::json;
static std::string body_source(const std::string& input){
    auto syntax=SyntaxTree(input);std::string out=input;bool header=false;size_t index=0;
    if(syntax.value("ok",false))for(const auto& node:syntax["nodes"]){const std::string kind=node["kind"],text=node["text"];bool remove=false;if(index==0&&kind=="symbol"&&text=="Prefix"){header=true;remove=true;}else if(index==1&&header&&kind=="Compile"){std::istringstream words(text);std::string first,value;words>>first>>value;remove=value=="True"||value=="False";}if(kind=="Library")remove=true;if(remove)for(size_t i=node["start"].get<size_t>();i<node["end"].get<size_t>();++i)if(out[i]!='\n'&&out[i]!='\r')out[i]=' ';++index;}
    return out;
}

// Keep source declarations, while initializing only host globals reachable from
// the exported unit. This also prevents an unrelated host Compile initializer
// from recursively exporting itself in the generated program.
static void collect_initializers(native::Program& p,int unit_line,const std::string& entry,const Json& graph){
    std::map<std::string,int> globals;std::set<int> kept,statements,expressions,functions;std::set<std::string> unit_globals;
    auto declaration=[&](int root){const auto& s=p.statements[root];return s.kind==native::Declare?root:s.kind==native::Sequence&&s.children.size()==2&&p.statements[s.children[0]].kind==native::Declare?s.children[0]:-1;};
    for(int root:p.roots){int d=declaration(root);if(d>=0&&p.statements[root].line>=unit_line)unit_globals.insert(p.statements[d].name);}
    for(int root:p.roots){const auto& s=p.statements[root];int d=declaration(root);if(d>=0&&s.line<unit_line){if(!unit_globals.count(p.statements[d].name))globals[p.statements[d].name]=root;}else kept.insert(root);}
    std::function<void(int)> statement,expression,function;std::function<void(const std::string&)> name;
    name=[&](const std::string& n){auto found=globals.find(n);if(found!=globals.end()&&kept.insert(found->second).second)statement(found->second);};
    function=[&](int id){if(functions.insert(id).second)statement(p.user_functions[id].body);};
    expression=[&](int id){if(!expressions.insert(id).second)return;const auto& e=p.expressions[id];for(int child:e.children)expression(child);if((e.kind==native::Name||e.kind==native::StringRef||e.kind==native::Array)&&e.aux!=1)name(e.text);if(e.kind==native::UserCall)function(e.aux);if(e.kind==native::FunctionValue||e.kind==native::LambdaValue)for(size_t i=0;i<p.user_functions.size();++i)if(p.user_functions[i].name==e.text)function((int)i);if(e.kind==native::MethodCall)for(size_t i=0;i<p.user_functions.size();++i){const auto& f=p.user_functions[i];if(f.owner&&f.name.size()>e.text.size()&&f.name.substr(f.name.size()-e.text.size()-1)=="."+e.text)function((int)i);}if(e.kind==native::NewObject){int type=e.aux;while(type>=16){const auto& t=p.object_types[type-6];if(t.constructor>=0)function(t.constructor);type=t.base;}}if(e.kind==native::CodeValue){auto syntax=SyntaxTree(e.text);if(syntax.contains("tokens"))for(const auto& token:syntax["tokens"])if(!token["quoted"].get<bool>()&&!token["trivia"].get<bool>())name(token["text"].get<std::string>());}};
    statement=[&](int id){if(!statements.insert(id).second)return;const auto& s=p.statements[id];for(int e:s.expressions)expression(e);for(int child:s.children)statement(child);};
    for(int root:std::vector<int>(kept.begin(),kept.end()))statement(root);for(size_t i=0;i<p.user_functions.size();++i)if(p.user_functions[i].exported||p.user_functions[i].name==entry)function((int)i);
    for(const auto& node:graph.value("objects",Json::array()))if(node.value("type","")=="Func")for(size_t i=0;i<p.user_functions.size();++i)if(p.user_functions[i].name==node.value("text",""))function((int)i);
    std::vector<int> roots;for(int root:p.roots)if(kept.count(root))roots.push_back(root);p.roots.swap(roots);
}
int BuildRequest(const std::string& input,const std::string& response){Json out;try{
 Json request;{std::ifstream in(std::filesystem::u8path(input));in>>request;}int target=request.value("target",64);
 if(target!=32&&target!=64)throw std::runtime_error("Target must be X86 or X64");
 if(target!=sizeof(void*)*8){char own[32768];GetModuleFileNameA(NULL,own,sizeof(own));auto base=std::filesystem::u8path(own).parent_path();auto alternate=target==32?base/"x86/vwtcc.exe":base.parent_path()/"vwtcc.exe";if(!std::filesystem::exists(alternate))throw std::runtime_error("Matching target compiler is not installed: "+alternate.u8string());std::string command="\""+alternate.u8string()+"\" --build-request \""+input+"\" \""+response+"\"";STARTUPINFOA si={};si.cb=sizeof(si);PROCESS_INFORMATION pi={};std::vector<char> args(command.begin(),command.end());args.push_back(0);char old_library[32768];DWORD old_size=GetEnvironmentVariableA("VERYSH_LIBRARY_DIR",old_library,sizeof(old_library));std::string target_library=(alternate.parent_path()/"lib").u8string();SetEnvironmentVariableA("VERYSH_LIBRARY_DIR",target_library.c_str());BOOL started=CreateProcessA(NULL,args.data(),NULL,NULL,FALSE,CREATE_NO_WINDOW,NULL,NULL,&si,&pi);SetEnvironmentVariableA("VERYSH_LIBRARY_DIR",old_size&&old_size<sizeof(old_library)?old_library:NULL);if(!started)throw std::runtime_error("Cannot start target compiler");CloseHandle(pi.hThread);WaitForSingleObject(pi.hProcess,INFINITE);DWORD status;GetExitCodeProcess(pi.hProcess,&status);CloseHandle(pi.hProcess);return (int)status;}
 std::string kind=request.value("kind","EXE"),output=request.at("output").get<std::string>(),entry=request.value("entry","Main");if(kind!="DLL"&&kind!="EXE")throw std::runtime_error("Compile kind must be EXE or DLL");
 std::string prefix="Prefix\n";if(kind=="DLL")prefix+="Library & \"dynamic\"\n";for(const auto& library:request.value("libraries",Json::array()))prefix+="Do Call Load ( & \""+library.get<std::string>()+"\" )\n";prefix+=request.value("definitions","")+"\n";
 std::string body=body_source(request.at("source").get<std::string>()),origin=request.value("origin",output+".verysh");initial_compile_mode=true;auto parse=[&](const std::string& source){N_Read reader;std::istringstream text(source);reader.CreateRead(text);return native::ParsePrefix(origin,reader,true);};native::Program p;
 try{p=parse(prefix+body);}catch(const std::exception& original){std::string first=original.what();try{p=parse(prefix+"Def Any "+entry+" () (\n"+body+"\nReturn Null )\n");}catch(const std::exception&){try{p=parse(prefix+"Def Any "+entry+" () ( Return "+body+" )\n");}catch(const std::exception&){throw std::runtime_error(first);}}}
 bool found=false,exports=false;for(const auto& f:p.user_functions){found|=!f.owner&&f.name==entry;exports|=f.exported;}
 if(kind=="DLL"&&!found&&!exports){try{p=parse(prefix+"Def Any "+entry+" () (\n"+body+"\nReturn Null )\n");}catch(const std::exception&){p=parse(prefix+body+"\nDef Any "+entry+" () ( Return Null )\n");}found=true;}
 if(found){if(kind=="EXE")p.entry_function=entry;else for(auto& f:p.user_functions)if(f.name==entry&&!f.owner)f.exported=true;}if(kind=="DLL"&&p.module_name.empty())p.module_name="dynamic";
 Json graph=request.value("graph",Json{{"roots",Json::object()},{"objects",Json::array()}});collect_initializers(p,(int)std::count(prefix.begin(),prefix.end(),'\n')+1,entry,graph);
 p.target_bits=target;p.initial_graph=graph.dump();native::Generate(p);
 bool python=false;for(const auto& e:p.expressions)if(e.kind==native::ForeignCall){if(e.space=="Python")python=true;if(e.space=="Cpp"&&!e.children.empty()){const auto& library=p.expressions.at(e.children[0]);if(library.kind==native::String)CollectLibrary(p,library.text);}}
 HMODULE module=GetModuleHandleA(NULL);HRSRC resource=FindResourceA(module,MAKEINTRESOURCEA(kind=="DLL"?102:101),RT_RCDATA);if(!resource)throw std::runtime_error("Missing runtime template");auto image=static_cast<const unsigned char*>(LockResource(LoadResource(module,resource)));
 std::filesystem::path stem=std::filesystem::u8path(output);stem.replace_extension(".verysh");PublishAndRun(stem.u8string(),p,image,SizeofResource(module,resource),false);
 Json manifest={{"format",2},{"abi",2},{"target",target},{"kind",kind},{"entry",entry},{"libraries",Json::array()},{"python",python?Json{{"architecture",64},{"interpreter","external"},{"dependencies",Json::array({"openai==2.47.0"})}}:Json()}};for(const auto& l:p.libraries)manifest["libraries"].push_back(l.name);{std::ofstream file(std::filesystem::u8path(output+".manifest.json"));file<<manifest.dump(2);}
 out={{"ok",true},{"path",std::filesystem::absolute(std::filesystem::u8path(output)).u8string()},{"target",target},{"manifest",output+".manifest.json"}};
}catch(const std::exception& e){out={{"ok",false},{"error",e.what()}};}std::ofstream file(std::filesystem::u8path(response));file<<out.dump();return out.value("ok",false)?0:1;}

int ExportCommand(int argc,char** argv){
    std::filesystem::path source=std::filesystem::absolute(std::filesystem::u8path(argv[3]));std::ifstream in(source);if(!in)throw std::runtime_error("Cannot open export source");std::string text((std::istreambuf_iterator<char>(in)),{}),kind=argv[2];auto output=source;output.replace_extension(kind=="DLL"?".dll":".exe");Json request={{"kind",kind},{"origin",source.u8string()},{"source",text},{"target",64},{"entry","Main"},{"output",output.u8string()}};
    for(int i=4;i<argc;++i){std::string option=argv[i];if(i+1==argc)throw std::runtime_error("Missing export option value");std::string value=argv[++i];if(option=="--output")request["output"]=std::filesystem::absolute(std::filesystem::u8path(value)).u8string();else if(option=="--target"&&(value=="X86"||value=="X64"))request["target"]=value=="X86"?32:64;else if(option=="--entry")request["entry"]=value;else throw std::runtime_error("Unknown export option: "+option);}
    auto temp=std::filesystem::temp_directory_path()/("verysh-export-"+std::to_string(GetCurrentProcessId()));std::filesystem::create_directory(temp);auto input=temp/"request.json",response=temp/"response.json";struct Clean{std::filesystem::path a,b,d;~Clean(){std::error_code e;std::filesystem::remove(a,e);std::filesystem::remove(b,e);std::filesystem::remove(d,e);}}clean{input,response,temp};{std::ofstream file(input);file<<request.dump();}int status=BuildRequest(input.u8string(),response.u8string());Json result;{std::ifstream file(response);file>>result;}if(status)std::cerr<<result.value("error","Compilation failed")<<"\n";else std::cout<<result.at("path").get<std::string>()<<"\n";return status;
}
