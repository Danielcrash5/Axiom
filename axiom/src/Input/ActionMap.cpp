/**
 * @file ActionMap.cpp
 * @brief Implements input binding management.
 */
#include "axiom/Input/ActionMap.h"

#include <algorithm>
#include <utility>

namespace axiom {

    void ActionMap::bindButton(const std::string &action,
                               InputControl control) {
        m_buttons[action].push_back(control);
    }

    void ActionMap::bindAxis(const std::string &axis, AxisBinding binding) {
        binding.deadzone = std::clamp(binding.deadzone, 0.0f, 1.0f);
        m_axes[axis].push_back(binding);
    }

    void ActionMap::bindAxis2D(const std::string &axis, std::string xAxis,
                               std::string yAxis) {
        m_vectors[axis] = {std::move(xAxis), std::move(yAxis)};
    }

    void ActionMap::clearBinding(const std::string &name) {
        m_buttons.erase(name);
        m_axes.erase(name);
        m_vectors.erase(name);
    }

} // namespace axiom
