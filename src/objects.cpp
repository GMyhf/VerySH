#include "objects.h"
#include <set>
#include <memory_resource>
#include <filesystem>
#include <chrono>
#include "../include/gc_trace.h"

namespace {
struct AllocationStats {size_t heap=0,pooled=0,copies=0,elided=0,pool_blocks=0,pool_bytes=0,collections=0,gc_scanned=0,gc_edges=0,gc_reclaimed=0,native_objects=0,native_aux=0,native_collections=0,native_scanned=0,native_reclaimed=0;double gc_ms=0,native_gc_ms=0;};
thread_local AllocationStats allocation_stats;
struct PoolUpstream : std::pmr::memory_resource {
    void* do_allocate(size_t bytes,size_t alignment) override {
        void* result=std::pmr::new_delete_resource()->allocate(bytes,alignment);
        ++allocation_stats.pool_blocks;allocation_stats.pool_bytes+=bytes;return result;
    }
    void do_deallocate(void* p,size_t bytes,size_t alignment) override {std::pmr::new_delete_resource()->deallocate(p,bytes,alignment);}
    bool do_is_equal(const std::pmr::memory_resource& other)const noexcept override{return this==&other;}
};
}
// The allocator owns its pool. Even a conservatively missed escape cannot
// leave a shared_ptr control block referring to a destroyed stack arena.
struct ObjectPool {PoolUpstream upstream;std::pmr::unsynchronized_pool_resource memory{&upstream};};
template<class T> struct LocalAllocator {
    using value_type=T;std::shared_ptr<ObjectPool> pool;
    explicit LocalAllocator(std::shared_ptr<ObjectPool> p):pool(std::move(p)){}
    template<class U> LocalAllocator(const LocalAllocator<U>& other):pool(other.pool){}
    T* allocate(size_t n){return static_cast<T*>(pool->memory.allocate(n*sizeof(T),alignof(T)));}
    void deallocate(T* p,size_t n){pool->memory.deallocate(p,n*sizeof(T),alignof(T));}
    template<class U> bool operator==(const LocalAllocator<U>& other)const{return pool==other.pool;}
    template<class U> bool operator!=(const LocalAllocator<U>& other)const{return !(*this==other);}
};
bool EscapeOptimizationsEnabled(){static const bool enabled=vsh::environment("VERYSH_ESCAPE_ANALYSIS")!="0";return enabled;}
void RecordNativeGC(size_t logical,size_t auxiliary,size_t collections,size_t scanned,size_t reclaimed,double milliseconds){auto& s=allocation_stats;s.native_objects+=logical;s.native_aux+=auxiliary;s.native_collections+=collections;s.native_scanned+=scanned;s.native_reclaimed+=reclaimed;s.native_gc_ms+=milliseconds;}
N_Value ConvertOwned(N_Value value,int type){
    if(EscapeOptimizationsEnabled()&&IsStructValue(value)&&(type==value.type||type==native::AnyValue)
       &&value.object.use_count()==(value.object->registered?2:1)){
        ++allocation_stats.elided;value.dynamic=type==native::AnyValue;return value;
    }
    return value.convert(type);
}
static thread_local const std::vector<native::ObjectType>* object_types_current=nullptr;
const std::vector<native::ObjectType>* SetObjectTypes(const std::vector<native::ObjectType>* types){auto old=object_types_current;object_types_current=types;return old;}
bool ObjectIsA(const N_Object& o,int type){int actual=o.dynamic_type;while(actual>=6){if(actual==type)return true;actual=o.types->at(actual-6).base;}return false;}
bool IsStructValue(const N_Value& value){return value.type>=6&&value.type!=N_LONG&&value.object&&!value.object->definition().is_class;}
#include "generic_containers.h"
N_Value ObjectConvert(const N_Value& value,int type){
    if(type<6||(value.type>0&&value.type<6)||value.type==N_LONG)throw std::runtime_error("Object and primitive types cannot be implicitly converted");
    if(!value.object){auto types=object_types_current;if(!types||!types->at(type-6).is_class)throw std::runtime_error("Null requires a class type");N_Value result(type);return result;}
    const auto* target_types=object_types_current?object_types_current:value.object->types;
    if(ContainerKind(target_types->at(type-6)))return ConvertContainer(value,type);
    if(!ObjectIsA(*value.object,type))throw std::runtime_error("Incompatible object type");
    N_Value result=value;result.type=type;
    if(!value.object->definition().is_class){
        if(value.type!=type)throw std::runtime_error("Struct types must match exactly");
        result.object.reset(new N_Object(*value.object));++allocation_stats.copies;++allocation_stats.heap;
        for(N_Value& field:result.object->fields)if(field.type>=6&&field.type!=N_LONG)field=ObjectConvert(field,field.type);
    }
    return result;
}
static std::string render_value(const N_Value& value,std::set<const N_Object*>& seen,int depth){
    if(value.type<6||value.type==N_LONG){if(value.type==N_STRING){std::string out="& \"";for(char c:value.s){if(c=='$'||c=='"')out+='$';if(c=='\n')out+="$n";else out+=c;}return out+"\"";}return value.type==0?"Null":value.text();}
    if(!value.object)return "Null";
    const N_Object& object=*value.object;std::string name=object.definition().name;size_t at=name.rfind("::");if(at!=std::string::npos)name=name.substr(at+2);
    int collection=ContainerKind(value);if(!collection)return name+"#"+std::to_string(object.identity);
    if(depth>=4||!seen.insert(&object).second)return "<cycle-or-depth>";std::string out=name+" (";size_t total=0;for(size_t i=0;i<object.fields.size();++i)if(collection!=native::MapType||object.fields[i].type!=0)++total;size_t limit=std::min(total,(size_t)24),shown=0;
    for(size_t i=0;i<object.fields.size()&&shown<limit;++i){if(collection==native::MapType&&object.fields[i].type==0)continue;if(collection==native::MapType&&i%2==0)out+=" Pair";out+=" "+render_value(object.fields[i],seen,depth+1);++shown;}if(limit<total)out+=" ...";seen.erase(&object);return out+" )";
}
std::string ObjectText(const N_Value& value){std::set<const N_Object*> seen;return render_value(value,seen,0);}
bool ObjectEqual(const N_Value& a,const N_Value& b){
    if((a.type>0&&a.type<6)||(b.type>0&&b.type<6))throw std::runtime_error("Object comparison requires objects or Null");
    if(!a.object||!b.object)return !a.object&&!b.object;
    if(a.object->definition().is_class||b.object->definition().is_class)return a.object==b.object;
    if(a.type!=b.type)return false;size_t i=0,j=0,step=a.type==native::MapType?2:1;for(;;){
        while(i<a.object->fields.size()&&a.type==native::MapType&&a.object->fields[i].type==0)i+=2;while(j<b.object->fields.size()&&b.type==native::MapType&&b.object->fields[j].type==0)j+=2;
        if(i==a.object->fields.size()||j==b.object->fields.size())return i==a.object->fields.size()&&j==b.object->fields.size();
        const N_Value& x=a.object->fields[i];const N_Value& y=b.object->fields[j];if(x.type>=6&&x.type!=N_LONG){if(!ObjectEqual(x,y))return false;}else if(x.type==N_STRING?x.s!=y.s:x.type==N_LONG&&y.type==N_LONG?x.l!=y.l:x.number()!=y.number())return false;i+=step;j+=step;
    }
}
// Every reference-class instance is arena-owned, so clearing those fields
// breaks every possible cycle without allocating during failure unwinding.
ObjectHeap::~ObjectHeap(){
    for(auto& object:objects){object->registered=false;object->gc_owner=nullptr;object->fields.clear();}
    const auto path=vsh::environment("VERYSH_ALLOCATION_STATS");if(!path.empty())try{
        const auto& s=allocation_stats;std::ofstream out(std::filesystem::u8path(path),std::ios::app);
        out<<"{\"cumulative\":true,\"heap_objects\":"<<s.heap<<",\"pooled_objects\":"<<s.pooled
           <<",\"struct_copies\":"<<s.copies<<",\"elided_copies\":"<<s.elided<<",\"pool_upstream_blocks\":"<<s.pool_blocks
           <<",\"pool_upstream_bytes\":"<<s.pool_bytes<<",\"collections\":"<<s.collections
           <<",\"gc_scanned\":"<<s.gc_scanned<<",\"gc_edges\":"<<s.gc_edges<<",\"gc_reclaimed\":"<<s.gc_reclaimed<<",\"gc_ms\":"<<s.gc_ms
           <<",\"native_objects\":"<<s.native_objects<<",\"native_aux\":"<<s.native_aux<<",\"native_collections\":"<<s.native_collections<<",\"native_scanned\":"<<s.native_scanned<<",\"native_reclaimed\":"<<s.native_reclaimed<<",\"native_gc_ms\":"<<s.native_gc_ms<<"}\n";
    }catch(...){}
}
N_Value ObjectHeap::make(int type,int depth,bool local){
    if(type<6||type==N_LONG||type==127)return N_Value(type);if(depth>128)throw std::runtime_error("Struct nesting exceeds 128");
    local=local&&EscapeOptimizationsEnabled();
    if(!local&&!collecting&&(allocation_debt>=collection_budget||allocation_bytes>=byte_budget))collect();
    std::shared_ptr<N_Object> object;
    if(local){if(!local_pool)local_pool=std::make_shared<ObjectPool>();object=std::allocate_shared<N_Object>(LocalAllocator<N_Object>(local_pool));++allocation_stats.pooled;}
    else{object=std::shared_ptr<N_Object>(new N_Object);object->registered=true;object->gc_owner=this;objects.push_back(object);++allocation_debt;allocation_bytes+=sizeof(N_Object);++allocation_stats.heap;}
    object->types=&types;object->dynamic_type=type;object->identity=next++;
    const native::ObjectType& definition=types.at(type-6);object->fields.reserve((definition.base==native::ListType||definition.base==native::MapType)?0:definition.fields.size());if(!local)allocation_bytes+=object->fields.capacity()*sizeof(N_Value);if(definition.base!=native::ListType&&definition.base!=native::MapType)for(const auto& field:definition.fields){
        N_Value value(field.type);if(field.type>=6&&field.type!=N_LONG&&field.type!=127&&!types.at(field.type-6).is_class)value=make(field.type,depth+1,local);object->fields.push_back(value);}
    N_Value result(type);result.object=object;return result;
}
void ObjectHeap::collect(){
    if(collecting)return;
    collecting=true;struct Guard{bool& flag;~Guard(){flag=false;}}guard{collecting};
    const auto started=std::chrono::steady_clock::now();
    ++allocation_stats.collections;
    // Intrusive scratch data replaces three allocation-heavy pointer trees.
    // Discover value-struct clones without adopting another runtime's objects.
    for(auto& o:objects){o->gc_incoming=0;o->gc_live=false;}
    for(size_t i=0;i<objects.size();++i)for(const auto& field:objects[i]->fields)if(field.object&&!field.object->gc_owner){
        auto& child=field.object;child->registered=true;child->gc_owner=this;child->gc_incoming=0;child->gc_live=false;objects.push_back(child);
    }
    allocation_stats.gc_scanned+=objects.size();
    for(const auto& o:objects)for(const auto& field:o->fields)if(field.object&&field.object->gc_owner==this){++field.object->gc_incoming;++allocation_stats.gc_edges;}
    std::vector<N_Object*> pending;pending.reserve(objects.size());
    for(const auto& o:objects)if((size_t)o.use_count()>1+o->gc_incoming){o->gc_live=true;pending.push_back(o.get());}
    verysh_gc::mark(pending,[&](N_Object* o,auto&& visitor){for(const auto& field:o->fields)if(field.object&&field.object->gc_owner==this)visitor(field.object.get());});
    // Compact the registry before releasing fields/finalizers. Reentrant
    // allocation can append safely and cannot start a nested collection.
    std::vector<std::shared_ptr<N_Object>> dead;dead.reserve(objects.size());size_t live=0;
    for(auto& o:objects)if(o->gc_live)objects[live++]=std::move(o);else{o->registered=false;o->gc_owner=nullptr;dead.push_back(std::move(o));}
    objects.resize(live);allocation_stats.gc_reclaimed+=dead.size();
    size_t live_bytes=0;for(const auto& o:objects){live_bytes+=sizeof(N_Object)+o->fields.capacity()*sizeof(N_Value)+o->text.capacity()+o->origin.capacity();if(o->map_index)live_bytes+=o->map_index->bucket_count()*sizeof(void*)+o->map_index->size()*64;for(const auto& f:o->fields)if(f.type==N_STRING&&f.s.size()>15)live_bytes+=f.s.capacity();}
    allocation_debt=allocation_bytes=0;byte_budget=verysh_gc::next_byte_budget(live_bytes);
    collection_budget=verysh_gc::next_budget(live);
    for(auto& o:dead)o->fields.clear();
    dead.clear();
    allocation_stats.gc_ms+=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-started).count();
}
void ObjectHeap::charge(size_t bytes,bool immediate){allocation_bytes+=bytes;if(immediate)poll();}
void ObjectHeap::poll(){if(!collecting&&(allocation_bytes>=byte_budget||allocation_debt>=collection_budget))collect();}
