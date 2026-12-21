#pragma once

#include <axiom/ecs/Entity.h>
#include <axiom/ecs/ScriptComponent.h>
#include <string>

namespace testbed {

// Shared with the tests, so the demo also runs headless.
inline void buildScriptDemo(axiom::Scene& scene) {
    const auto spawn = [&](const std::string& name, const std::string& file,
                           glm::vec3 position, float size, glm::vec4 color) {
        auto entity = scene.createEntity(name);
        auto& transform = entity.getComponent<axiom::TransformComponent>();
        transform.Translation = position;
        transform.Scale = {size, size, 1.0f};
        entity.addComponent<axiom::QuadRendererComponent>(color);
        entity.addComponent<axiom::ScriptComponent>(
            axiom::ScriptComponent::Luau("game://scripts/demo_" + file + ".luau"));
    };
    for (int i = 0; i < 20; ++i)
        spawn("Wave", "wave", {-76.0f + i * 8.0f, -55.0f, 0.3f}, 5.0f, {0.2f, 0.6f, 1.0f, 1.0f});
    spawn("Input", "input", {0.0f, 65.0f, 0.4f}, 8.0f, {1.0f, 1.0f, 1.0f, 1.0f});
    spawn("Phases", "phases", {-60.0f, -72.0f, 0.3f}, 8.0f, {1.0f, 0.2f, 0.2f, 1.0f});
    spawn("Lifetime", "lifetime", {-30.0f, -72.0f, 0.3f}, 8.0f, {0.8f, 0.8f, 0.8f, 1.0f});
    spawn("Error", "error", {10.0f, -72.0f, 0.3f}, 8.0f, {1.0f, 0.5f, 0.1f, 1.0f});
    spawn("Timeout", "timeout", {50.0f, -72.0f, 0.3f}, 8.0f, {0.8f, 0.3f, 1.0f, 1.0f});
}

} // namespace testbed
