#ifndef VERYSH_OBJECTS_H
#define VERYSH_OBJECTS_H
#include "native.h"
#include <functional>
#include <unordered_map>
class ObjectHeap;
struct N_Object {
    const std::vector<native::ObjectType>* types;
    int dynamic_type;
    unsigned long identity;
    std::vector<N_Value> fields;
    std::string text,origin;
    std::vector<std::string> names;
    std::shared_ptr<void> resource;
    std::function<void()> finalize;
    size_t map_fields,map_size,map_deleted;
    std::unique_ptr<std::unordered_map<std::string,size_t>> map_index;
    bool registered=false;
    ObjectHeap* gc_owner=nullptr;
    size_t gc_incoming=0;
    bool gc_live=false;
    N_Object():types(NULL),dynamic_type(0),identity(0),map_fields(0),map_size(0),map_deleted(0){}
    N_Object(const N_Object& other):types(other.types),dynamic_type(other.dynamic_type),identity(other.identity),fields(other.fields),text(other.text),origin(other.origin),names(other.names),resource(other.resource),finalize(other.finalize),map_fields(other.map_fields),map_size(other.map_size),map_deleted(other.map_deleted){
        if(other.map_index)map_index=std::make_unique<std::unordered_map<std::string,size_t>>(*other.map_index);
    }
    ~N_Object(){if(finalize)try{finalize();}catch(...){}}
    const native::ObjectType& definition()const{return types->at(dynamic_type-6);}
};
N_Value ObjectConvert(const N_Value& value,int type);
inline int ContainerKind(const native::ObjectType& type){
    if(type.base==native::ListType||type.base==native::MapType)return type.base;
    return type.name=="List"?native::ListType:type.name=="Map"?native::MapType:0;
}
inline int ContainerKind(const N_Value& value){return value.object?ContainerKind(value.object->definition()):0;}
void CheckContainerWrite(N_Object& object,const N_Value& value);
std::string GenericTypeName(const std::vector<native::ObjectType>& types,int type,int depth=0);
std::string ObjectText(const N_Value& value);
bool ObjectIsA(const N_Object& object,int type);
bool ObjectEqual(const N_Value& a,const N_Value& b);
const std::vector<native::ObjectType>* SetObjectTypes(const std::vector<native::ObjectType>* types);
bool EscapeOptimizationsEnabled();
void RecordNativeGC(size_t logical,size_t auxiliary,size_t collections,size_t scanned,size_t reclaimed,double milliseconds);
struct ObjectPool;
class ObjectHeap {
    const std::vector<native::ObjectType>& types;
    std::vector<std::shared_ptr<N_Object> > objects;
    unsigned long next;
    std::shared_ptr<ObjectPool> local_pool;
    size_t allocation_debt=0,collection_budget=1024;
    size_t allocation_bytes=0,byte_budget=4*1024*1024;
    bool collecting=false;
public:
    explicit ObjectHeap(const std::vector<native::ObjectType>& t):types(t),next(1){}
    ~ObjectHeap();
    N_Value make(int type,int depth=0,bool local=false);
    void collect();
    void charge(size_t bytes,bool immediate=true);
    void poll();
    void advance_identity(size_t count){next+=(unsigned long)count;}
};
#endif
