#pragma  once
#include "volt/DB/SlotMap.hpp"
#include "tuple"
#include "type_traits"
/// <summary>
/// collection of slot map
/// </summary>

namespace volt {

    template<class...Ts>
	class Domain {
    public:
        explicit Domain(SlotMap<Ts>&...maps):maps_(maps...){};

        template<class Fn> void each(Fn&&fn){
            std::apply([&](auto&...m){
               (run(m,fn),...);
            },maps_);
        }
    private:
    std::tuple<SlotMap<Ts>&...> maps_;
    template<class T,class Fn> static void run(SlotMap<T>&m,Fn&fn){
        if constexpr(std::is_invocable_v<Fn&,T&>)
            for(usize i:m.alive_indices()) fn(m.get({i,0}));
    }
	};

}
