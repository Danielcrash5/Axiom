/**
 * @file ActionMap.h
 * @brief Maps logical actions and axes to device controls.
 */
#pragma once

#include "InputTypes.h"

#include <string>
#include <unordered_map>
#include <vector>

namespace axiom {

    /** @brief An analog control and its response settings. */
    struct AxisBinding {
        InputControl control;
        float scale = 1.0f;
        float deadzone = 0.0f;
        bool invert = false;
    };

    /** @brief Stores bindings for one input context. */
    class ActionMap {
      public:
        /**
         * @brief Add a digital control to an action.
         * @param action Logical action name.
         * @param control Physical control to bind.
         */
        void bindButton(const std::string &action, InputControl control);
        /**
         * @brief Add an analog or digital control to an axis.
         * @param axis Logical axis name.
         * @param binding Control and response settings.
         */
        void bindAxis(const std::string &axis, AxisBinding binding);
        /**
         * @brief Combine two named axes into a vector.
         * @param axis Logical vector name.
         * @param xAxis Horizontal axis name.
         * @param yAxis Vertical axis name.
         */
        void bindAxis2D(const std::string &axis, std::string xAxis,
                        std::string yAxis);
        /**
         * @brief Remove all bindings for the named action or axis.
         * @param name Name to remove from this context.
         */
        void clearBinding(const std::string &name);

      private:
        friend class InputSystem;
        struct Axis2D {
            std::string x;
            std::string y;
        };
        std::unordered_map<std::string, std::vector<InputControl>> m_buttons;
        std::unordered_map<std::string, std::vector<AxisBinding>> m_axes;
        std::unordered_map<std::string, Axis2D> m_vectors;
    };

} // namespace axiom
