#pragma once
#include <algorithm>
#include <cstddef>
#include <vector>
namespace verysh_gc {
inline size_t next_budget(size_t live){return std::max(size_t(1024),live+live/2);}
inline size_t next_byte_budget(size_t live){return std::max(size_t(4*1024*1024),live/2);}
// Shared nonmoving marking primitive. The VM infers roots from refcounts;
// typed native code provides precise compiler-generated shadow roots.
template<class Node,class Visit>
void mark(std::vector<Node*>& pending,Visit&& visit){
    while(!pending.empty()){
        Node* current=pending.back();pending.pop_back();
        visit(current,[&](Node* child){if(child&&!child->gc_live){child->gc_live=true;pending.push_back(child);}});
    }
}
}
