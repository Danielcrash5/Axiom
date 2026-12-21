#pragma once

#include <axiom/ecs/ISystem.h>
#include <axiom/assets/VFS.h>
#include <axiom/ecs/ScriptComponent.h>
#include <axiom/scripting/ScriptContext.h>
#include <lunaris/function.h>
#include <lunaris/table.h>
#include <unordered_map>
#include <vector>

namespace axiom {

// One instance per attached component. All callbacks run on the scene thread.
class ScriptSystem : public ISystem {
    struct Instance {
        Entity entity;
        std::shared_ptr<const ScriptDefinition> definition;
        std::unique_ptr<NativeScript> native;
        std::optional<lunaris::Function> create, preUpdate, fixedUpdate, update, postUpdate, destroy;
        bool started = false;
        bool failed = false;
    };
    struct SceneInstances {
        std::weak_ptr<void> lifetime;
        std::unordered_map<flecs::entity_t, std::unique_ptr<Instance>> scripts;
    };

    // A compiled script file. Holds either the factory or the load error.
    struct Module {
        std::optional<lunaris::Function> factory;
        std::string error;
    };

public:
    // The time limit applies to every single load and callback.
    static lunaris::SandboxOptions defaultOptions() {
        lunaris::SandboxOptions options;
        options.cpuTimeLimit = std::chrono::milliseconds(10);
        options.stateOptions.memoryLimitBytes = std::size_t{256} * 1024 * 1024;
        return options;
    }

    // All Luau instances of this system share one sandboxed state.
    explicit ScriptSystem(lunaris::SandboxOptions options = defaultOptions()) : m_state(std::move(options)) {
        scripting::RegisterEngineBindings(m_state, m_declarations);
        m_types = scripting::RegisterScriptTypes(m_state, m_declarations);
        // Only called by the wrapper that factory() puts around each file.
        m_state.setFunction("__axiom_script_context", [this] {
            if (!m_creating) throw std::runtime_error("The script context is created by the ScriptSystem");
            return scripting::ScriptContext(*m_creating->first, m_creating->second, m_types);
        });
    }
    ScriptSystem(const ScriptSystem&) = delete;
    ScriptSystem& operator=(const ScriptSystem&) = delete;

    ~ScriptSystem() override {
        for (auto& [scene, instances] : m_scenes)
            if (!instances.lifetime.expired())
                for (auto& [id, instance] : instances.scripts) stopInstance(*instance);
    }

    // For registering additional bindings before the first script loads.
    lunaris::State& state() { return m_state; }

    // Every script file sees "name" as a read-only table with these fields
    // (Luau table constructor syntax).
    void addLibrary(const std::string& name, const std::string& fields) {
        if (!m_modules.empty()) throw std::logic_error("Add libraries before the first script loads");
        m_libraries += "local " + name + " = table.freeze({" + fields + "}) ";
    }

    // Instances are created and removed here only, once per frame.
    void preUpdate(Scene& scene, double dt) override {
        sync(scene);
        run(scene, dt, &NativeScript::onPreUpdate, &Instance::preUpdate);
    }
    void fixedUpdate(Scene& scene, double dt) override {
        run(scene, dt, &NativeScript::onFixedUpdate, &Instance::fixedUpdate);
    }
    void update(Scene& scene, double dt) override {
        run(scene, dt, &NativeScript::onUpdate, &Instance::update);
    }
    void postUpdate(Scene& scene, double dt) override {
        run(scene, dt, &NativeScript::onPostUpdate, &Instance::postUpdate);
    }

    void entityDestroyed(Scene& scene, flecs::entity_t id) override {
        const auto it = m_scenes.find(&scene);
        if (it == m_scenes.end() || it->second.lifetime.expired()) return;
        const auto instance = it->second.scripts.find(id);
        if (instance != it->second.scripts.end()) stopInstance(*instance->second);
    }

    // Stops all instances and drops compiled files. They restart on the next
    // preUpdate. Do not call from inside a script callback.
    void reloadScripts() {
        for (auto& [scene, instances] : m_scenes)
            if (!instances.lifetime.expired())
                for (auto& [id, instance] : instances.scripts) stopInstance(*instance);
        m_scenes.clear();
        m_modules.clear();
    }

    // Call before discarding a scene to deliver onDestroy while it is alive.
    void stopScene(Scene& scene) override {
        const auto it = m_scenes.find(&scene);
        if (it == m_scenes.end()) return;
        if (!it->second.lifetime.expired())
            for (auto& [id, instance] : it->second.scripts) stopInstance(*instance);
        m_scenes.erase(it);
    }

    std::vector<std::string> takeErrors() { return std::exchange(m_errors, {}); }

private:
    static bool isCurrent(Instance& instance) {
        return static_cast<flecs::entity>(instance.entity).is_alive() &&
               instance.entity.hasComponent<ScriptComponent>() &&
               instance.entity.getComponent<ScriptComponent>().definition == instance.definition;
    }

