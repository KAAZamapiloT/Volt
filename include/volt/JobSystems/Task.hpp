#pragma once
#include <atomic>
#include <cstdint>
#include <new>
#include <cassert>
#include "volt/types/EngineTypes.hpp"

namespace volt{
    struct alignas(64) Task{
    using InvokeFn = void(*)(Task&)noexcept;

    static constexpr usize kMaxSuccessors=4;
    static constexpr usize kStorageSize=80;

    std::atomic<std::uint32_t> pending{1};
    InvokeFn invoke = nullptr;

    std::uint32_t successor_count = 0;
    Task* successors[kMaxSuccessors]{};
    alignas(16)std::byte storage[kStorageSize];


    template<typename F>
    void emplace(F&&f){
        using Fn=std::decay_t<F>;

        static_assert(sizeof(Fn)<=kStorageSize,"capture too large" );
        static_assert(alignof(Fn)<=16,"capture over=aligned" );

        ::new(static_cast<void*>(storage))Fn(std::forward<F>(f));
        invoke=[](Task&t)noexcept{
          Fn*fn=std::launder(reinterpret_cast<Fn*>(t.storage));
          (*fn)();
           fn->~Fn();
        };
    }

    void precede(Task&next){
        assert(successor_count<kMaxSuccessors);
        successors[successor_count++]=&next;

        next.pending.fetch_add(1,std::memory_order_relaxed);
    }
      bool release(){
          return pending.fetch_sub(1,std::memory_order_acq_rel)==1;
      }

    };

}
