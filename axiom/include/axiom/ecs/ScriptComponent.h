#pragma once

#include <axiom/ecs/Entity.h>
#include <functional>
#include <memory>
#include <string>
#include <type_traits>
#include <utility>

namespace axiom {

class ScriptSystem;

class NativeScript {
public:
    virtual ~NativeScript() = default;
    virtual void onCreate() {}
    virtual void onPreUpdate(double dt) {}
    virtual void onFixedUpdate(double dt) {}
    virtual void onUpdate(double dt) {}
    virtual void onPostUpdate(double dt) {}
    virtual void onDestroy() {}
    Entity entity() const { return m_entity; }

private:
    Entity m_entity;
    friend class ScriptSystem;
};

struct ScriptDefinition {
    std::string file;
    std::function<std::unique_ptr<NativeScript>()> factory;
};

// Replace the definition to restart a script on the next update.
struct ScriptComponent {
    std::shared_ptr<const ScriptDefinition> definition;

    static ScriptComponent Luau(std::string file) {
        return {std::make_shared<ScriptDefinition>(ScriptDefinition{std::move(file), {}})};
    }

    template <typename T>
    static ScriptComponent Native() {
        static_assert(std::is_base_of_v<NativeScript, T>);
        return {std::make_shared<ScriptDefinition>(ScriptDefinition{
            {}, [] { return std::make_unique<T>(); }})};
    }
};

} // namespace axiom
