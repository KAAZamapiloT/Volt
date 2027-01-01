#pragma once

#include <cstdlib>
#include <stdexcept>
#include <volt/types/EngineTypes.hpp>
#include <cassert>
#include "string"
#include "volt/Containers/DynamicBitMap.hpp"
namespace volt {

    using ComponentType = u32;
	using ComponentMask = DynamicBitMap;
    inline ComponentType NextComponentType = 0;

    template<typename T>
    ComponentType GetComponentType() {
        static const ComponentType type = NextComponentType++;
        return type;
    }

    template<typename T>
    inline ComponentMask GetComponentMask() {
        ComponentMask mask;
        mask.set(GetComponentType<T>());
        return mask;
    }

} // namespace volt
