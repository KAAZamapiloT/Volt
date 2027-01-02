
#pragma once
#include <volt/ECS/Registry.hpp>
#include <utility>
#include<cassert>
#include <functional>
namespace  volt{


    class CommandBuffer{
     public:

         void destroy(Entity e){
             commands_.push_back([e](Registry&r){r.DestroyEntity(e);});
         }
         template<typename T>
         void add(Entity e,T component){
             commands_.push_back([e,c=std::move(component)](Registry&r)mutable{
                 if(r.IsAlive(e)){
                     r.emplaceComponent<T>(e,std::move(c));
                 }
             });
         }
         template<typename T>
         void remove(Entity e){

             commands_.push_back([e](Registry&r){
                 if(r.IsAlive(e)){
                     r.removeComponent<T>(e);
                 }
             });

         }

         void flush(Registry& r){
             assert(!flushing_ && "nested flush");
                 struct Reset {
                  CommandBuffer& b;
                  ~Reset() { b.running_.clear(); b.flushing_ = false; }
                 } reset{*this};

                flushing_=true;
                running_.swap(commands_);
             for(auto&cmd:running_){
                 cmd(r);
             }
         }
     private:
         std::vector<std::function<void(Registry&)>> commands_;
         std::vector<std::function<void(Registry&)>> running_;

         bool flushing_=false;
    }
    ;}
