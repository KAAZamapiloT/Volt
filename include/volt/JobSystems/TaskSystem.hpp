#pragma once
#include "volt/types/EngineTypes.hpp"
#include "volt/JobSystems/Task.hpp"
#include "volt/JobSystems/ThreadPool.hpp"
#include <memory>
#include <utility>
#include "vector"
#include "cassert"
namespace volt{
    class TaskSystem{
    public:

        explicit TaskSystem(usize workers):pool_(workers){

        }
        ~TaskSystem() { wait(); }
        template<class F>
        Task&Create(F&&f){
            Task& t=*tasks.emplace_back(std::make_unique<Task>());
            t.emplace(std::forward<F>(f));
            return t;
        }

        void submit(Task&t){
            if(t.release()) push(t);
        }
        void wait(){
            pool_.wait();
            #ifndef NDEBUG
                for (const auto& t : tasks)
                    assert(t->pending.load() == 0 && "task never ran");
            #endif
            tasks.clear();
        }

    private:
        std::vector<std::unique_ptr<Task>> tasks;
        void push(Task&t){
            pool_.submit([this,&t]{
                     t.invoke(t);
                     for(std::uint32_t i=0;i<t.successor_count;++i){
                         submit(*t.successors[i]);
                     }

            });
        }
        thread_pool pool_;


    };
}
