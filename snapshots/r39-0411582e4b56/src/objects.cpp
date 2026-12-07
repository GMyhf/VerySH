#include "objects.h"
#include <set>
static thread_local const std::vector<native::ObjectType>* object_types_current=nullptr;
const std::vector<native::ObjectType>* SetObjectTypes(const std::vector<native::ObjectType>* types){auto old=object_types_current;object_types_current=types;return old;}
bool ObjectIsA(const N_Object& o,int type){int actual=o.dynamic_type;while(actual>=6){if(actual==type)return true;actual=o.types->at(actual-6).base;}return false;}
bool IsStructValue(const N_Value& value){return value.type>=6&&value.type!=N_LONG&&value.object&&!value.object->definition().is_class;}
N_Value ObjectConvert(const N_Value& value,int type){
    if(type<6||(value.type>0&&value.type<6))throw std::runtime_error("Object and primitive types cannot be implicitly converted");
    if(!value.object){auto types=object_types_current;if(!types||!types->at(type-6).is_class)throw std::runtime_error("Null requires a class type");N_Value result(type);return result;}
    if(!ObjectIsA(*value.object,type))throw std::runtime_error("Incompatible object type");
    N_Value result=value;result.type=type;
    if(!value.object->definition().is_class){
        if(value.type!=type)throw std::runtime_error("Struct types must match exactly");
        result.object.reset(new N_Object(*value.object));
        for(N_Value& field:result.object->fields)if(field.type>=6&&field.type!=N_LONG)field=ObjectConvert(field,field.type);
    }
    return result;
}
static std::string render_value(const N_Value& value,std::set<const N_Object*>& seen,int depth){
    if(value.type<6||value.type==N_LONG){if(value.type==N_STRING){std::string out="& \"";for(char c:value.s){if(c=='$'||c=='"')out+='$';if(c=='\n')out+="$n";else out+=c;}return out+"\"";}return value.type==0?"Null":value.text();}
    if(!value.object)return "Null";
    const N_Object& object=*value.object;std::string name=object.definition().name;size_t at=name.rfind("::");if(at!=std::string::npos)name=name.substr(at+2);
    if(value.type!=native::ListType&&value.type!=native::MapType)return name+"#"+std::to_string(object.identity);
    if(depth>=4||!seen.insert(&object).second)return "<cycle-or-depth>";std::string out=name+" (";size_t total=0;for(size_t i=0;i<object.fields.size();++i)if(value.type!=native::MapType||object.fields[i].type!=0)++total;size_t limit=std::min(total,(size_t)24),shown=0;
    for(size_t i=0;i<object.fields.size()&&shown<limit;++i){if(value.type==native::MapType&&object.fields[i].type==0)continue;if(value.type==native::MapType&&i%2==0)out+=" Pair";out+=" "+render_value(object.fields[i],seen,depth+1);++shown;}if(limit<total)out+=" ...";seen.erase(&object);return out+" )";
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
ObjectHeap::~ObjectHeap(){for(auto& object:objects)object->fields.clear();}
N_Value ObjectHeap::make(int type,int depth){
    if(type<6||type==N_LONG||type==127)return N_Value(type);if(depth>128)throw std::runtime_error("Struct nesting exceeds 128");
    if(objects.size()>=1024&&(objects.size()%256)==0)collect();
    std::shared_ptr<N_Object> object(new N_Object);object->types=&types;object->dynamic_type=type;object->identity=next++;objects.push_back(object);
    const native::ObjectType& definition=types.at(type-6);for(const auto& field:definition.fields){
        N_Value value(field.type);if(field.type>=6&&field.type!=N_LONG&&field.type!=127&&!types.at(field.type-6).is_class)value=make(field.type,depth+1);object->fields.push_back(value);}
    N_Value result(type);result.object=object;return result;
}
void ObjectHeap::collect(){
    std::map<N_Object*,long> internal;for(auto& o:objects)internal[o.get()]=1;
    // Value structs may have been cloned outside the arena. Discover their
    // internal links too, so cycle tracing accounts for every owned edge.
    for(size_t i=0;i<objects.size();++i)for(const N_Value& f:objects[i]->fields)if(f.object&&!internal.count(f.object.get())){internal[f.object.get()]=1;objects.push_back(f.object);}
    std::map<N_Object*,long> incoming;for(auto& o:objects)for(const N_Value& f:o->fields)if(f.object)++incoming[f.object.get()];
    std::set<N_Object*> live;std::vector<N_Object*> stack;for(auto& o:objects)if(o.use_count()>1+incoming[o.get()]){live.insert(o.get());stack.push_back(o.get());}
    while(!stack.empty()){N_Object* o=stack.back();stack.pop_back();for(const N_Value& f:o->fields)if(f.object&&live.insert(f.object.get()).second)stack.push_back(f.object.get());}
    for(auto& o:objects)if(!live.count(o.get()))o->fields.clear();
    objects.erase(std::remove_if(objects.begin(),objects.end(),[&](const std::shared_ptr<N_Object>& o){return !live.count(o.get());}),objects.end());
}
