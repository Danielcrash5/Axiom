/**
 * @file axiom/include/axiom/ecs/Scene.h
 * @brief Declares the public interface for the scene.
 */

#pragma once
#include <flecs.h>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

#include "Components.h"

namespace axiom {
    // Set on entities that are destroyed at the end of the frame.
    struct PendingDestroy {};

    class Entity;

    /**
     * @brief Owns the entities and components that make up a scene.
     * @tparam Scene Template type used by this type.
     */
    class Scene {
      public:
        /**
         * @brief Creates an instance of scene.
         * @param name The name used by this operation.
         */
        Scene(const std::string &name = "Scene") : m_name(name) {}
        Scene(const Scene&) = delete;
        Scene& operator=(const Scene&) = delete;
        Scene(Scene&&) = delete;
        Scene& operator=(Scene&&) = delete;

        [[nodiscard]] std::weak_ptr<void> lifetimeToken() const { return m_lifetime; }

        /**
         * @brief Creates entity.
         * @param name The name used by this operation.
         * @return The result of the operation.
         */
        Entity createEntity(const std::string &name = {});
        Entity findEntity(flecs::entity_t id);

        /**
         * @brief Destroys entity and releases its resources.
         * @param entity The entity used by this operation.
         */
        // Marks the entity. SystemManager::destroyPending removes it.
        void destroyEntity(Entity entity);
        std::vector<Entity> takePendingDestroy();
        // Id of a tag, created on first use. Usable in queries via with(id).
        flecs::entity tagId(std::string_view tag);
        // Invalid entity if the tag was never used. Creates nothing.
        flecs::entity findTag(std::string_view tag) const;
        // Sorted tag names of an entity.
        std::vector<std::string> tagsOf(Entity entity) const;

        /**
         * @brief Returns the all entities.
         * @return The result of the operation.
         */
        std::vector<std::shared_ptr<Entity>> getAllEntities();

        /**
         * @brief Renders 2 d.
         */
        void render2D();

        /**
         * @brief Returns the primary camera entity.
         * @return The result of the operation.
         */
        Entity getPrimaryCameraEntity();

        // flecs::query ist selbst leichtgewichtig genug, um pro Aufruf neu
        // gebaut zu werden (kein Cache noetig) - anders als bei entt::view
        // gibt es hier keine impliziten Lifetime-Fallstricke, weil die Query
        // nicht auf interne Registry-Iteratoren verweist.
        /**
         * @brief Returns the view.
         * @return The result of the operation.
         */
        template <typename... Components> auto view() {
            return m_world.query<Components...>();
        }

        /**
         * @brief Returns the view.
         * @return The result of the operation.
         */
        template <typename... Components> auto view() const {
            return m_world.query<const Components...>();
        }

        /**
         * @brief Returns the name.
         * @return The result of the operation.
         */
        std::string getName() const { return m_name; }

      private:
        /** @brief Stores the world. */
        flecs::world m_world;

        /** @brief Stores the name. */
        std::string m_name;
        std::vector<flecs::entity_t> m_pendingDestroy;
        std::unordered_map<std::string, flecs::entity> m_tags;

        // Expire before the ECS world is destroyed.
        std::shared_ptr<void> m_lifetime = std::make_shared<char>();

        friend class Entity;
    };

} // namespace axiom
