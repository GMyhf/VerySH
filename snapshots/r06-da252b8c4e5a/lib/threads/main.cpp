#include "../support.h"
#include <deque>
using namespace support;
namespace {
struct Queue {Mutex mutex;std::deque<std::string> values;size_t capacity;HANDLE ready;bool closed;
    explicit Queue(int n):capacity(n),ready(CreateEventA(NULL,TRUE,FALSE,NULL)),closed(false){if(!ready)throw std::runtime_error("Cannot create queue event");}
    ~Queue(){CloseHandle(ready);}
};
Handles<Queue> queues;
bool __cdecl create(void* a[],void* r){int n=I(a,0);if(n<1||n>4096)throw std::runtime_error("Queue capacity must be 1..4096");return R(r,queues.add(std::shared_ptr<Queue>(new Queue(n))));}
bool __cdecl push(void* a[],void* r){auto q=queues.get(I(a,0));Lock lock(q->mutex);if(S(a,1).size()>65536)throw std::runtime_error("Queue message exceeds 64 KiB");if(q->closed||q->values.size()>=q->capacity)return B(r,false);q->values.push_back(S(a,1));SetEvent(q->ready);return B(r);}
bool __cdecl pop(void* a[],void* r){auto q=queues.get(I(a,0));DWORD budget=wait_time(I(a,2)),start=GetTickCount();for(;;){
    {Lock lock(q->mutex);if(!q->values.empty()){*static_cast<std::string*>(a[1])=q->values.front();q->values.pop_front();if(q->values.empty()&&!q->closed)ResetEvent(q->ready);return B(r);}if(q->closed)return B(r,false);}
    DWORD elapsed=GetTickCount()-start;if(elapsed>=budget)return B(r,false);DWORD result=WaitForSingleObject(q->ready,budget-elapsed);if(result==WAIT_TIMEOUT)return B(r,false);if(result!=WAIT_OBJECT_0)throw std::runtime_error("Queue wait failed");}}
bool __cdecl close(void* a[],void* r){auto q=queues.get(I(a,0));Lock lock(q->mutex);q->closed=true;SetEvent(q->ready);return B(r);}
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
extern "C" __declspec(dllexport) void dlldoc(Setdoc set){RegisterDocuments(set,entries,sizeof(entries)/sizeof(entries[0]));set("threads","Real Windows worker threads with isolated script variables. Core ThreadStart/Join/Stop/Result plus bounded String queues. Workers use Def functions with one String argument; globals are not copied. Load libraries before ThreadStart. Join before releasing shared queue handles.");
#include "../../.cache/library-docs/threads.inc"
}

extern "C" __declspec(dllexport) bool Eeg(void* a[],void* r){return cleanup(a,r);}
