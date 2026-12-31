#pragma once

#include <volt/types/EngineTypes.hpp>
#include <cassert>

namespace volt {

    using ComponentType = u32;

    inline ComponentType NextComponentType = 0;

    template<typename T>
    ComponentType GetComponentType() {
        static const ComponentType type = NextComponentType++;
        assert(type < MaxComponents && "Volt ECS exceeded MaxComponents");
        return type;
    }

    template<typename T>
    inline ComponentMask GetComponentMask() {
        return (ComponentMask{ 1 } << GetComponentType<T>());
    }

} // namespace volt
