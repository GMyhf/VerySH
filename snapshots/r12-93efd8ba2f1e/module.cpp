#include "native.h"
#include "package.h"
#include "docs.h"
#include <cstring>
namespace {
HMODULE own_module=NULL;native::Program program;native::Module* instance=NULL;
std::vector<void*> thunks;
bool __cdecl dispatch(int function,void* args[],void* result){native::CallModule(instance,function,args,result);return false;}
Func thunk(int function){
    // cdecl closure: preserve the caller frame and align an outgoing stack.
    unsigned char bytes[]={0x55,0x89,0xe5,0x83,0xe4,0xf0,0x83,0xec,0x10,
        0xc7,0x04,0x24,0,0,0,0,0x8b,0x45,0x08,0x89,0x44,0x24,0x04,
        0x8b,0x45,0x0c,0x89,0x44,0x24,0x08,0xb8,0,0,0,0,0xff,0xd0,
        0x89,0xec,0x5d,0xc3};
    std::memcpy(bytes+12,&function,4);void* target=reinterpret_cast<void*>(&dispatch);std::memcpy(bytes+31,&target,4);
    void* memory=VirtualAlloc(NULL,sizeof(bytes),MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);if(!memory)throw std::runtime_error("Cannot allocate DLL export thunk");thunks.push_back(memory);std::memcpy(memory,bytes,sizeof(bytes));DWORD old;
    if(!VirtualProtect(memory,sizeof(bytes),PAGE_EXECUTE_READ,&old)||!FlushInstructionCache(GetCurrentProcess(),memory,sizeof(bytes)))throw std::runtime_error("Cannot protect DLL export thunk");return reinterpret_cast<Func>(memory);
}
std::string signature(const native::UserFunction& f){static const char letters[]="?bcids";std::string text(1,letters[f.type]);for(int t:f.types)text+=letters[t];return text;}
}
extern "C" BOOL WINAPI DllMain(HINSTANCE module,DWORD reason,LPVOID){if(reason==DLL_PROCESS_ATTACH)own_module=module;return TRUE;}
extern "C" __declspec(dllexport) bool Eeg(void*[],void* result){native::CloseModule(instance);instance=NULL;CloseDlls();for(void* p:thunks)VirtualFree(p,0,MEM_RELEASE);thunks.clear();*static_cast<bool*>(result)=false;return false;}
extern "C" __declspec(dllexport) bool dllinit(Setfunc set){
    if(!instance){initk();initfunc();initial_compile_mode=true;if(!ReadModulePayload(own_module,program)||program.module_name.empty())throw std::runtime_error("Invalid VerySh DLL payload");UsePackedLibraries(program);instance=native::OpenModule(program);}
    size_t index=0;for(size_t i=0;i<program.user_functions.size();++i){const auto& f=program.user_functions[i];if(!f.exported)continue;if(index>=thunks.size())thunk((int)i);set(f.name,signature(f),reinterpret_cast<Func>(thunks[index++]));}return false;
}
extern "C" __declspec(dllexport) void dlldoc(Setdoc set){
    set(program.module_name,"VerySh native DLL. Exported functions retain module globals and use the primitive plugin ABI.");
    for(const auto& f:program.user_functions)if(f.exported)set(f.name,"Exported VerySh function: "+f.name);
    for(const auto& doc:program.documents)set(doc.topic,doc.text);
}
