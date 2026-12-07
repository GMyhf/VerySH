#ifndef VERYSH_LIBRARY_SUPPORT_H
#define VERYSH_LIBRARY_SUPPORT_H
#include "../include/plugin.h"
#include <map>
#include <memory>
#include <vector>
#include <stdexcept>
#include <mutex>
namespace support {
struct Mutex {std::recursive_mutex cs;};
struct Lock {std::lock_guard<std::recursive_mutex> lock;explicit Lock(Mutex& m):lock(m.cs){}};
template<class T> class Handles {
    Mutex mutex;std::map<int,std::shared_ptr<T> > objects;int next;
public:
    Handles():next(1){}
    int add(const std::shared_ptr<T>& value){Lock lock(mutex);if(next<=0||objects.size()>=4096)throw std::runtime_error("Handle limit exceeded");int id=next++;objects[id]=value;return id;}
    std::shared_ptr<T> get(int id){Lock lock(mutex);auto it=objects.find(id);if(it==objects.end())throw std::runtime_error("Invalid or released handle");return it->second;}
    void erase(int id){Lock lock(mutex);if(!objects.erase(id))throw std::runtime_error("Invalid or released handle");}
    void clear(){Lock lock(mutex);objects.clear();}
};
inline int I(void* a[],size_t n){return *static_cast<int*>(a[n]);}
inline double D(void* a[],size_t n){return *static_cast<double*>(a[n]);}
inline const std::string& S(void* a[],size_t n){return *static_cast<std::string*>(a[n]);}
inline bool B(void* r,bool v=true){*static_cast<bool*>(r)=v;return false;}
inline bool R(void* r,int v){*static_cast<int*>(r)=v;return false;}
inline uint32_t wait_time(int ms){if(ms<0||ms>30000)throw std::runtime_error("Timeout must be 0..30000 ms");return (uint32_t)ms;}
}
#endif