    void sync(Scene& scene) {
        std::erase_if(m_scenes, [](const auto& entry) { return entry.second.lifetime.expired(); });
        auto& instances = m_scenes[&scene];
        if (instances.lifetime.expired()) {
            instances.scripts.clear();
            instances.lifetime = scene.lifetimeToken();
        }

        for (auto it = instances.scripts.begin(); it != instances.scripts.end();) {
            if (!isCurrent(*it->second)) {
                stopInstance(*it->second);
                it = instances.scripts.erase(it);
            } else {
                ++it;
            }
        }

        // Collect before invoking callbacks, which may change the ECS.
        std::vector<Entity> entities;
        scene.view<ScriptComponent>().each([&](flecs::entity handle, ScriptComponent&) {
            if (!handle.has<PendingDestroy>() && !instances.scripts.contains(handle.id())) entities.emplace_back(handle, &scene);
        });

        for (auto entity : entities) {
            if (!static_cast<flecs::entity>(entity).is_alive() || !entity.hasComponent<ScriptComponent>() ||
                entity.hasComponent<PendingDestroy>()) continue;
            auto definition = entity.getComponent<ScriptComponent>().definition;
            if (!definition) continue;
            auto& slot = instances.scripts[entity.getId()];
            slot = std::make_unique<Instance>();
            slot->entity = entity;
            slot->definition = std::move(definition);
            try {
                startInstance(scene, *slot);
            } catch (const std::exception& error) {
                fail(*slot, error.what());
            }
        }
    }

    void run(Scene& scene, double dt, void (NativeScript::*native)(double),
             std::optional<lunaris::Function> Instance::* script) {
        const auto it = m_scenes.find(&scene);
        if (it == m_scenes.end() || it->second.lifetime.expired()) return;
        for (auto& [id, instance] : it->second.scripts) {
            if (!instance->started || instance->failed || !isCurrent(*instance) ||
                static_cast<flecs::entity>(instance->entity).has<PendingDestroy>()) continue;
            try {
                if (instance->native) ((*instance->native).*native)(dt);
                else if (auto& function = (*instance).*script) (void)function->call(dt);
            } catch (const std::exception& error) {
                fail(*instance, error.what());
            }
        }
    }

    // Reads and compiles each file once, including files that fail to load.
    const lunaris::Function& factory(const std::string& file) {
        auto [entry, inserted] = m_modules.try_emplace(file);
        Module& module = entry->second;
        if (inserted) {
            try {
                std::string source;
                if (!VFS::readTextFile(file, source)) throw std::runtime_error("Cannot read script from VFS: " + file);
                // The file body becomes a function, so it is compiled once but
                // runs once per instance with its own "script". No newline before the source keeps
                // line numbers intact.
                auto result = m_state.script(
                    m_libraries + "return function() local script = __axiom_script_context() " + source + "\nend", file);
                if (result.size() != 1 || result.type(0) != lunaris::Type::function)
                    throw std::runtime_error("Invalid script: " + file);
                module.factory.emplace(result.get<lunaris::Function>(0));
            } catch (const std::exception& error) {
                module.error = error.what();
            }
        }
        if (!module.factory) throw std::runtime_error(module.error);
        return *module.factory;
    }

    static std::optional<lunaris::Function> callback(const lunaris::Table& table, const char* name) {
        auto field = table[name];
        if (field.type() == lunaris::Type::nil) return std::nullopt;
        return field.get<lunaris::Function>();
    }

    void startInstance(Scene& scene, Instance& instance) {
        if (instance.definition->factory) {
            instance.native = instance.definition->factory();
            if (!instance.native) throw std::runtime_error("Native script factory returned null");
            instance.native->m_entity = instance.entity;
            instance.native->onCreate();
        } else {
            const auto& create = factory(instance.definition->file);
            auto table = [&] {
                m_creating.emplace(&scene, instance.entity);
                struct Reset {
                    std::optional<std::pair<Scene*, Entity>>& value;
                    ~Reset() { value.reset(); }
                } reset{m_creating};
                auto result = create.call();
                if (result.size() != 1 || result.type(0) != lunaris::Type::table)
                    throw std::runtime_error("Script must return a table: " + instance.definition->file);
                return result.get<lunaris::Table>(0);
            }();
            instance.create = callback(table, "onCreate");
            instance.preUpdate = callback(table, "onPreUpdate");
            instance.fixedUpdate = callback(table, "onFixedUpdate");
            instance.update = callback(table, "onUpdate");
            instance.postUpdate = callback(table, "onPostUpdate");
            instance.destroy = callback(table, "onDestroy");
            if (instance.create) (void)instance.create->call();
        }
        instance.started = true;
    }

    void stopInstance(Instance& instance) {
        if (!instance.started) return;
        instance.started = false;
        try {
            if (instance.native) instance.native->onDestroy();
            else if (instance.destroy) (void)instance.destroy->call();
        } catch (const std::exception& error) {
            report(instance, error.what());
        }
    }

    // Prefixes the script file and entity, which some errors do not name.
    void report(Instance& instance, const char* error) {
        const auto& file = instance.definition->file;
        std::string entity;
        if (static_cast<flecs::entity>(instance.entity).is_alive())
            entity = "[" + instance.entity.getName() + "] ";
        const std::string message = error;
        // Luau errors already start with "file:line".
        if (!file.empty() && message.starts_with(file + ":")) m_errors.push_back(entity + message);
        else m_errors.push_back(entity + (file.empty() ? "native script" : file) + ": " + message);
    }

    void fail(Instance& instance, const char* error) {
        report(instance, error);
        instance.failed = true;
        stopInstance(instance);
    }

    // Declared first: functions below refer to this state.
    lunaris::State m_state;
    lunaris::TypeDeclarations m_declarations;
    std::shared_ptr<const scripting::ComponentTypeTokens> m_types;
    std::optional<std::pair<Scene*, Entity>> m_creating;
    std::unordered_map<std::string, Module> m_modules;
    std::string m_libraries;
    std::unordered_map<Scene*, SceneInstances> m_scenes;
    std::vector<std::string> m_errors;
};

} // namespace axiom
