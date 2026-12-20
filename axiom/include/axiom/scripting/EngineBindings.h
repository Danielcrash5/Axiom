#pragma once

#include <axiom/ecs/Components.h>
#include <axiom/ecs/Entity.h>
#include <axiom/scripting/LunarisReflection.h>
#include <tuple>

namespace axiom::scripting {

using EngineComponentTypes = std::tuple<TransformComponent, QuadRendererComponent,
                                        CircleRendererComponent, CameraComponent>;

// Resolve on each access because Flecs may move component storage. Handles
// become invalid when the scene is destroyed.
template <typename T>
ComponentHandle<T> MakeComponentHandle(Scene& scene, Entity entity) {
    if (!entity.belongsTo(&scene)) {
        throw std::invalid_argument("ComponentHandle requires an entity from the scene");
    }
    return ComponentHandle<T>(std::function<T&()>{[lifetime = scene.lifetimeToken(), entity]() mutable -> T& {
        if (lifetime.expired() || !static_cast<flecs::entity>(entity).is_alive() || !entity.hasComponent<T>()) {
            throw std::runtime_error("The entity or component no longer exists");
        }
        return entity.getComponent<T>();
    }});
}

inline void RegisterEngineBindings(lunaris::State& state, lunaris::TypeDeclarations& declarations) {
    auto vec3 = state.registerUserType<glm::vec3>("Vec3");
    declarations.userType<glm::vec3>("Vec3");
    vec3.constructor<float, float, float>();
    declarations.constructor<glm::vec3, float, float, float>();
    BindProperty(vec3, declarations, "x", &glm::vec3::x);
    BindProperty(vec3, declarations, "y", &glm::vec3::y);
    BindProperty(vec3, declarations, "z", &glm::vec3::z);

    auto vec4 = state.registerUserType<glm::vec4>("Vec4");
    declarations.userType<glm::vec4>("Vec4");
    vec4.constructor<float, float, float, float>();
    declarations.constructor<glm::vec4, float, float, float, float>();
    BindProperty(vec4, declarations, "x", &glm::vec4::x);
    BindProperty(vec4, declarations, "y", &glm::vec4::y);
    BindProperty(vec4, declarations, "z", &glm::vec4::z);
    BindProperty(vec4, declarations, "w", &glm::vec4::w);

    auto quat = state.registerUserType<glm::quat>("Quaternion");
    declarations.userType<glm::quat>("Quaternion");
    quat.constructor<float, float, float, float>(); // w, x, y, z
    declarations.constructor<glm::quat, float, float, float, float>();
    BindProperty(quat, declarations, "x", &glm::quat::x);
    BindProperty(quat, declarations, "y", &glm::quat::y);
    BindProperty(quat, declarations, "z", &glm::quat::z);
    BindProperty(quat, declarations, "w", &glm::quat::w);

    [&]<typename... T>(std::tuple<T...>*) {
        (BindReflectedType<T>(state, declarations, reflection::TypeName<T>()), ...);
    }(static_cast<EngineComponentTypes*>(nullptr));
}

} // namespace axiom::scripting
