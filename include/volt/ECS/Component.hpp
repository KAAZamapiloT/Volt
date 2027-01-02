#pragma once
#include <volt/types/EngineTypes.hpp>
#include <atomic>
#include <volt/Containers/DynamicBitMap.hpp>
#include <type_traits>
namespace volt {

    using ComponentType = u32;
	using ComponentMask = DynamicBitMap;
    inline std::atomic<ComponentType> NextComponentType{0};

    template<typename T>
    ComponentType GetComponentType() {

        if constexpr(!std::is_same_v<T,std::remove_cvref_t<T>>){
            return GetComponentType<std::remove_cvref_t<T>>();
        }else{
            static const ComponentType type =
                NextComponentType.fetch_add(1,std::memory_order_relaxed);
            return type;
        }

    }

    template<typename T>
    inline ComponentMask GetComponentMask() {
        ComponentMask mask;
        mask.set(GetComponentType<T>());
        return mask;
    }

} // namespace volt
