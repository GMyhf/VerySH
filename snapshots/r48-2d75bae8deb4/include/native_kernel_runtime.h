#pragma once
#include "native_kernel_abi.h"
#include "gc_trace.h"
#include <array>
#include <chrono>
#include <cmath>
#include <climits>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <memory>
#include <new>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <unordered_map>
#include <vector>
#include <intrin.h>

namespace vsh_kernel {
struct Cell;struct Frame;struct Context;
using Visitor=void(*)(Cell*,void*);
struct Cell {bool gc_live=false,old=false,remembered=false;unsigned char age=0;virtual void trace(Visitor,void*)=0;virtual std::size_t bytes()const=0;virtual void destroy(Context&)=0;virtual ~Cell()=default;};
template<class T>struct PoolId;
struct Pool {
    struct Free {Free* next;};Free* first=nullptr;std::vector<void*> blocks;
    std::size_t alignment=alignof(void*);
    ~Pool(){for(void* block:blocks)::operator delete(block,std::align_val_t(alignment));}
    void* acquire(std::size_t size,std::size_t align){
        if(!first){alignment=align;size=std::max(size,sizeof(Free));size=(size+align-1)/align*align;std::size_t count=std::max(std::size_t(32),std::size_t(65536)/size);
            auto* block=(unsigned char*)::operator new(size*count,std::align_val_t(align));try{blocks.push_back(block);}catch(...){::operator delete(block,std::align_val_t(align));throw;}
            for(std::size_t i=0;i<count;++i){auto* cell=reinterpret_cast<Free*>(block+i*size);cell->next=first;first=cell;}
        }auto* result=first;first=first->next;return result;
    }
    void release(void* memory){auto* cell=static_cast<Free*>(memory);cell->next=first;first=cell;}
};
struct Signal {};
struct Frame {
    Context& ctx;Frame* previous;Cell** roots;std::size_t root_count,temporary=0;
    int function,node;
    Frame(Context&,int,int,Cell**,std::size_t);
    ~Frame();
    void touch(int value){node=value;}
    void keep(Cell* cell){if(temporary>=root_count)throw std::runtime_error("Native root capacity exceeded");roots[temporary++]=cell;}
};
struct LightFrame {Context& ctx;int function,node;LightFrame(Context&,int,int);~LightFrame();void touch(int value){node=value;}};
struct Temps {Frame& frame;std::size_t saved;explicit Temps(Frame& f):frame(f),saved(f.temporary){}~Temps(){while(frame.temporary>saved)frame.roots[--frame.temporary]=nullptr;}};
template<std::size_t N>struct ScopeRoots {Cell** cells;std::array<std::size_t,N> indices;~ScopeRoots(){for(auto i:indices)cells[i]=nullptr;}};
struct Context {
    const VshKernelContext& api;VshKernelResult& out;
    std::unique_ptr<Pool[]> pools;std::size_t pool_count;
    std::vector<Cell*> objects,older,remembered,pending;Frame* head=nullptr;bool unwinding=false;
    std::size_t debt=0,budget=8192,major_budget=8192,byte_debt=0,major_byte_debt=0,byte_budget=4*1024*1024,major_byte_budget=16*1024*1024;unsigned steps=0;int depth=0;
    Context(const VshKernelContext& a,VshKernelResult& o,std::size_t count):api(a),out(o),pools(std::make_unique<Pool[]>(count)),pool_count(count),depth(a.caller_depth){}
    ~Context(){for(auto* object:objects)object->destroy(*this);for(auto* object:older)object->destroy(*this);}
    void fault(int node,const std::string& text){
        unwinding=true;out.node=node;out.error_size=text.size();out.error=(char*)std::malloc(text.size()+1);
        if(out.error){std::memcpy(out.error,text.data(),text.size());out.error[text.size()]=0;}out.frame_count=0;
    }
    [[noreturn]] void fail(int node,const std::string& text){fault(node,text);throw Signal{};}
    [[noreturn]] void fail_leaf(int function,int node,const std::string& text){fault(node,text);unwind(function,node);throw Signal{};}
    void unwind(int function,int node){if(out.frame_count<128)out.frames[out.frame_count++]={function,node};}
    void tick(int node){if((++steps&4095u)==0&&api.cancelled&&api.cancelled(api.host))fail(node,"Thread stopped");}
    void remember(Cell* owner,Cell* child){if(owner->old&&child&&!child->old&&!owner->remembered){owner->remembered=true;remembered.push_back(owner);}}
    void trace(Cell* object){object->trace([](Cell* child,void* data){auto& c=*static_cast<Context*>(data);if(child&&!child->gc_live){child->gc_live=true;c.pending.push_back(child);}},this);}
    void collect(){
        auto start=std::chrono::steady_clock::now();++out.collections;
        bool major=older.size()>=major_budget||major_byte_debt>=major_byte_budget;
        older.reserve(older.size()+objects.size());remembered.reserve(older.size()+objects.size());
        pending.clear();pending.reserve(objects.size());for(auto* object:objects)object->gc_live=false;
        if(major){out.scanned+=older.size();for(auto* object:older)object->gc_live=false;}
        out.scanned+=objects.size();
        for(auto* f=head;f;f=f->previous)for(std::size_t i=0;i<f->temporary;++i)if(auto* cell=f->roots[i])if(!cell->gc_live){cell->gc_live=true;pending.push_back(cell);}
        if(!major){out.scanned+=remembered.size();for(auto* object:remembered)trace(object);}
        verysh_gc::mark(pending,[](Cell* object,auto&& mark){
            using Mark=std::remove_reference_t<decltype(mark)>;object->trace([](Cell* child,void* data){(*static_cast<Mark*>(data))(child);},&mark);
        });
        if(major){
            for(auto* object:remembered)object->remembered=false;remembered.clear();
            std::size_t live=0;for(auto* object:older)if(object->gc_live)older[live++]=object;else{object->destroy(*this);++out.reclaimed;}older.resize(live);
        }
        std::vector<Cell*> promoted;promoted.reserve(objects.size());std::size_t live=0;
        for(auto* object:objects)if(!object->gc_live){object->destroy(*this);++out.reclaimed;}
        else if(major||++object->age>=2){object->old=true;older.push_back(object);if(!major)promoted.push_back(object);}
        else objects[live++]=object;
        objects.resize(live);
        if(!major){
            std::size_t count=0;for(auto* object:remembered){bool young=false;object->trace([](Cell* c,void* p){if(c&&!c->old)*static_cast<bool*>(p)=true;},&young);object->remembered=young;if(young)remembered[count++]=object;}remembered.resize(count);
            for(auto* object:promoted){struct Edge{Context* context;Cell* owner;}edge{this,object};object->trace([](Cell* child,void* data){auto* e=static_cast<Edge*>(data);e->context->remember(e->owner,child);},&edge);}
        }
        if(major){major_byte_debt=0;std::size_t bytes=0;for(auto* object:older)bytes+=object->bytes();byte_budget=verysh_gc::next_byte_budget(bytes);major_byte_budget=std::max(std::size_t(16*1024*1024),bytes*2);major_budget=std::max(std::size_t(8192),older.size()*2);}
        debt=byte_debt=0;budget=std::max(std::size_t(8192),objects.size()*2);
        out.gc_nanoseconds+=(std::uint64_t)std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now()-start).count();
    }
    template<class T>T* make(int node,bool logical=true){
        if(debt>=budget||byte_debt>=byte_budget||major_byte_debt>=major_byte_budget)collect();constexpr std::size_t slot=PoolId<T>::value;if(slot>=pool_count)throw std::runtime_error("Invalid native pool index");void* memory=pools[slot].acquire(sizeof(T),alignof(T));T* object=nullptr;
        try{object=new(memory)T();objects.push_back(object);}catch(...){if(object)object->~T();pools[slot].release(memory);throw;}
        ++debt;byte_debt+=sizeof(T);major_byte_debt+=sizeof(T);if(logical)++out.logical_objects;else ++out.aux_objects;out.peak_live=std::max(out.peak_live,(std::uint64_t)objects.size());return object;
    }
    template<class T>void release(T* object){object->~T();pools[PoolId<T>::value].release(object);}
    void charge(std::size_t bytes){byte_debt+=bytes;major_byte_debt+=bytes;if(byte_debt>=byte_budget||major_byte_debt>=major_byte_budget)collect();}
};
inline Frame::Frame(Context& c,int f,int n,Cell** r,std::size_t count):ctx(c),previous(c.head),roots(r),root_count(count),function(f),node(n){
    if(ctx.depth>=128)ctx.fail(n,"Function recursion exceeds 128 calls");ctx.head=this;++ctx.depth;
}
inline Frame::~Frame(){if(ctx.unwinding)ctx.unwind(function,node);ctx.head=previous;--ctx.depth;}
inline LightFrame::LightFrame(Context& c,int f,int n):ctx(c),function(f),node(n){if(ctx.depth>=128)ctx.fail(n,"Function recursion exceeds 128 calls");++ctx.depth;}
inline LightFrame::~LightFrame(){if(ctx.unwinding)ctx.unwind(function,node);--ctx.depth;}
template<class T>inline T* nonnull(Context& c,int n,T* pointer){if(!pointer)c.fail(n,"Member access on Null or primitive");return pointer;}
inline int integer(double x){return _mm_cvttsd_si32(_mm_set_sd(x));}
inline signed char character(double x){return (signed char)integer(x);}
inline double divide(Context& c,int node,double a,double b){if(b==0)c.fail(node,"Division by zero");return a/b;}
inline double leaf_divide(Context& c,int function,int node,double a,double b){if(b==0)c.fail_leaf(function,node,"Division by zero");return a/b;}
inline int remainder(Context& c,int node,double a,double b){int x=integer(a),y=integer(b);if(!y)c.fail(node,"Modulo by zero");if(x==INT_MIN&&y==-1)c.fail(node,"Int remainder overflow");return x%y;}
inline long long long_binary(Context& c,int node,int op,long long a,long long b){
    if((op==4||op==5)&&!b)c.fail(node,"Division by zero");if((op==4||op==5)&&a==LLONG_MIN&&b==-1)c.fail(node,"Long overflow");
    auto x=(unsigned long long)a,y=(unsigned long long)b;
    return op==1?(long long)(x+y):op==2?(long long)(x-y):op==3?(long long)(x*y):op==4?a/b:op==5?a%b:op==6?a&b:op==7?a|b:a^b;
}
inline std::size_t index(Context& c,int node,double value,std::size_t size){if(!(value>=0&&value<size)||value!=(std::size_t)value)c.fail(node,"List index out of range or not an integer");return (std::size_t)value;}
template<class I,std::enable_if_t<std::is_integral_v<I>,int> =0>inline std::size_t index(Context& c,int node,I value,std::size_t size){if(value<0||(std::uint64_t)value>=size)c.fail(node,"List index out of range or not an integer");return (std::size_t)value;}

