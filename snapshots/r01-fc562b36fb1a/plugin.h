#ifndef VERYSH_PLUGIN_H
#define VERYSH_PLUGIN_H
#include <windows.h>
#include <string>
typedef bool (__cdecl *Func)(void* a[], void* result);
typedef void (__cdecl *Setfunc)(std::string name, std::string signature, Func function);
typedef void (__cdecl *Initfunc)(Setfunc);
#endif
