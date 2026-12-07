#pragma once
#include "../include/abi.h"
#include "../third_party/json.hpp"
#include "../include/platform.h"
#include <cstdlib>
#include <cstring>
#include <stdexcept>
#include <string>
#include <vector>
#include <mutex>
#include <atomic>
namespace cabi {
using Json=nlohmann::json;
inline thread_local VshHost host={},current_host={};
inline std::recursive_mutex mutex;
inline std::atomic<unsigned> clients{0};
inline thread_local std::string error;
inline void release(VshValue* v){std::free((void*)v->data);*v={};}
inline void set_host(const VshHost* h){if(!h||h->abi!=2)throw std::runtime_error("Incompatible host ABI");host=*h;}
inline Json callback(const VshHost& caller,uint64_t id,const Json& args){if(!caller.invoke)throw std::runtime_error("Callback host is not connected");std::vector<std::string> text;for(const auto& a:args)text.push_back(a.dump());std::vector<VshValue> values;for(auto& t:text){VshValue v={};v.abi=2;v.tag=VSH_JSON;v.data=t.data();v.size=t.size();values.push_back(v);}VshValue result={};VshError error={};if(caller.invoke(caller.context,id,values.data(),values.size(),&result,&error))throw std::runtime_error(std::string(error.message,error.size));Json value=result.tag==VSH_JSON?Json::parse(std::string(result.data,result.size)):Json();caller.release(&result);return value;}
inline Json callback(uint64_t id,const Json& args){return callback(current_host,id,args);}
template<class Dispatch> int invoke(Dispatch dispatch,const char* name,const VshValue* values,size_t count,VshValue* result,VshError* failure){std::lock_guard<std::recursive_mutex> lock(mutex);VshHost previous=current_host;struct Restore{VshHost old;~Restore(){current_host=old;}}restore{previous};current_host=host;try{if(!result||!failure||!name)throw std::runtime_error("Invalid ABI arguments");Json args=Json::array();for(size_t i=0;i<count;++i){const auto& v=values[i];if(v.abi!=2)throw std::runtime_error("ABI version mismatch");args.push_back(v.tag==VSH_JSON?Json::parse(std::string(v.data,v.size)):v.tag==VSH_STRING?Json(std::string(v.data,v.size)):v.tag==VSH_DOUBLE?Json(v.number):v.tag==VSH_BOOL?Json(v.integer!=0):v.tag==VSH_HANDLE?Json{{"$native",v.integer?v.integer:(int64_t)(uintptr_t)v.handle}}:v.tag==VSH_FUNCTION?Json{{"$function",v.integer}}:v.tag==VSH_NULL?Json():Json(v.integer));}std::string text=dispatch(name,args).dump();*result={};result->abi=2;result->tag=VSH_JSON;char* p=(char*)std::malloc(text.size());if(!p&&!text.empty())throw std::bad_alloc();std::memcpy(p,text.data(),text.size());result->data=p;result->size=text.size();return 0;}catch(const std::exception& e){error=e.what();failure->message=error.data();failure->size=error.size();return 1;}catch(...){error="Unknown native error";failure->message=error.data();failure->size=error.size();return 1;}}
}
