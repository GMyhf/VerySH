#ifndef VERYSH_ABI_H
#define VERYSH_ABI_H
#include <stdint.h>
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
#define VSH_ABI_VERSION 2
enum VshTag {VSH_NULL,VSH_BOOL,VSH_CHAR,VSH_INT,VSH_DOUBLE,VSH_STRING,VSH_LONG,VSH_JSON,VSH_HANDLE,VSH_FUNCTION};
typedef struct VshValue {uint32_t abi,tag;int64_t integer;double number;const char* data;size_t size;void* handle;} VshValue;
typedef struct VshError {const char* message;size_t size;} VshError;
typedef int (*VshInvoke)(const char*,const VshValue*,size_t,VshValue*,VshError*);
typedef void (*VshRelease)(VshValue*);
typedef struct VshHost {uint32_t abi;void* context;int (*invoke)(void*,uint64_t,const VshValue*,size_t,VshValue*,VshError*);VshRelease release;} VshHost;
typedef struct VshLibrary {uint32_t abi,pointer_bits;const char* metadata;VshInvoke invoke;VshRelease release;void (*set_host)(const VshHost*);} VshLibrary;
#ifdef __cplusplus
}
#endif
#endif
