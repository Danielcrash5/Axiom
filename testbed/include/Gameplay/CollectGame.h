#pragma once

#include <glm/glm.hpp>
#include <algorithm>
#include <array>

namespace testbed {

// Small, frame-rate independent collection game used by the testbed.
class CollectGame {
public:
    static constexpr std::array<glm::vec2, 3> pickups{{{-35, 18}, {0, 32}, {35, 12}}};
    glm::vec2 player{0, -30};
    std::array<bool, pickups.size()> collected{};

    void reset() { player = {0, -30}; collected.fill(false); }

    void update(glm::vec2 direction, float dt) {
        const float length = glm::length(direction);
        if (length > 1.0f) direction /= length;
        player += direction * (40.0f * std::clamp(dt, 0.0f, 0.1f));
        player = glm::clamp(player, glm::vec2(-50, -42), glm::vec2(50, 42));
        for (size_t i = 0; i < pickups.size(); ++i)
            if (glm::distance(player, pickups[i]) <= 5.0f) collected[i] = true;
    }

    bool won() const { return std::all_of(collected.begin(), collected.end(), [](bool value) { return value; }); }
};

} // namespace testbed
