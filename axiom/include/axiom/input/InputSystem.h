/**
 * @file InputSystem.h
 * @brief Frame-based input routing, action evaluation and device discovery.
 */
#pragma once

#include "IInputDevice.h"
#include "InputContext.h"

#include <map>
#include <memory>
#include <string>
#include <tuple>
#include <variant>
#include <vector>

namespace axiom {

    class EventBus;

    /** @brief Routes physical input to the active context and publishes logical
     * events. */
    class InputSystem {
      public:
        /** @brief Attach an optional event bus. It must outlive the input
         * system. */
        void setEventBus(EventBus *eventBus) { m_eventBus = eventBus; }
        /** @brief Reserve sources for the UI before updating the frame. */
        void setCapture(InputCapture capture) { m_capture = capture; }
        /** @brief Register a context by its name. */
        void registerContext(std::shared_ptr<InputContext> context);
        /** @brief Activate a registered context on top of the stack. */
        bool pushContext(const std::string &name);
        void popContext();
        void clearContexts();
        [[nodiscard]] const InputContext *getActiveContext() const;

        /** @brief Apply queued input and freeze the state for this frame. Call
         * once per frame. */
        void update();
        // Between these calls wasActionPressed/Released report every edge
        // since the previous fixed step, so none is lost or counted twice.
        void beginFixedStep() { m_inFixedStep = true; }
        void endFixedStep() {
            m_inFixedStep = false;
            for (auto &[name, state] : m_actions)
                state.pressedForFixed = state.releasedForFixed = false;
        }
        [[nodiscard]] bool inFixedStep() const { return m_inFixedStep; }
        /** @brief Test whether an action is currently active. */
        [[nodiscard]] bool isActionPressed(const std::string &action) const;
        /** @brief Test whether an action became active during this frame. */
        [[nodiscard]] bool wasActionPressed(const std::string &action) const;
        /** @brief Test whether an action became inactive during this frame. */
        [[nodiscard]] bool wasActionReleased(const std::string &action) const;
        /** @brief Read the sum of the configured axis bindings. */
        [[nodiscard]] float getAxis(const std::string &axis) const;
        /** @brief Read the two named axes configured for this vector. */
        [[nodiscard]] glm::vec2 getAxis2D(const std::string &axis) const;
        /** @brief Read a routed control. An unspecified ID selects all devices
         * of the source. */
        [[nodiscard]] float getControl(InputControl control) const;
        /** @brief Return the last routed mouse position in window coordinates.
         */
        [[nodiscard]] glm::vec2 getMousePosition() const {
            return m_capture.mouse ? glm::vec2(0.0f) : m_mousePosition;
        }
        [[nodiscard]] const std::vector<TouchContact> &
        getTouchContacts() const {
            return m_contacts;
        }
        /** @brief Return borrowed device pointers, valid until the device
         * disconnects. */
        [[nodiscard]] const std::vector<IInputDevice *> &getDevices() const {
            return m_devices;
        }

        /** @brief Backend entry points. Values are queued until update(). */
        void submit(InputControl control, float value);
        void setMousePosition(glm::vec2 position);
        void addMouseDelta(glm::vec2 delta);
        void addMouseScroll(glm::vec2 delta);
        void submitText(std::string text);
        void submitTouch(TouchContact contact, TouchPhase phase);
        void releaseAll();
        void releaseDevice(InputSource source, uint32_t id);
        void addDevice(IInputDevice &device);
        void removeDevice(InputSource source, uint32_t id);

      private:
        using ControlKey = std::tuple<InputSource, uint32_t, bool, int>;
        struct ControlState {
            float physical = 0.0f;
            float routed = 0.0f;
            bool blocked = false;
        };
        struct ControlEvent {
            InputControl control;
            float value;
            bool accumulate;
        };
        struct TouchEvent {
            TouchContact contact;
            TouchPhase phase;
        };
        struct PositionEvent {
            glm::vec2 position;
        };
        struct ResetEvent {
            std::optional<InputSource> source;
            uint32_t id;
        };
        using PendingEvent =
            std::variant<ControlEvent, TouchEvent, TextInputEvent,
                         PositionEvent, ResetEvent>;
        struct ActionState {
            bool down = false;
            bool pressed = false;
            bool released = false;
            bool pressedForFixed = false;
            bool releasedForFixed = false;
        };

        [[nodiscard]] bool isCaptured(InputSource source) const;
        void setRouted(const ControlKey &key, ControlState &state, float value);
        void applyControl(const ControlEvent &event);
        void evaluateActions();
        void applyTouch(const TouchEvent &event);
        template <typename T> void send(T event) const;

        EventBus *m_eventBus = nullptr;
        InputCapture m_capture;
        glm::vec2 m_mousePosition{0.0f};
        std::map<ControlKey, ControlState> m_controls;
        std::vector<PendingEvent> m_pending;
        std::vector<TouchContact> m_contacts;
        std::vector<IInputDevice *> m_devices;
        std::map<std::string, std::shared_ptr<InputContext>> m_contexts;
        std::vector<std::shared_ptr<InputContext>> m_stack;
        std::map<std::string, ActionState> m_actions;
        bool m_contextChanged = false;
        bool m_inFixedStep = false;
    };

} // namespace axiom
