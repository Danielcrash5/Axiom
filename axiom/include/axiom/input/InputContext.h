/**
 * @file InputContext.h
 * @brief Groups bindings for a particular interaction mode.
 */
#pragma once

#include "ActionMap.h"

#include <string>
#include <utility>

namespace axiom {

    /** @brief A named set of bindings, such as gameplay or a menu. */
    class InputContext {
      public:
        /** @brief Create a context with a stable name. */
        explicit InputContext(std::string name) : m_name(std::move(name)) {}
        [[nodiscard]] const std::string &getName() const { return m_name; }
        [[nodiscard]] ActionMap &getActionMap() { return m_actionMap; }
        [[nodiscard]] const ActionMap &getActionMap() const {
            return m_actionMap;
        }

      private:
        std::string m_name;
        ActionMap m_actionMap;
    };

} // namespace axiom
