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

    std::string GetName() const { return Checked().getName(); }
    void SetName(std::string name) const { Checked().setName(name); }
    void AddTag(std::string tag) const { Checked().addTag(tag); }
    void RemoveTag(std::string tag) const { Checked().removeTag(tag); }
    bool HasTag(std::string tag) const { return Checked().hasTag(tag); }
    // Deferred: the entity is removed at the end of the frame.
    void Destroy() const { Checked().destroy(); }

    Component GetComponent(lunaris::Object type) const {
        (void)Checked();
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
    Entity Checked() const {
        if (m_lifetime.expired() || !static_cast<flecs::entity>(m_entity).is_alive()) {
            throw std::runtime_error("The script entity no longer exists");
        }
        return m_entity;
    }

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

// Registers Entity and ScriptContext and returns the component type tokens.
// Call once per state, after RegisterEngineBindings.
inline std::shared_ptr<const ComponentTypeTokens> RegisterScriptTypes(
        lunaris::State& state, lunaris::TypeDeclarations& declarations) {
    auto entity = state.registerUserType<ScriptEntity>("Entity");
    declarations.userType<ScriptEntity>("Entity");
    const auto method = [&](const char* name, auto pointer) {
        entity.method(name, pointer);
        declarations.method<ScriptEntity, decltype(pointer)>(name);
    };
    method("getComponent", &ScriptEntity::GetComponent);
    method("getName", &ScriptEntity::GetName);
    method("setName", &ScriptEntity::SetName);
    method("addTag", &ScriptEntity::AddTag);
    method("removeTag", &ScriptEntity::RemoveTag);
    method("hasTag", &ScriptEntity::HasTag);
    method("destroy", &ScriptEntity::Destroy);
    state.registerUserType<ScriptContext>("ScriptContext").property("entity", &ScriptContext::GetEntity);
    declarations.userType<ScriptContext>("ScriptContext");
    declarations.property<ScriptContext, ScriptEntity>("entity", false);
    return [&]<typename... T>(std::tuple<T...>*) {
        return std::make_shared<ComponentTypeTokens>(ComponentTypeTokens{state[reflection::TypeName<T>()].object()...});
    }(static_cast<EngineComponentTypes*>(nullptr));
}

// Binds one entity to the global "script" of an unsandboxed state (tools and
// tests). ScriptSystem gives every instance its own local "script".
inline void SetScriptContext(lunaris::State& state, lunaris::TypeDeclarations& declarations,
                             Scene& scene, Entity entity) {
    auto types = RegisterScriptTypes(state, declarations);

    state.setFunction("__axiom_script_context", [context = ScriptContext(scene, entity, std::move(types))] { return context; });
    (void)state.script("script = __axiom_script_context(); __axiom_script_context = nil");
}

} // namespace axiom::scripting
