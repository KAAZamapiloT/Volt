#pragma once
#include <volt/types/EngineTypes.hpp>
#include <atomic>
#include "volt/Containers/DynamicBitMap.hpp"
namespace volt {

    using ComponentType = u32;
	using ComponentMask = DynamicBitMap;
    inline std::atomic<ComponentType> NextComponentType{0};

    template<typename T>
    ComponentType GetComponentType() {
        static const ComponentType type =
            NextComponentType.fetch_add(1,std::memory_order_relaxed);
        return type;
    }

    template<typename T>
    inline ComponentMask GetComponentMask() {
        ComponentMask mask;
        mask.set(GetComponentType<T>());
        return mask;
    }

} // namespace volt
