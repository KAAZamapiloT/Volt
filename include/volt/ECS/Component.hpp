#pragma once

#include <cstdlib>
#include <stdexcept>
#include <volt/types/EngineTypes.hpp>
#include <cassert>
#include "string"
namespace volt {

    using ComponentType = u32;

    inline ComponentType NextComponentType = 0;

    template<typename T>
    ComponentType GetComponentType() {
        static const ComponentType type = NextComponentType++;
        if (NextComponentType >= MaxComponents) {
            throw std::length_error(
                "Component count exceeded limit of " + std::to_string(MaxComponents)
            );
        }
        assert(type < MaxComponents && "Volt ECS exceeded MaxComponents");
        return type;
    }

    template<typename T>
    inline ComponentMask GetComponentMask() {
        ComponentMask mask;
        mask.set(GetComponentType<T>());
        return mask;
    }

} // namespace volt
