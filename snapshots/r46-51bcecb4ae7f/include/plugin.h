#ifndef VERYSH_PLUGIN_H
#define VERYSH_PLUGIN_H
#include "platform.h"
#include <string>
typedef bool (__cdecl *Func)(void* a[], void* result);
typedef void (__cdecl *Setfunc)(std::string name, std::string signature, Func function);
typedef bool (__cdecl *Initfunc)(Setfunc);

// Optional additive export: old DLLs need only dllinit(Setfunc).
typedef void (__cdecl *Setdoc)(std::string name, std::string documentation);
typedef void (__cdecl *Initdoc)(Setdoc);
typedef void (__cdecl *Setconstant)(std::string name,int value);
typedef void (__cdecl *Initconstants)(Setconstant);
// Optional optimizer contract. Unannotated functions always retain the VM path.
// NoHostCallbacks also promises no mutation of the language variable registry.
enum VeryShFunctionEffect { VSH_EFFECT_NO_HOST_CALLBACKS=1, VSH_INTRINSIC_SQRT=2, VSH_EFFECT_VALUE_INPUTS_READONLY=4 };
typedef void (__cdecl *Seteffects)(std::string name,unsigned effects);
typedef void (__cdecl *Initeffects)(Seteffects);
struct PluginFunction {
    const char* name;
    const char* signature;
    Func function;
    const char* documentation;
};
inline void RegisterFunctions(Setfunc set,const PluginFunction* entries,size_t count){
    for(size_t i=0;i<count;++i)set(entries[i].name,entries[i].signature,entries[i].function);
}
inline void RegisterDocuments(Setdoc set,const PluginFunction* entries,size_t count){
    for(size_t i=0;i<count;++i)if(entries[i].documentation&&*entries[i].documentation)set(entries[i].name,entries[i].documentation);
}
#endif
