#pragma once

#include <axiom/ecs/Components.h>
#include <axiom/reflection/Reflection.h>

#include <array>

namespace axiom::reflection {

// Register the initial set of engine components with stable names.
inline bool RegisterEngineTypes(TypeRegistry& registry) {
    std::array descriptions{
        Describe<TransformComponent>("Axiom::TransformComponent", "Axiom"),
        Describe<QuadRendererComponent>("Axiom::QuadRendererComponent", "Axiom"),
        Describe<CircleRendererComponent>("Axiom::CircleRendererComponent", "Axiom"),
        Describe<CameraComponent>("Axiom::CameraComponent", "Axiom"),
    };
    for (const auto& description : descriptions) {
        if (registry.Find(description.id)) return false;
    }
    for (auto& description : descriptions) {
        if (!registry.Register(std::move(description))) return false;
    }
    return true;
}

} // namespace axiom::reflection
