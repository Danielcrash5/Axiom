#pragma once

#include <axiom/scripting/EngineBindings.h>
#include <array>
#include <optional>
#include <tuple>
#include <variant>

namespace axiom::scripting {

using ComponentTypeTokens = std::array<lunaris::Object, std::tuple_size_v<EngineComponentTypes>>;

template <typename> struct ComponentHandleVariant;
template <typename... Components>
struct ComponentHandleVariant<std::tuple<Components...>> {
    using Type = std::variant<ComponentHandle<Components>...>;
};

class ScriptEntity {
public:
    using Component = ComponentHandleVariant<EngineComponentTypes>::Type;

    ScriptEntity(Scene& scene, Entity entity, std::shared_ptr<const ComponentTypeTokens> types)
        : m_scene(&scene), m_entity(entity), m_lifetime(scene.lifetimeToken()), m_types(std::move(types)) {
        if (!entity.belongsTo(&scene)) throw std::invalid_argument("Entity belongs to another scene");
    }

    Component GetComponent(lunaris::Object type) const {
        if (m_lifetime.expired() || !static_cast<flecs::entity>(m_entity).is_alive()) {
            throw std::runtime_error("The script entity no longer exists");
        }
        std::optional<Component> result;
        [&]<typename... T, std::size_t... I>(std::tuple<T...>*, std::index_sequence<I...>) {
            ([&] {
                if (!result && type == (*m_types)[I]) {
                    if (!m_entity.hasComponent<T>()) throw std::runtime_error("Entity has no component: " + std::string(reflection::TypeName<T>()));
                    result.emplace(MakeComponentHandle<T>(*m_scene, m_entity));
                }
            }(), ...);
        }(static_cast<EngineComponentTypes*>(nullptr),
          std::make_index_sequence<std::tuple_size_v<EngineComponentTypes>>{});
        if (!result) throw std::runtime_error("Unknown component type");
        return std::move(*result);
    }

private:
    Scene* m_scene;
    Entity m_entity;
    std::weak_ptr<void> m_lifetime;
    std::shared_ptr<const ComponentTypeTokens> m_types;
};

class ScriptContext {
public:
    ScriptContext(Scene& scene, Entity entity, std::shared_ptr<const ComponentTypeTokens> types)
        : m_entity(scene, entity, std::move(types)) {}
    ScriptEntity GetEntity() const { return m_entity; }
private:
    ScriptEntity m_entity;
};

// Each state represents one script instance. Register engine types first.
inline void SetScriptContext(lunaris::State& state, lunaris::TypeDeclarations& declarations,
                             Scene& scene, Entity entity) {
    state.registerUserType<ScriptEntity>("Entity").method("getComponent", &ScriptEntity::GetComponent);
    declarations.userType<ScriptEntity>("Entity");
    declarations.method<ScriptEntity, decltype(&ScriptEntity::GetComponent)>("getComponent");
    state.registerUserType<ScriptContext>("ScriptContext").property("entity", &ScriptContext::GetEntity);
    declarations.userType<ScriptContext>("ScriptContext");
    declarations.property<ScriptContext, ScriptEntity>("entity", false);

    // Install the context as a Luau global using Lunaris' registered userdata.
    auto types = [&]<typename... T>(std::tuple<T...>*) {
        return std::make_shared<ComponentTypeTokens>(ComponentTypeTokens{state[reflection::TypeName<T>()].object()...});
    }(static_cast<EngineComponentTypes*>(nullptr));
    state.setFunction("__axiom_script_context", [context = ScriptContext(scene, entity, std::move(types))] { return context; });
    (void)state.script("script = __axiom_script_context(); __axiom_script_context = nil");
}

} // namespace axiom::scripting
