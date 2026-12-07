// Shared invariant checks for parameterized containers. Included by objects.cpp.
std::string GenericTypeName(const std::vector<native::ObjectType>& types,int type,int depth){
    if(depth>24)return "...";
    static const char* names[]={"Null","Bool","Char","Int","Double","String"};
    if(type>=0&&type<6)return names[type];if(type==N_LONG)return "Long";if(type==native::AnyValue)return "Any";
    const auto& t=types.at(type-6);
    if(t.base==native::ListType)return "Type List ( "+GenericTypeName(types,t.fields.at(0).type,depth+1)+" )";
    if(t.base==native::MapType)return "Type Map ( String "+GenericTypeName(types,t.fields.at(1).type,depth+1)+" )";
    return t.name;
}
namespace {
struct ContainerAdoption {
    const std::vector<native::ObjectType>& types;
    std::map<N_Object*,int> changes;
    explicit ContainerAdoption(const std::vector<native::ObjectType>& t):types(t){}
    bool same_container(int a,int b)const{
        const auto& x=types.at(a-6);const auto& y=types.at(b-6);
        if(ContainerKind(x)!=ContainerKind(y)||x.fields.size()!=y.fields.size())return false;
        for(size_t i=0;i<x.fields.size();++i)if(x.fields[i].type!=y.fields[i].type)return false;
        return true;
    }
    void check(const N_Value& value,int wanted,int depth=0){
        if(depth>128)throw std::runtime_error("Generic value nesting exceeds 128");
        if(wanted==native::AnyValue)return;
        if(wanted<6||wanted==N_LONG){
            if(value.type!=wanted)throw std::runtime_error("Generic type mismatch: expected "+GenericTypeName(types,wanted)+", got "+GenericTypeName(types,value.type));
            return;
        }
        const auto& target=types.at(wanted-6);
        if(!value.object){if(value.type==0&&target.is_class)return;throw std::runtime_error("Generic type mismatch: non-null object expected");}
        int kind=ContainerKind(target);
        if(kind){
            if(ContainerKind(value)!=kind)throw std::runtime_error("Generic container kind mismatch");
            if(wanted==native::ListType||wanted==native::MapType)return;
            auto planned=changes.find(value.object.get());
            if(planned!=changes.end()){if(!same_container(planned->second,wanted))throw std::runtime_error("Shared container requires incompatible generic types");return;}
            const auto& actual=value.object->definition();
            if(actual.base==native::ListType||actual.base==native::MapType){
                if(!same_container(value.object->dynamic_type,wanted))throw std::runtime_error("Generic containers are invariant: incompatible element types");
                return;
            }
            changes[value.object.get()]=wanted;
            const auto& fields=value.object->fields;
            if(kind==native::ListType){for(const auto& field:fields)check(field,target.fields.at(0).type,depth+1);}
            else for(size_t i=0;i<fields.size();i+=2)if(fields[i].type!=0){check(fields[i],N_STRING,depth+1);check(fields[i+1],target.fields.at(1).type,depth+1);}
            return;
        }
        if(!ObjectIsA(*value.object,wanted)||(!target.is_class&&value.type!=wanted))
            throw std::runtime_error("Generic object type mismatch: expected "+GenericTypeName(types,wanted));
    }
    void commit(){for(auto item:changes){item.first->dynamic_type=item.second;item.first->types=&types;}}
};
}
void CheckContainerWrite(N_Object& object,const N_Value& value){
    const auto& definition=object.definition();
    if(definition.base!=native::ListType&&definition.base!=native::MapType)return;
    const auto* types=object_types_current?object_types_current:object.types;
    ContainerAdoption adoption(*types);adoption.check(value,definition.fields.at(definition.base==native::ListType?0:1).type);adoption.commit();
}
N_Value ConvertContainer(const N_Value& value,int type){
    const auto* types=object_types_current?object_types_current:value.object->types;
    ContainerAdoption adoption(*types);adoption.check(value,type);adoption.commit();N_Value result=value;result.type=type;return result;
}
