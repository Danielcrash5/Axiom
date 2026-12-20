/**
 * @file testbed/src/Panels/SceneHierarchyPanel.cpp
 * @brief Implements the scene hierarchy panel module.
 */

#include "Panels/SceneHierarchyPanel.h"

namespace testbed {
	void SceneHierarchyPanel::onImGuiRender() {
		if (m_selectedEntity && (m_selectionLifetime.expired() ||
		    !static_cast<flecs::entity>(*m_selectedEntity).is_alive())) {
			m_selectedEntity.reset();
			m_inspectorPanel->updateSelectedEntity({}, {});
		}
		for (size_t i = 0; i < m_scenes.size(); i++) {
			ImGui::PushID(static_cast<int>(i));
			const auto& scene = m_scenes[i];
			if (scene && ImGui::TreeNode(scene->getName().c_str())) {
				for (auto& entity : scene->getAllEntities()) {
					ImGui::PushID(static_cast<int>(entity->getId()));
					if (ImGui::Selectable(entity->getName().c_str(), m_selectedEntity && *m_selectedEntity == *entity)) {
						m_selectedEntity = entity;
						m_selectionLifetime = scene->lifetimeToken();
						AXIOM_INFO("Selected Entity: {}", entity->getName());
						m_inspectorPanel->updateSelectedEntity(m_selectedEntity, m_selectionLifetime);
					}
					ImGui::PopID();
				}
				ImGui::TreePop();
			}
			ImGui::PopID();
		}
	}
}
