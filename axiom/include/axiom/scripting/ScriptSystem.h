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
        std::unique_ptr<lunaris::State> state;
        std::optional<lunaris::Function> create, update, destroy;
        bool started = false;
        bool failed = false;
    };
    struct SceneInstances {
        std::weak_ptr<void> lifetime;
        std::unordered_map<flecs::entity_t, std::unique_ptr<Instance>> scripts;
    };

public:
    ~ScriptSystem() override {
        for (auto& [scene, instances] : m_scenes)
            if (!instances.lifetime.expired())
                for (auto& [id, instance] : instances.scripts) stopInstance(*instance);
    }

    void update(Scene& scene, double dt) override {
        std::erase_if(m_scenes, [](const auto& entry) { return entry.second.lifetime.expired(); });
        auto& instances = m_scenes[&scene];
        if (instances.lifetime.expired()) {
            instances.scripts.clear();
            instances.lifetime = scene.lifetimeToken();
        }

        // Collect before invoking callbacks, which may change the ECS.
        std::vector<Entity> entities;
        scene.view<ScriptComponent>().each([&](flecs::entity handle, ScriptComponent&) {
            entities.emplace_back(handle, &scene);
        });

        for (auto it = instances.scripts.begin(); it != instances.scripts.end();) {
            auto& instance = *it->second;
            if (!static_cast<flecs::entity>(instance.entity).is_alive() ||
                !instance.entity.hasComponent<ScriptComponent>() ||
                instance.entity.getComponent<ScriptComponent>().definition != instance.definition) {
                stopInstance(instance);
                it = instances.scripts.erase(it);
            } else {
                ++it;
            }
        }

        for (auto entity : entities) {
            if (!static_cast<flecs::entity>(entity).is_alive() || !entity.hasComponent<ScriptComponent>()) continue;
            auto definition = entity.getComponent<ScriptComponent>().definition;
            if (!definition) continue;
            auto& slot = instances.scripts[entity.getId()];
            if (slot && slot->definition != definition) {
                stopInstance(*slot);
                slot.reset();
            }
            if (!slot) {
                slot = std::make_unique<Instance>();
                slot->entity = entity;
                slot->definition = std::move(definition);
                try {
                    startInstance(scene, *slot);
                } catch (const std::exception& error) {
                    fail(*slot, error.what());
                }
            }
            if (!slot->started || slot->failed ||
                !static_cast<flecs::entity>(entity).is_alive() ||
                !entity.hasComponent<ScriptComponent>() ||
                entity.getComponent<ScriptComponent>().definition != slot->definition) continue;
            try {
                if (slot->native) slot->native->onUpdate(dt);
                else if (slot->update) (void)slot->update->call(dt);
            } catch (const std::exception& error) {
                fail(*slot, error.what());
            }
        }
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
            instance.state = std::make_unique<lunaris::State>();
            auto& state = *instance.state;
            state.openLibraries(lunaris::Library::base, lunaris::Library::math);
            lunaris::TypeDeclarations declarations;
            scripting::RegisterEngineBindings(state, declarations);
            scripting::SetScriptContext(state, declarations, scene, instance.entity);
            std::string source;
            if (!VFS::readTextFile(instance.definition->file, source))
                throw std::runtime_error("Cannot read script from VFS: " + instance.definition->file);
            auto result = state.script(source, instance.definition->file);
            if (result.size() != 1) throw std::runtime_error("Script must return a function or lifecycle table");
            if (result.type(0) == lunaris::Type::function) {
                instance.update.emplace(result.get<lunaris::Function>(0));
            } else {
                auto table = result.get<lunaris::Table>(0);
                instance.create = callback(table, "onCreate");
                instance.update = callback(table, "onUpdate");
                instance.destroy = callback(table, "onDestroy");
                if (instance.create) (void)instance.create->call();
            }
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
            m_errors.push_back(error.what());
        }
    }

    void fail(Instance& instance, const char* error) {
        m_errors.emplace_back(error);
        instance.failed = true;
        stopInstance(instance);
    }

    std::unordered_map<Scene*, SceneInstances> m_scenes;
    std::vector<std::string> m_errors;
};

} // namespace axiom
