#include "Panels/InspectorPanel.h"
#include <axiom/reflection/Reflection.h>
#include <glm/gtc/type_ptr.hpp>
#include <glm/gtc/quaternion.hpp>
#include <algorithm>
#include <cstring>
#include <type_traits>

namespace testbed {
namespace {

template <typename T>
void drawField(const char* label, T& value, std::optional<axiom::reflection::Range> range) {
    const float minimum = range ? static_cast<float>(range->min) : 0.0f;
    const float maximum = range ? static_cast<float>(range->max) : 0.0f;
    const auto flags = range ? ImGuiSliderFlags_AlwaysClamp : ImGuiSliderFlags_None;
    if constexpr (std::is_same_v<T, bool>) {
        ImGui::Checkbox(label, &value);
    } else if constexpr (std::is_same_v<T, float>) {
        ImGui::DragFloat(label, &value, 0.1f, minimum, maximum, "%.3f", flags);
    } else if constexpr (std::is_same_v<T, glm::vec3>) {
        ImGui::DragFloat3(label, glm::value_ptr(value), 0.1f, minimum, maximum, "%.2f", flags);
    } else if constexpr (std::is_same_v<T, glm::vec4>) {
        if (std::strcmp(label, "Color") == 0 && !range)
            ImGui::ColorEdit4(label, glm::value_ptr(value));
        else
            ImGui::DragFloat4(label, glm::value_ptr(value), 0.1f, minimum, maximum, "%.2f", flags);
    } else if constexpr (std::is_same_v<T, glm::quat>) {
        glm::vec3 degrees = glm::degrees(glm::eulerAngles(value));
        if (ImGui::DragFloat3(label, glm::value_ptr(degrees), 0.1f, minimum, maximum, "%.2f", flags))
            value = glm::quat(glm::radians(degrees));
    } else {
        ImGui::TextDisabled("%s (unsupported type)", label);
    }
}

template <typename T>
void drawReflectedComponent(axiom::Entity& entity, const char* name) {
    if (!entity.hasComponent<T>()) return;
    auto& component = entity.getComponent<T>();
    ImGui::PushID(name);
    ImGui::TextUnformatted(name);
    ImGui::Separator();
    axiom::reflection::VisitExposedConstants<T, axiom::reflection::Visibility::Inspector>(
        [&]<typename Declaring, auto Pointer>(std::string_view field, axiom::reflection::DisplayName display,
                                             std::optional<axiom::reflection::Range> range) {
            if constexpr (std::is_member_object_pointer_v<decltype(Pointer)>) {
                const std::string label(display.View().empty() ? field : display.View());
                ImGui::PushID(std::string(field).c_str());
                drawField(label.c_str(), component.*Pointer, range);
                ImGui::PopID();
            }
        });
    ImGui::PopID();
}

}

void InspectorPanel::onImGuiRender() {
    if (!m_selectedEntity || m_sceneLifetime.expired() ||
        !static_cast<flecs::entity>(*m_selectedEntity).is_alive()) return;
    auto& entity = *m_selectedEntity;
    if (entity.hasComponent<axiom::NameComponent>()) {
        auto& name = entity.getComponent<axiom::NameComponent>();
        char buffer[256]{};
        std::strncpy(buffer, name.Name.c_str(), sizeof(buffer) - 1);
        if (ImGui::InputText("Name", buffer, sizeof(buffer))) name.Name = buffer;
    }
    drawReflectedComponent<axiom::TransformComponent>(entity, "Transform");
    drawReflectedComponent<axiom::QuadRendererComponent>(entity, "Quad Renderer");
    drawReflectedComponent<axiom::CircleRendererComponent>(entity, "Circle Renderer");
    drawReflectedComponent<axiom::CameraComponent>(entity, "Camera");
}

} // namespace testbed
