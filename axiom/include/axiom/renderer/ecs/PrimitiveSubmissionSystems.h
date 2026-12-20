#pragma once

#include <axiom/renderer/ecs/GeometrySubmissionSystem.h>
#include <algorithm>

namespace axiom::renderer {

class QuadSubmissionSystem final : public GeometrySubmissionSystem<QuadRendererComponent> {
public:
    using GeometrySubmissionSystem::GeometrySubmissionSystem;

protected:
    bool buildItem(const QuadRendererComponent& geometry, RenderItem& item) override {
        item.primitive = RenderPrimitive::quad;
        item.color = geometry.Color;
        return true;
    }
};

class CircleSubmissionSystem final : public GeometrySubmissionSystem<CircleRendererComponent> {
public:
    using GeometrySubmissionSystem::GeometrySubmissionSystem;

protected:
    bool buildItem(const CircleRendererComponent& geometry, RenderItem& item) override {
        if (geometry.Thickness <= 0.0f) return false;
        item.primitive = RenderPrimitive::circle;
        item.color = geometry.Color;
        item.thickness = std::min(geometry.Thickness, 1.0f);
        return true;
    }
};

} // namespace axiom::renderer