template<class T>inline void visit_value(const T& value,Visitor visitor,void* data){if constexpr(std::is_pointer_v<T>)if(value)visitor(value,data);}
template<class T>struct List final:Cell {
    using Storage=std::conditional_t<std::is_same_v<T,bool>,unsigned char,T>;
    std::vector<Storage> values;
    void trace(Visitor visitor,void* data)override{if constexpr(std::is_pointer_v<T>)for(auto value:values)visit_value(value,visitor,data);}
    std::size_t bytes()const override{std::size_t n=sizeof(List)+values.capacity()*sizeof(T);if constexpr(std::is_same_v<T,std::string>)for(const auto& s:values)if(s.size()>15)n+=s.capacity();return n;}
    void destroy(Context& c)override{c.release(this);}
};
template<class T>struct Map final:Cell {
    struct Entry {std::string key;T value;bool live=true;};
    std::vector<Entry> entries;std::unordered_map<std::string,std::size_t> positions;
    void trace(Visitor visitor,void* data)override{if constexpr(std::is_pointer_v<T>)for(const auto& item:entries)if(item.live)visit_value(item.value,visitor,data);}
    std::size_t bytes()const override{std::size_t n=sizeof(Map)+entries.capacity()*sizeof(Entry)+positions.bucket_count()*sizeof(void*)+positions.size()*64;for(const auto& e:entries)if(e.live){if(e.key.size()>15)n+=e.key.capacity()*2;if constexpr(std::is_same_v<T,std::string>)if(e.value.size()>15)n+=e.value.capacity();}return n;}
    void destroy(Context& c)override{c.release(this);}
};
template<class T,class I>inline decltype(auto) get(Context& c,int node,List<T>* list,I at){if(!list)c.fail(node,"List operation requires a non-null List");auto& value=list->values[index(c,node,at,list->values.size())];if constexpr(std::is_same_v<T,bool>)return (bool)value;else return (const T&)value;}
template<class T,class I>inline bool set(Context& c,int node,List<T>* list,I at,T value){if(!list)c.fail(node,"List operation requires a non-null List");auto& target=list->values[index(c,node,at,list->values.size())];if constexpr(std::is_pointer_v<T>)c.remember(list,value);if constexpr(std::is_same_v<T,std::string>){auto old=target.capacity();target=std::move(value);if(target.capacity()>old)c.charge(target.capacity()-old);}else target=std::move(value);return true;}
template<class T>inline int push(Context& c,int node,List<T>* list,T value){if(!list)c.fail(node,"List operation requires a non-null List");if(list->values.size()>=1000000)c.fail(node,"List exceeds one million items");auto old=list->values.capacity();if constexpr(std::is_pointer_v<T>)c.remember(list,value);list->values.push_back(std::move(value));if(list->values.capacity()!=old)c.charge((list->values.capacity()-old)*sizeof(T));return (int)list->values.size();}
template<class T>inline T pop(Context& c,int node,List<T>* list){if(!list)c.fail(node,"List operation requires a non-null List");if(list->values.empty())c.fail(node,"ListPop on an empty List");T result=std::move(list->values.back());list->values.pop_back();return result;}
template<class T>inline int size(Context& c,int node,List<T>* list){if(!list)c.fail(node,"List operation requires a non-null List");return (int)list->values.size();}
template<class T>inline int size(Context& c,int node,Map<T>* map){if(!map)c.fail(node,"Map operation requires a non-null Map");return (int)map->positions.size();}
template<class T>inline bool has(Context& c,int node,Map<T>* map,const std::string& key){if(!map)c.fail(node,"Map operation requires a non-null Map");return map->positions.find(key)!=map->positions.end();}
template<class T>inline const T& get(Context& c,int node,Map<T>* map,const std::string& key){if(!map)c.fail(node,"Map operation requires a non-null Map");auto found=map->positions.find(key);if(found==map->positions.end())c.fail(node,"Missing Map key: "+key);return map->entries[found->second].value;}
template<class T>inline bool set(Context& c,int node,Map<T>* map,const std::string& key,T value){
    if(!map)c.fail(node,"Map operation requires a non-null Map");auto found=map->positions.find(key);if constexpr(std::is_pointer_v<T>)c.remember(map,value);
    if(found!=map->positions.end()){auto& target=map->entries[found->second].value;if constexpr(std::is_same_v<T,std::string>){auto old=target.capacity();target=std::move(value);if(target.capacity()>old)c.charge(target.capacity()-old);}else target=std::move(value);}
    else{if(map->entries.size()>=1000000)c.fail(node,"Map exceeds one million entries");auto old=map->entries.capacity();map->entries.push_back({key,std::move(value),true});map->positions.emplace(key,map->entries.size()-1);c.charge((map->entries.capacity()-old)*sizeof(typename Map<T>::Entry)+64+key.size()*2);}return true;
}
template<class T>inline bool erase(Context& c,int node,Map<T>* map,const std::string& key){
    if(!map)c.fail(node,"Map operation requires a non-null Map");auto found=map->positions.find(key);if(found==map->positions.end())return false;
    auto& item=map->entries[found->second];item.live=false;item.value=T{};map->positions.erase(found);std::string{}.swap(item.key);
    if(map->entries.size()-map->positions.size()>=4096&&(map->positions.empty()||map->entries.size()-map->positions.size()>=map->positions.size()*8)){
        std::vector<typename Map<T>::Entry> fresh;fresh.reserve(map->positions.size());map->positions.clear();
        for(auto& old:map->entries)if(old.live){map->positions.emplace(old.key,fresh.size());fresh.push_back(std::move(old));}map->entries.swap(fresh);
    }return true;
}
template<class T>inline std::string text(T value){std::ostringstream out;out<<value;return out.str();}
template<>inline std::string text<bool>(bool value){return value?"True":"False";}
template<>inline std::string text<signed char>(signed char value){return std::string(1,(char)value);}
inline const std::string& text(const std::string& value){return value;}
template<class R,class... A>inline R invoke(Context& c,int node,std::size_t function,A&...args){
    void* values[]={static_cast<void*>(const_cast<std::remove_const_t<A>*>(&args))...,nullptr};R result{};
    try{c.api.functions[function](sizeof...(A)?values:nullptr,&result);}catch(const std::exception& error){c.fail(node,error.what());}return result;
}
inline char* copy_bytes(const char* data,std::size_t size){auto* result=(char*)std::malloc(size+1);if(!result)throw std::bad_alloc();std::memcpy(result,data,size);result[size]=0;return result;}
}
