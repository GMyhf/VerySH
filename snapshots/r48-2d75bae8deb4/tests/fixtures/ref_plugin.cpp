#define BUILDING_DLL 1
#include "../../include/plugin.h"
#include <iostream>
static bool __cdecl update(void* a[],void* result){
    *static_cast<int*>(a[0])+=10;*static_cast<int*>(a[1])+=20;
    *static_cast<int*>(result)=*static_cast<int*>(a[0])+*static_cast<int*>(a[1]);return false;
}
static bool __cdecl zero(void*[],void* result){*static_cast<int*>(result)=7;return false;}
static bool __cdecl replacement(void*[],void* result){*static_cast<int*>(result)=9;return false;}
static bool __cdecl append(void* a[],void* result){*static_cast<std::string*>(a[0])+="!";*static_cast<bool*>(result)=false;return false;}
static bool __cdecl effect(void*[],void* result){std::cout<<"BAD";*static_cast<double*>(result)=1;return false;}
static bool __cdecl first(void*[],void* result){*static_cast<int*>(result)=0;return false;}
static Setfunc registration;
static bool __cdecl replace(void*[],void* result){registration("Zero","i",replacement);*static_cast<bool*>(result)=false;return false;}
extern "C" __declspec(dllexport) bool dllinit(Setfunc set){
    registration=set;set("Update","iII",update);set("Zero","i",zero);set("Replace","b",replace);
    set("Append","bS",append);set("Effect","d",effect);set("First","iid",first);return false;
}
