#pragma once
#include <cstddef>
#include <cstdint>
#ifdef _WIN32
#define VSH_KCALL __cdecl
#else
#define VSH_KCALL
#endif
constexpr std::uint32_t VeryShKernelAbi=0x07200002u;
using VshKernelPrimitive=bool(VSH_KCALL*)(void*[],void*);
struct VshKernelValue {int type=0;std::int64_t integer=0;double real=0;const char* data=nullptr;std::size_t size=0;};
struct VshKernelFrame {int function=-1,node=-1;};
struct VshKernelResult {
    std::uint32_t abi=VeryShKernelAbi;int status=0,node=-1;
    VshKernelValue value;char* error=nullptr;std::size_t error_size=0;
    int frame_count=0;VshKernelFrame frames[128];
    std::uint64_t logical_objects=0,aux_objects=0,collections=0,scanned=0,reclaimed=0,peak_live=0,gc_nanoseconds=0;
};
struct VshKernelContext {
    std::uint32_t abi=VeryShKernelAbi,msvc=0,stl=0;
    VshKernelPrimitive* functions=nullptr;std::size_t function_count=0;
    VshKernelValue* globals=nullptr;std::size_t global_count=0;
    int caller_depth=0;void* host=nullptr;int(VSH_KCALL*cancelled)(void*)=nullptr;
};
using VshKernelEntry=int(VSH_KCALL*)(const VshKernelContext*,VshKernelResult*);
using VshKernelRelease=void(VSH_KCALL*)(VshKernelResult*);
