#ifndef VERYSH_OBJECTS_H
#define VERYSH_OBJECTS_H
#include "native.h"
#include <functional>
struct N_Object {
    const std::vector<native::ObjectType>* types;
    int dynamic_type;
    unsigned long identity;
    std::vector<N_Value> fields;
    std::string text,origin;
    std::vector<std::string> names;
    std::shared_ptr<void> resource;
    std::function<void()> finalize;
    N_Object():types(NULL),dynamic_type(0),identity(0){}
    ~N_Object(){if(finalize)try{finalize();}catch(...){}}
    const native::ObjectType& definition()const{return types->at(dynamic_type-6);}
};
N_Value ObjectConvert(const N_Value& value,int type);
std::string ObjectText(const N_Value& value);
bool ObjectIsA(const N_Object& object,int type);
bool ObjectEqual(const N_Value& a,const N_Value& b);
const std::vector<native::ObjectType>* SetObjectTypes(const std::vector<native::ObjectType>* types);
class ObjectHeap {
    const std::vector<native::ObjectType>& types;
    std::vector<std::shared_ptr<N_Object> > objects;
    unsigned long next;
public:
    explicit ObjectHeap(const std::vector<native::ObjectType>& t):types(t),next(1){}
    ~ObjectHeap();
    N_Value make(int type,int depth=0);
    void collect();
};
#endif
