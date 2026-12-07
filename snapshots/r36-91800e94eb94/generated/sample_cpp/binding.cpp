#include "../../samples/cpp/counter.hpp"
#include "../../lib/cabi_support.h"
#include <memory>
#include <unordered_map>
#include <typeindex>
using cabi::Json;
struct Slot{std::shared_ptr<void> object;std::type_index type;};
static std::unordered_map<long long,Slot> objects;static long long next_id=1;
template<class T> Json keep(std::shared_ptr<T> p){if(!p)return nullptr;long long id=next_id++;objects.emplace(id,Slot{p,typeid(T)});return Json{{"$native",id}};}
template<class T> std::shared_ptr<T> object(const Json& j){auto& slot=objects.at(j.at("$native").get<long long>());if(slot.type!=typeid(T))throw std::runtime_error("Native class type mismatch");return std::static_pointer_cast<T>(slot.object);}
struct CallbackGuard{uint64_t& slot;uint64_t previous;CallbackGuard(uint64_t& s,uint64_t n):slot(s),previous(s){s=n;}~CallbackGuard(){slot=previous;}};
static Point read_Point(const Json& j){Point v{};v.X=j.at("X").get<double>();v.Y=j.at("Y").get<double>();return v;}
static Json write(const Point& v){return Json{{"X",v.X},{"Y",v.Y}};}
static thread_local uint64_t Apply_callback_1_id;static int Apply_callback_1(int a0){return cabi::callback(Apply_callback_1_id,Json::array({a0})).get<int>();}
static Json dispatch(const std::string& name,const Json& args){if(name=="$release"){objects.erase(args.at(0).at("$native").get<long long>());return true;}if(name=="$method:Release")return dispatch("$release",args);if(name=="$method:Add" && objects.at(args.at(0).at("$native").get<long long>()).type==typeid(Counter))return dispatch("Counter_Add",args);
if(name=="$method:Get" && objects.at(args.at(0).at("$native").get<long long>()).type==typeid(Counter))return dispatch("Counter_Get",args);if(name=="LengthSquared"){if(args.size()!=1)throw std::runtime_error("Argument count");auto value=LengthSquared(read_Point(args.at(0)));return Json(value);}
if(name=="Scale"){if(args.size()!=2)throw std::runtime_error("Argument count");std::vector<float> buffer0=args.at(0).get<std::vector<float>>();if(buffer0.size()!=args.at(1).get<size_t>())throw std::runtime_error("Buffer length mismatch");Scale(buffer0.data(),args.at(1).get<int>());return Json{{"result",nullptr},{"Data",buffer0}};}
if(name=="Apply"){if(args.size()!=2)throw std::runtime_error("Argument count");CallbackGuard guard1(Apply_callback_1_id,args.at(1).at("$function").get<uint64_t>());auto value=Apply(args.at(0).get<int>(),&Apply_callback_1);return Json(value);}
if(name=="AddLong"){if(args.size()!=2)throw std::runtime_error("Argument count");auto value=AddLong(args.at(0).get<long long>(),args.at(1).get<long long>());return Json(value);}
if(name=="Counter_Create"){if(args.size()!=1)throw std::runtime_error("Argument count");return keep(std::make_shared<Counter>(args.at(0).get<int>()));}
if(name=="Counter_Add"){if(args.size()!=2)throw std::runtime_error("Argument count");auto value=object<Counter>(args.at(0))->Add(args.at(1).get<int>());return Json(value);}
if(name=="Counter_Get"){if(args.size()!=1)throw std::runtime_error("Argument count");auto value=object<Counter>(args.at(0))->Get();return Json(value);} throw std::runtime_error("Unknown binding: "+name);}
static int invoke(const char* name,const VshValue* values,size_t count,VshValue* result,VshError* error){return cabi::invoke(dispatch,name,values,count,result,error);}
extern "C" __declspec(dllexport) const VshLibrary* vsh_library_init_v2(){++cabi::clients;static VshLibrary api={2,sizeof(void*)*8,R"META([{"name": "LengthSquared", "parameters": ["p"], "result": "double", "cpp": "LengthSquared", "annotations": {}}, {"name": "Scale", "parameters": ["Data", "Count"], "result": "void", "cpp": "Scale", "annotations": {"parameters": {"Data": {"buffer": "inout", "element": "float", "length": "Count", "ownership": "borrowed"}}}}, {"name": "Apply", "parameters": ["Value", "Callback"], "result": "int", "cpp": "Apply", "annotations": {"parameters": {"Callback": {"callback": {"parameters": ["int"], "result": "int", "lifetime": "call"}}}}}, {"name": "AddLong", "parameters": ["a", "b"], "result": "long long", "cpp": "AddLong", "annotations": {}}, {"name": "Counter_Create", "parameters": ["initial"], "result": "Counter *", "cpp": "Counter", "annotations": {}}, {"name": "Counter_Add", "parameters": ["Object", "n"], "result": "int", "cpp": "Counter::Add", "annotations": {}}, {"name": "Counter_Get", "parameters": ["Object"], "result": "int", "cpp": "Counter::Get", "annotations": {}}])META",invoke,cabi::release,cabi::set_host};return &api;}
extern "C" __declspec(dllexport) void vsh_library_close_v2(){std::lock_guard<std::recursive_mutex> lock(cabi::mutex);if(--cabi::clients==0)objects.clear();}
