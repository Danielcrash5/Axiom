/**
 * @file axiom/src/ecs/Scene.cpp
 * @brief Implements the scene module.
 */

#include "axiom/ecs/Scene.h"
#include "axiom/ecs/Entity.h"
#include <algorithm>
#include <stdexcept>
// #include "axiom/renderer/DrawCommandBuffer.h"
// #include "axiom/renderer/Renderer2D.h"

namespace axiom {
    Entity Scene::findEntity(flecs::entity_t id) {
        if (!id || !ecs_is_alive(m_world.c_ptr(), id)) return {};
        return Entity(flecs::entity(m_world, id), this);
    }

    Entity Scene::createEntity(const std::string &name) {
        // Bewusst anonyme flecs-Entity (kein flecs-eigener Name) - die
        // "Namensverwaltung" laeuft weiterhin komplett ueber NameComponent,
        // wie zuvor mit entt, um nicht zwei parallele Namenssysteme zu haben.
        flecs::entity handle = m_world.entity();
        Entity entity(handle, this);
        entity.addComponent<IDComponent>();
        entity.addComponent<NameComponent>(name.empty() ? "Entity" : name);
        entity.addComponent<TransformComponent>();
        return entity;
    }

    flecs::entity Scene::tagId(std::string_view tag) {
        if (tag.empty()) throw std::invalid_argument("Tag must not be empty");
        auto [entry, inserted] = m_tags.try_emplace(std::string(tag));
        if (inserted) entry->second = m_world.entity();
        return entry->second;
    }

    flecs::entity Scene::findTag(std::string_view tag) const {
        const auto entry = m_tags.find(std::string(tag));
        return entry == m_tags.end() ? flecs::entity{} : entry->second;
    }

    std::vector<std::string> Scene::tagsOf(Entity entity) const {
        std::vector<std::string> tags;
        for (const auto &[name, id] : m_tags)
            if (entity.m_entity.has(id)) tags.push_back(name);
        std::sort(tags.begin(), tags.end());
        return tags;
    }

    void Scene::destroyEntity(Entity entity) {
        if (!entity.belongsTo(this) || !entity.m_entity.is_alive() ||
            entity.m_entity.has<PendingDestroy>()) return;
        entity.m_entity.add<PendingDestroy>();
        m_pendingDestroy.push_back(entity.m_entity.id());
    }

    std::vector<Entity> Scene::takePendingDestroy() {
        std::vector<Entity> entities;
        for (const auto id : std::exchange(m_pendingDestroy, {}))
            if (auto entity = findEntity(id)) entities.push_back(entity);
        return entities;
    }

    std::vector<std::shared_ptr<Entity>> Scene::getAllEntities() {
        std::vector<std::shared_ptr<Entity>> entities;
        auto query = m_world.query<IDComponent>();
        query.each([&](flecs::entity e, IDComponent &) {
            entities.push_back(std::make_shared<Entity>(e, this));
        });
        return entities;
    }

    void Scene::render2D() {
        /*DrawCommandBuffer2D commandBuffer;

        auto spriteView = m_Registry.view<TransformComponent,
        SpriteRendererComponent>(); for (auto entity : spriteView) { auto&
        transform = spriteView.get<TransformComponent>(entity); auto&
        spriteRenderer = spriteView.get<SpriteRendererComponent>(entity);

                if (spriteRenderer.HasTexture()) {
                        commandBuffer.SubmitSprite(transform.GetTransform(),
        spriteRenderer.SpriteData, spriteRenderer.Color); continue;
                }

                commandBuffer.SubmitQuad(transform.GetTransform(),
        spriteRenderer.Color);
        }

        auto circleView = m_Registry.view<TransformComponent,
        CircleRendererComponent>(); for (auto entity : circleView) { auto&
        transform = circleView.get<TransformComponent>(entity); auto&
        circleRenderer = circleView.get<CircleRendererComponent>(entity);
                commandBuffer.SubmitCircle(transform.GetTransform(),
        circleRenderer.Thickness, circleRenderer.Color);
        }

        commandBuffer.Sort();
        commandBuffer.Execute();*/
    }

    Entity Scene::getPrimaryCameraEntity() {
        auto query = m_world.query<TransformComponent, CameraComponent>();

        Entity result{};
        bool found = false;
        query.each([&](flecs::entity e, TransformComponent &, CameraComponent &camera) {
            if (found) return;
            if (camera.Primary) {
                result = Entity(e, this);
                found = true;
            }
        });
        if (found) return result;

        // Kein Primary-Camera markiert - erste gefundene Kamera als Fallback,
        // wie zuvor mit entt.
        query.each([&](flecs::entity e, TransformComponent &, CameraComponent &) {
            if (!found) {
                result = Entity(e, this);
                found = true;
            }
        });
        return result;
    }
} // namespace axiom
