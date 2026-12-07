#pragma once
#if defined(_WIN32) && defined(_WIN64)
namespace native_build_detail {
namespace fs=std::filesystem;
static std::string read(const fs::path& path){std::ifstream in(path,std::ios::binary);return {std::istreambuf_iterator<char>(in),{}};}
static void write(const fs::path& path,const std::string& text){std::ofstream out(path,std::ios::binary|std::ios::trunc);out.write(text.data(),text.size());if(!out)throw std::runtime_error("Cannot write native build input");}
static std::string hash(const std::string& data){
    HCRYPTPROV provider=0;HCRYPTHASH value=0;unsigned char bytes[32];DWORD size=32;
    if(!CryptAcquireContextW(&provider,nullptr,nullptr,PROV_RSA_AES,CRYPT_VERIFYCONTEXT))throw std::runtime_error("Native SHA-256 unavailable");
    bool ok=CryptCreateHash(provider,CALG_SHA_256,0,0,&value)&&CryptHashData(value,(const BYTE*)data.data(),(DWORD)data.size(),0)&&CryptGetHashParam(value,HP_HASHVAL,bytes,&size,0);
    if(value)CryptDestroyHash(value);CryptReleaseContext(provider,0);if(!ok||size!=32)throw std::runtime_error("Native SHA-256 failed");
    std::string result;for(auto byte:bytes){const char* digits="0123456789abcdef";result+=digits[byte>>4];result+=digits[byte&15];}return result;
}
static bool regular(const fs::path& path){std::error_code error;return fs::is_regular_file(path,error);}
// Only evict our flat, hash-named artifacts. Never walk or remove directories.
static void trim(const fs::path& cache,const std::string& current){
    struct Item{fs::path base;fs::file_time_type time;uintmax_t bytes;};
    std::vector<Item> items;uintmax_t total=0;std::error_code error;
    for(const auto& entry:fs::directory_iterator(cache,error)){
        auto path=entry.path();std::string key=path.stem().u8string();
        if(path.extension()!=L".json"||key.size()!=64||key==current||key.find_first_not_of("0123456789abcdef")!=std::string::npos||entry.is_symlink(error))continue;
        try{auto meta=nlohmann::json::parse(read(path));if(meta.value("cache_owner",std::string())!="verysh-native-v2")continue;}catch(...){continue;}
        fs::path base=cache/fs::u8path(key);uintmax_t bytes=0;
        for(const char* suffix:{".json",".cpp",".dll",".log"}){auto file=fs::path(base.wstring()+vsh::wide(suffix));if(regular(file))bytes+=fs::file_size(file,error);}
        items.push_back({base,fs::last_write_time(path,error),bytes});total+=bytes;
    }
    std::sort(items.begin(),items.end(),[](const Item& a,const Item& b){return a.time<b.time;});size_t left=items.size();
    for(const auto& item:items){if(left<64&&total<128*1024*1024)break;
        auto lock=fs::path(item.base.wstring()+L".lock");HANDLE file=CreateFileW(lock.c_str(),GENERIC_READ|GENERIC_WRITE,0,nullptr,OPEN_ALWAYS,FILE_FLAG_DELETE_ON_CLOSE,nullptr);
        if(file==INVALID_HANDLE_VALUE)continue;
        for(const char* suffix:{".dll",".cpp",".log",".json"}){auto target=fs::path(item.base.wstring()+vsh::wide(suffix));if(!fs::is_symlink(target,error))fs::remove(target,error);}
        CloseHandle(file);total-=item.bytes;--left;
    }
}
static int process(const std::vector<std::string>& args,const fs::path& log,DWORD timeout){
    SECURITY_ATTRIBUTES sa={sizeof(sa),nullptr,TRUE};HANDLE output=CreateFileW(log.c_str(),GENERIC_WRITE,FILE_SHARE_READ,&sa,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
    HANDLE input=CreateFileW(L"NUL",GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,&sa,OPEN_EXISTING,0,nullptr);
    HANDLE job=CreateJobObjectW(nullptr,nullptr);PROCESS_INFORMATION pi={};bool assigned=false;
    struct Close{HANDLE output,input,job;PROCESS_INFORMATION& pi;bool& assigned;~Close(){if(pi.hProcess&&!assigned)TerminateProcess(pi.hProcess,1);if(pi.hThread)CloseHandle(pi.hThread);if(pi.hProcess)CloseHandle(pi.hProcess);if(job)CloseHandle(job);if(output!=INVALID_HANDLE_VALUE)CloseHandle(output);if(input!=INVALID_HANDLE_VALUE)CloseHandle(input);}}close{output,input,job,pi,assigned};
    if(output==INVALID_HANDLE_VALUE||input==INVALID_HANDLE_VALUE||!job)return -1;
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits={};limits.BasicLimitInformation.LimitFlags=JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
    if(!SetInformationJobObject(job,JobObjectExtendedLimitInformation,&limits,sizeof(limits)))return -1;
    STARTUPINFOW si={};si.cb=sizeof(si);si.dwFlags=STARTF_USESTDHANDLES;si.hStdInput=input;si.hStdOutput=si.hStdError=output;
    auto normalized=args;normalized[0]=fs::u8path(normalized[0]).make_preferred().u8string();auto command=vsh::command_line(normalized);
    if(!CreateProcessW(nullptr,command.data(),nullptr,nullptr,TRUE,CREATE_SUSPENDED|CREATE_NO_WINDOW,nullptr,nullptr,&si,&pi))return -1;
    if(!AssignProcessToJobObject(job,pi.hProcess))return -1;assigned=true;ResumeThread(pi.hThread);
    if(WaitForSingleObject(pi.hProcess,timeout)!=WAIT_OBJECT_0){TerminateJobObject(job,124);WaitForSingleObject(pi.hProcess,5000);return 124;}
    DWORD result=1;GetExitCodeProcess(pi.hProcess,&result);return (int)result;
}
struct Tools {std::string python,vcvars,stamp;bool ready=false;};
static fs::path cache_root(){
    auto configured=vsh::environment("VERYSH_NATIVE_CACHE");fs::path base;
    if(!configured.empty())base=fs::u8path(configured);
    else if(fs::is_directory(fs::u8path(std::string(VSH_ROOT_DIR)+"/.cache")))base=fs::u8path(std::string(VSH_ROOT_DIR)+"/.cache/native-kernels");
    else base=fs::u8path(vsh::environment("LOCALAPPDATA"))/"VerySh"/"native-cache";
    base=fs::absolute(base)/"native-v2";fs::create_directories(base);return fs::weakly_canonical(base);
}
static std::string config(const std::string& name){
    std::ifstream in(fs::u8path(std::string(VSH_ROOT_DIR)+"/.cache/cmake-x64/CMakeCache.txt"));std::string line;
    while(std::getline(in,line))if(line.rfind(name+":",0)==0){auto eq=line.find('=');if(eq!=std::string::npos)return line.substr(eq+1);}return {};
}
static Tools discover(const fs::path& cache){
    Tools t;std::vector<std::string> py={vsh::environment("VERYSH_PYTHON"),support_path("python/python.exe"),config("_Python3_EXECUTABLE")};
    std::istringstream path(vsh::environment("PATH"));std::string folder;while(std::getline(path,folder,';'))py.push_back((fs::u8path(folder)/"python.exe").u8string());
    for(const auto& candidate:py)if(!candidate.empty()&&candidate.find("WindowsApps")==std::string::npos&&regular(fs::u8path(candidate))){t.python=candidate;break;}
    auto installation=config("CMAKE_GENERATOR_INSTANCE");if(installation.empty())installation=vsh::environment("VSINSTALLDIR");
    if(installation.empty()){
        auto where=fs::u8path(vsh::environment("ProgramFiles(x86)"))/"Microsoft Visual Studio/Installer/vswhere.exe";
        if(regular(where)&&process({where.u8string(),"-latest","-products","*","-requires","Microsoft.VisualStudio.Component.VC.Tools.x86.x64","-property","installationPath"},cache/"toolchain-query.log",15000)==0){installation=read(cache/"toolchain-query.log");while(!installation.empty()&&(installation.back()=='\r'||installation.back()=='\n'))installation.pop_back();}
    }
    auto vc=fs::u8path(installation)/"VC/Auxiliary/Build/vcvars64.bat";
    std::string version=read(fs::u8path(installation)/"VC/Auxiliary/Build/Microsoft.VCToolsVersion.default.txt");while(!version.empty()&&std::isspace((unsigned char)version.back()))version.pop_back();
    auto compiler=fs::u8path(installation)/"VC/Tools/MSVC"/version/"bin/Hostx64/x64/cl.exe";
    if(!t.python.empty()&&regular(vc)&&regular(compiler)){
        t.vcvars=vc.u8string();t.stamp=compiler.u8string()+":"+std::to_string(fs::file_size(compiler))+":"+std::to_string(fs::last_write_time(compiler).time_since_epoch().count());t.ready=true;
    }return t;
}
static bool candidate(State& s,int entry){
    std::set<int> functions_seen,expressions_seen,statements_seen;bool loop=false,safe=true;
    auto supported_type=[&](int type){return type==6||type==7||(type>=1&&type<=5)||type==N_LONG||(type>=16&&(size_t)(type-6)<s.program.object_types.size()&&s.program.object_types[type-6].is_class&&!s.program.object_types[type-6].base);};
    std::function<void(int)> function,expression,statement;
    expression=[&](int id){if(!safe||!expressions_seen.insert(id).second)return;const auto& e=s.expr(id);
        if(e.kind==UserCall)function(e.aux);
        else if(e.kind==NewObject){if(!supported_type(e.aux)||e.aux<16){safe=false;return;}const auto& t=s.program.object_types[e.aux-6];for(const auto& f:t.fields)if(!supported_type(f.type))safe=false;if(t.constructor>=0)function(t.constructor);}
        else if(e.kind==MethodCall){bool found=false;for(const auto& t:s.program.object_types){auto it=t.methods.find(e.text);if(it!=t.methods.end()){found=true;function(it->second);}}if(!found)safe=false;}
        else if(e.kind==Call){auto f=functions.find(e.text);if(f==functions.end()||!(function_effects[e.text]&VSH_EFFECT_NO_HOST_CALLBACKS)){safe=false;return;}}
        else if(e.kind!=Number&&e.kind!=String&&e.kind!=Name&&e.kind!=StringRef&&e.kind!=ToString&&e.kind!=Cast&&e.kind!=Binary&&e.kind!=Not&&e.kind!=Member&&e.kind!=SelfValue&&e.kind!=NullValue&&e.kind!=IsNullValue&&e.kind!=IsAValue&&e.kind!=Collection){safe=false;return;}
        for(int child:e.children)expression(child);
    };
    statement=[&](int id){if(!safe||!statements_seen.insert(id).second)return;const auto& st=s.program.statements[id];
        if(st.kind==For||st.kind==PrefixWhile||st.kind==ForEach)loop=true;
        if(st.kind==Declare&&(!st.expressions.empty()||!supported_type(st.type))){safe=false;return;}
        if(st.kind!=Empty&&st.kind!=Sequence&&st.kind!=Declare&&st.kind!=Assign&&st.kind!=Evaluate&&st.kind!=Choice&&st.kind!=Return&&st.kind!=For&&st.kind!=PrefixWhile&&st.kind!=Scope&&st.kind!=StopLoop&&st.kind!=NextLoop&&st.kind!=ForEach){safe=false;return;}
        for(int e:st.expressions)expression(e);for(int child:st.children)statement(child);
    };
    function=[&](int id){if(!safe||!functions_seen.insert(id).second)return;const auto& f=s.program.user_functions[id];if(!f.captures.empty()||!supported_type(f.type)){safe=false;return;}for(int t:f.types)if(!supported_type(t))safe=false;statement(f.body);};
    function(entry);return safe&&(loop||expressions_seen.size()+statements_seen.size()>=64)&&expressions_seen.size()+statements_seen.size()<16384;
}
static std::string batch_quote(std::string s){std::replace(s.begin(),s.end(),'/','\\');if(s.find_first_of("\r\n\"%")!=std::string::npos)throw std::runtime_error("Unsupported native tool path");return '"'+s+'"';}
static bool load(NativeUnit& unit,const fs::path& base){
    try{std::ifstream input{fs::path(base.wstring()+L".json")};input>>unit.info;
        if(!unit.info.value("supported",false))return true;
        auto dll=fs::path(base.wstring()+L".dll");if(!regular(dll)||unit.info.value("dll_sha256",std::string())!=hash(read(dll)))return false;
        unit.library=vsh::open_library(dll.u8string());if(!unit.library)return false;
        unit.entry=reinterpret_cast<VshKernelEntry>(vsh::symbol(unit.library,"vsh_kernel_entry"));unit.release=reinterpret_cast<VshKernelRelease>(vsh::symbol(unit.library,"vsh_kernel_release"));
        unit.path=base.u8string();return unit.entry&&unit.release;
    }catch(...){return false;}
}
}
static std::shared_ptr<NativeUnit> native_build(State& s,int function){
    using namespace native_build_detail;auto& previous=s.native_units[function];if(previous&&previous->generation==function_generation)return previous;
    auto unit=std::make_shared<NativeUnit>();unit->generation=function_generation;unit->name=s.program.user_functions[function].name;unit->info={{"supported",false}};previous=unit;
    if(!candidate(s,function)){unit->reason="unsupported_or_small";return unit;}
    try{
        auto cache=cache_root();static Tools tools=discover(cache);if(!tools.ready){unit->reason="toolchain_unavailable";return unit;}
        auto generator=fs::u8path(support_path("tools/native_codegen.py")),header=fs::u8path(support_path("include/native_kernel_runtime.h"));
        if(!regular(generator)||!regular(header)){unit->reason="native_sdk_unavailable";return unit;}
        auto request=native_request(s,function).dump();
        std::string key=hash(request+read(generator)+read(header)+read(header.parent_path()/"native_kernel_abi.h")+read(header.parent_path()/"gc_trace.h")+tools.stamp);
        fs::path base=cache/fs::u8path(key);unit->path=base.u8string();trim(cache,key);
        if(load(*unit,base)){unit->cache_hit=true;unit->reason=unit->info.value("reason",std::string());return unit;}
        auto started=std::chrono::steady_clock::now();HANDLE lock=INVALID_HANDLE_VALUE;auto lockfile=fs::path(base.wstring()+L".lock");
        for(int attempt=0;attempt<400;++attempt){lock=CreateFileW(lockfile.c_str(),GENERIC_READ|GENERIC_WRITE,0,nullptr,OPEN_ALWAYS,FILE_FLAG_DELETE_ON_CLOSE,nullptr);if(lock!=INVALID_HANDLE_VALUE)break;Sleep(50);}
        if(lock==INVALID_HANDLE_VALUE){unit->reason="cache_lock_timeout";return unit;}
        struct Unlock{HANDLE file;~Unlock(){CloseHandle(file);}}unlock{lock};
        if(load(*unit,base)){unit->cache_hit=true;return unit;}
        auto input=fs::path(base.wstring()+L".input.json"),source=fs::path(base.wstring()+L".cpp"),manifest=fs::path(base.wstring()+L".json"),log=fs::path(base.wstring()+L".log");
        write(input,request);
        int status=process({tools.python,generator.u8string(),input.u8string(),source.u8string(),manifest.u8string()},log,45000);std::error_code error;fs::remove(input,error);
        if(status!=0){unit->reason="codegen_failed";return unit;}
        {std::ifstream in(manifest);in>>unit->info;}unit->info["cache_owner"]="verysh-native-v2";write(manifest,unit->info.dump());
        if(!unit->info.value("supported",false)){unit->reason=unit->info.value("reason",std::string());return unit;}
        auto batch=fs::path(base.wstring()+L".cmd"),object=fs::path(base.wstring()+L".obj"),lib=fs::path(base.wstring()+L".lib"),dll=fs::path(base.wstring()+L".dll");
        std::string script="@echo off\r\nsetlocal DisableDelayedExpansion\r\ncall "+batch_quote(tools.vcvars)+" >nul\r\nif errorlevel 1 exit /b 1\r\ncl /nologo /O2 /Ob2 /EHsc /std:c++17 /utf-8 /LD /MT /DNOMINMAX /DWIN32_LEAN_AND_MEAN /I "+batch_quote(header.parent_path().u8string())+" "+batch_quote(source.u8string())+" /Fo"+batch_quote(object.u8string())+" /link /OUT:"+batch_quote(dll.u8string())+" /IMPLIB:"+batch_quote(lib.u8string())+" /OPT:REF /OPT:ICF\r\nexit /b %errorlevel%\r\n";
        write(batch,script);auto cmd=fs::u8path(vsh::environment("SystemRoot"))/"System32/cmd.exe";
        status=process({cmd.u8string(),"/d","/v:off","/c",batch.u8string()},log,60000);
        for(const char* suffix:{".cmd",".obj",".lib",".exp"})fs::remove(fs::path(base.wstring()+vsh::wide(suffix)),error);
        unit->build_ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-started).count();
        if(status!=0||!regular(dll)){unit->reason="native_compile_failed";unit->info["supported"]=false;unit->info["reason"]=unit->reason;write(manifest,unit->info.dump());return unit;}
        unit->info["dll_sha256"]=hash(read(dll));unit->info["cache_owner"]="verysh-native-v2";write(manifest,unit->info.dump());
        if(!load(*unit,base)){unit->info["supported"]=false;unit->reason="native_load_failed";}
        return unit;
    }catch(const std::exception& error){unit->info["supported"]=false;unit->reason=error.what();return unit;}
}
#else
static std::shared_ptr<NativeUnit> native_build(State&,int){return {};}
#endif
