#include "../support.h"
#include <deque>
#include <condition_variable>
using namespace support;
namespace {
struct Queue {Mutex mutex;std::deque<std::string> values;size_t capacity;std::condition_variable_any ready;bool closed=false;explicit Queue(int n):capacity(n){}};
Handles<Queue> queues;
bool __cdecl create(void* a[],void* r){int n=I(a,0);if(n<1||n>4096)throw std::runtime_error("Queue capacity must be 1..4096");return R(r,queues.add(std::shared_ptr<Queue>(new Queue(n))));}
bool __cdecl push(void* a[],void* r){auto q=queues.get(I(a,0));Lock lock(q->mutex);if(S(a,1).size()>65536)throw std::runtime_error("Queue message exceeds 64 KiB");if(q->closed||q->values.size()>=q->capacity)return B(r,false);q->values.push_back(S(a,1));q->ready.notify_all();return B(r);}
bool __cdecl pop(void* a[],void* r){auto q=queues.get(I(a,0));auto budget=wait_time(I(a,2));std::unique_lock<std::recursive_mutex> lock(q->mutex.cs);q->ready.wait_for(lock,std::chrono::milliseconds(budget),[&]{return q->closed||!q->values.empty();});if(q->values.empty())return B(r,false);*static_cast<std::string*>(a[1])=q->values.front();q->values.pop_front();return B(r);}
bool __cdecl close(void* a[],void* r){auto q=queues.get(I(a,0));Lock lock(q->mutex);q->closed=true;q->ready.notify_all();return B(r);}
bool __cdecl release(void* a[],void* r){close(a,r);queues.erase(I(a,0));return B(r);}
bool __cdecl cleanup(void*[],void* r){queues.clear();return B(r);}
const PluginFunction entries[]={
    {"QueueCreate","ii",create,"QueueCreate(capacity) creates a bounded thread-safe String queue (1..4096 messages)."},
    {"QueuePush","bis",push,"QueuePush(queue,text) returns False if full or closed. Messages are copied; maximum 64 KiB."},
    {"QueuePop","biSi",pop,"QueuePop(queue,String destination,timeoutMs) waits 0..30000 ms. False preserves destination; closed queues drain existing messages."},
    {"QueueClose","bi",close,"QueueClose(queue) rejects new messages and wakes waiting consumers."},
    {"QueueRelease","bi",release,"QueueRelease(queue) closes and invalidates the handle."},
    {"Eeg","b",cleanup,"Internal cleanup; all workers are joined before library cleanup."}
};
}
extern "C" __declspec(dllexport) bool dllinit(Setfunc set){RegisterFunctions(set,entries,sizeof(entries)/sizeof(entries[0]));return false;}
extern "C" __declspec(dllexport) void dlldoc(Setdoc set){
#include "../../.cache/library-docs/threads.inc"
}

extern "C" __declspec(dllexport) bool Eeg(void* a[],void* r){return cleanup(a,r);}
