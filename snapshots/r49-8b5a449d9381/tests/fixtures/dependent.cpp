#include "../../include/plugin.h"
extern "C" __declspec(dllimport) int dependency_value();
static bool __cdecl value(void*[],void* result){*static_cast<int*>(result)=dependency_value();return false;}
extern "C" __declspec(dllexport) bool dllinit(Setfunc set){set("Dependent","i",value);return false;}
