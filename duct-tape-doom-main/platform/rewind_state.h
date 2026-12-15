#pragma once
#include "../linuxdoom-1.10/p_rewind.h"
#include <type_traits>
#include <vector>
#include <cstdint>
#include <new>
#include <utility>
namespace doomrewind {
template<class T> void vector(std::vector<T> &values) {
    static_assert(std::is_trivially_copyable_v<T>);
    size_t size=values.size();REWIND_STATE(size);
    if(P_RewindRestoring())values.resize(size);
    if(size)P_RewindBytes(values.data(),size*sizeof(T));
}
/* Nontrivial C++ state uses its own copy constructor, never memcpy. */
template<class T> void object(T &value,size_t extraBytes=0) {
    if(P_RewindRestoring())return;
    struct Copy {T *destination;T saved;};
    auto *copy=new Copy{&value,value};
    P_RewindAttach(copy,sizeof(Copy)+extraBytes,
        +[](void *p){auto *c=static_cast<Copy*>(p);
            if constexpr(std::is_copy_assignable_v<T>) *c->destination=c->saved;
            else {T next(c->saved);c->destination->~T();new(c->destination)T(std::move(next));}
        },
        +[](void *p){delete static_cast<Copy*>(p);});
}
}
