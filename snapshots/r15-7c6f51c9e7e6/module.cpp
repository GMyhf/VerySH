#include "native.h"
#include "package.h"
#include "docs.h"
#include <cstring>
#include "abi.h"
#include "third_party/json.hpp"
#include <cstdlib>
namespace {
HMODULE own_module=NULL;native::Program program;native::Module* instance=NULL;
std::vector<void*> thunks;
bool __cdecl dispatch(int function,void* args[],void* result){native::CallModule(instance,function,args,result);return false;}
Func thunk(int function){
#ifdef _WIN64
    unsigned char bytes[]={0x48,0x83,0xec,0x28,0x49,0x89,0xd0,0x48,0x89,0xca,0xb9,0,0,0,0,0x48,0xb8,0,0,0,0,0,0,0,0,0xff,0xd0,0x48,0x83,0xc4,0x28,0xc3};
    std::memcpy(bytes+11,&function,4);void* target=reinterpret_cast<void*>(&dispatch);std::memcpy(bytes+17,&target,8);
#else
    unsigned char bytes[]={0x55,0x89,0xe5,0x83,0xe4,0xf0,0x83,0xec,0x10,0xc7,0x04,0x24,0,0,0,0,0x8b,0x45,0x08,0x89,0x44,0x24,0x04,0x8b,0x45,0x0c,0x89,0x44,0x24,0x08,0xb8,0,0,0,0,0xff,0xd0,0x89,0xec,0x5d,0xc3};
    std::memcpy(bytes+12,&function,4);void* target=reinterpret_cast<void*>(&dispatch);std::memcpy(bytes+31,&target,4);
#endif
    void* memory=VirtualAlloc(NULL,sizeof(bytes),MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);if(!memory)throw std::runtime_error("Cannot allocate DLL export thunk");thunks.push_back(memory);std::memcpy(memory,bytes,sizeof(bytes));DWORD old;
    if(!VirtualProtect(memory,sizeof(bytes),PAGE_EXECUTE_READ,&old)||!FlushInstructionCache(GetCurrentProcess(),memory,sizeof(bytes)))throw std::runtime_error("Cannot protect DLL export thunk");return reinterpret_cast<Func>(memory);
}
std::string signature(const native::UserFunction& f){static const char letters[]="?bcids";auto letter=[&](int t){return t==N_LONG?'l':letters[t];};std::string text(1,letter(f.type));for(int t:f.types)text+=letter(t);return text;}
}
extern "C" BOOL WINAPI DllMain(HINSTANCE module,DWORD reason,LPVOID){if(reason==DLL_PROCESS_ATTACH)own_module=module;return TRUE;}
extern "C" __declspec(dllexport) bool Eeg(void*[],void* result){native::CloseModule(instance);instance=NULL;CloseDlls();for(void* p:thunks)VirtualFree(p,0,MEM_RELEASE);thunks.clear();*static_cast<bool*>(result)=false;return false;}
extern "C" __declspec(dllexport) bool dllinit(Setfunc set){
    if(!instance){initk();initfunc();initial_compile_mode=true;if(!ReadModulePayload(own_module,program)||program.module_name.empty())throw std::runtime_error("Invalid VerySh DLL payload");UsePackedLibraries(program);instance=native::OpenModule(program);}
    size_t index=0;for(size_t i=0;i<program.user_functions.size();++i){const auto& f=program.user_functions[i];if(!f.exported||((f.type>5&&f.type!=N_LONG)||std::any_of(f.types.begin(),f.types.end(),[](int t){return t>5&&t!=N_LONG;})))continue;if(index>=thunks.size())thunk((int)i);set(f.name,signature(f),reinterpret_cast<Func>(thunks[index++]));}return false;
}
extern "C" __declspec(dllexport) void dlldoc(Setdoc set){
    set(program.module_name,"VerySh native DLL. Exported functions retain module globals and use the primitive plugin ABI.");
    for(const auto& f:program.user_functions)if(f.exported)set(f.name,"Exported VerySh function: "+f.name);
    for(const auto& doc:program.documents)set(doc.topic,doc.text);
}

namespace {
thread_local std::string last_error;
unsigned v2_clients=0;
void ensure_v2(){if(!instance){initk();initfunc();initial_compile_mode=true;if(!ReadModulePayload(own_module,program))throw std::runtime_error("Invalid DLL payload");UsePackedLibraries(program);instance=native::OpenModule(program);}}
int invoke_v2(const char* name,const VshValue* values,size_t count,VshValue* output,VshError* error){try{ensure_v2();nlohmann::json args=nlohmann::json::array();for(size_t i=0;i<count;++i){const auto& v=values[i];if(v.abi!=2)throw std::runtime_error("ABI version mismatch");if(v.tag==VSH_JSON)args.push_back(nlohmann::json::parse(std::string(v.data,v.size)));else if(v.tag==VSH_STRING)args.push_back(std::string(v.data,v.size));else if(v.tag==VSH_DOUBLE)args.push_back(v.number);else if(v.tag==VSH_HANDLE)args.push_back({{"$native",v.integer?v.integer:(int64_t)(uintptr_t)v.handle}});else if(v.tag==VSH_FUNCTION)args.push_back({{"$function",v.integer}});else if(v.tag==VSH_BOOL)args.push_back(v.integer!=0);else if(v.tag==VSH_LONG||v.tag==VSH_INT)args.push_back(v.integer);else args.push_back(nullptr);}
    std::string result=native::CallModuleJson(instance,name,args.dump());*output={};output->abi=2;output->tag=VSH_JSON;char* data=(char*)std::malloc(result.size()+1);if(!data)throw std::bad_alloc();std::memcpy(data,result.data(),result.size());data[result.size()]=0;output->data=data;output->size=result.size();return 0;
}catch(const std::exception& e){last_error=e.what();error->message=last_error.data();error->size=last_error.size();return 1;}}
void release_v2(VshValue* value){if(value->data)std::free((void*)value->data);*value={};}
void set_host_v2(const VshHost* host){if(host)native::SetModuleHost(instance,*host);}
}
extern "C" __declspec(dllexport) const VshLibrary* vsh_library_init_v2(){try{ensure_v2();++v2_clients;static std::string metadata;static VshLibrary api={};nlohmann::json list=nlohmann::json::array();for(const auto& f:program.user_functions)if(f.exported)list.push_back({{"name",f.name},{"parameters",f.names},{"types",f.types},{"result",f.type}});metadata=list.dump();api={2,sizeof(void*)*8,metadata.c_str(),invoke_v2,release_v2,set_host_v2};return &api;}catch(const std::exception& e){last_error=e.what();return NULL;}}
extern "C" __declspec(dllexport) void vsh_library_close_v2(){if(instance&&v2_clients&&!--v2_clients){native::CloseModule(instance);instance=NULL;CloseDlls();}}
extern "C" __declspec(dllexport) const char* vsh_library_error_v2(){return last_error.c_str();}
