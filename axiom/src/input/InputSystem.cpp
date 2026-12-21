/**
 * @file InputSystem.cpp
 * @brief Implements frame-based input routing and action evaluation.
 */
#include "axiom/Input/InputSystem.h"
#include "axiom/events/EventBus.h"

#include <algorithm>
#include <cmath>
#include <set>
#include <utility>

namespace axiom {

    template <typename T> void InputSystem::send(T event) const {
        if (m_eventBus)
            m_eventBus->publish(event);
    }

    void InputSystem::registerContext(std::shared_ptr<InputContext> context) {
        if (context)
            m_contexts[context->getName()] = std::move(context);
    }

    bool InputSystem::pushContext(const std::string &name) {
        const auto it = m_contexts.find(name);
        if (it == m_contexts.end())
            return false;
        m_stack.push_back(it->second);
        m_contextChanged = true;
        return true;
    }

    void InputSystem::popContext() {
        if (!m_stack.empty()) {
            m_stack.pop_back();
            m_contextChanged = true;
        }
    }

    void InputSystem::clearContexts() {
        m_stack.clear();
        m_contextChanged = true;
    }

    const InputContext *InputSystem::getActiveContext() const {
        return m_stack.empty() ? nullptr : m_stack.back().get();
    }

    bool InputSystem::isCaptured(InputSource source) const {
        switch (source) {
        case InputSource::keyboard:
            return m_capture.keyboard;
        case InputSource::mouse:
            return m_capture.mouse;
        case InputSource::gamepad:
            return m_capture.gamepad;
        default:
            return false;
        }
    }

    void InputSystem::submit(InputControl control, float value) {
        m_pending.emplace_back(ControlEvent{control, value, false});
    }

    void InputSystem::setMousePosition(glm::vec2 position) {
        m_pending.emplace_back(PositionEvent{position});
    }

    void InputSystem::addMouseDelta(glm::vec2 delta) {
        m_pending.emplace_back(
            ControlEvent{{InputSource::mouse, 0, 0, true}, delta.x, true});
        m_pending.emplace_back(
            ControlEvent{{InputSource::mouse, 1, 0, true}, delta.y, true});
    }

    void InputSystem::addMouseScroll(glm::vec2 delta) {
        m_pending.emplace_back(
            ControlEvent{{InputSource::mouse, 2, 0, true}, delta.x, true});
        m_pending.emplace_back(
            ControlEvent{{InputSource::mouse, 3, 0, true}, delta.y, true});
    }

    void InputSystem::submitText(std::string text) {
        m_pending.emplace_back(TextInputEvent{std::move(text)});
    }

    void InputSystem::submitTouch(TouchContact contact, TouchPhase phase) {
        m_pending.emplace_back(TouchEvent{contact, phase});
    }

    void InputSystem::releaseAll() {
        m_pending.emplace_back(ResetEvent{std::nullopt, 0});
    }

    void InputSystem::releaseDevice(InputSource source, uint32_t id) {
        m_pending.emplace_back(ResetEvent{source, id});
    }

    void InputSystem::addDevice(IInputDevice &device) {
        m_devices.push_back(&device);
        send(InputDeviceConnectedEvent{device.getSource(), device.getId()});
    }

    void InputSystem::removeDevice(InputSource source, uint32_t id) {
        releaseDevice(source, id);
        std::erase_if(m_devices, [=](const IInputDevice *device) {
            return device->getSource() == source && device->getId() == id;
        });
        send(InputDeviceDisconnectedEvent{source, id});
    }

    float InputSystem::getControl(InputControl control) const {
        float result = 0.0f;
        for (const auto &[key, state] : m_controls) {
            const auto &[source, id, axis, code] = key;
            if (source == control.source && axis == control.axis &&
                code == control.code &&
                (!control.deviceId || *control.deviceId == id))
                result += state.routed;
        }
        return result;
    }

    void InputSystem::setRouted(const ControlKey &key, ControlState &state,
                                float value) {
        const auto &[source, id, axis, code] = key;
        const bool wasDown = state.routed > 0.5f;
        const bool isDown = value > 0.5f;
        state.routed = value;
        if (axis || wasDown == isDown)
            return;
        if (source == InputSource::keyboard) {
            if (isDown)
                send(KeyPressedEvent{code});
            else
                send(KeyReleasedEvent{code});
        } else if (source == InputSource::mouse) {
            if (isDown)
                send(MouseButtonPressedEvent{code});
            else
                send(MouseButtonReleasedEvent{code});
        }
    }

    void InputSystem::applyControl(const ControlEvent &event) {
        const auto &control = event.control;
        const ControlKey key{control.source, control.deviceId.value_or(0),
                             control.axis, control.code};
        auto &state = m_controls[key];
        if (event.accumulate) {
            if (!isCaptured(control.source))
                state.routed += event.value;
            return;
        }
        state.physical = event.value;
        const float neutralThreshold = control.axis ? 0.15f : 0.001f;
        if (isCaptured(control.source)) {
            state.blocked = std::abs(event.value) > neutralThreshold;
            setRouted(key, state, 0.0f);
        } else if (state.blocked) {
            if (std::abs(event.value) <= neutralThreshold)
                state.blocked = false;
            setRouted(key, state, 0.0f);
        } else {
            setRouted(key, state, event.value);
        }
    }

    void InputSystem::evaluateActions() {
        const auto *context = getActiveContext();
        if (!context)
            return;
        for (const auto &[name, bindings] : context->getActionMap().m_buttons) {
            bool down = false;
            for (const auto &binding : bindings)
                down = down || getControl(binding) > 0.5f;
            auto &state = m_actions[name];
            if (down == state.down)
                continue;
            state.down = down;
            if (down) {
                state.pressed = state.pressedForFixed = true;
                send(ActionPressedEvent{name});
            } else {
                state.released = state.releasedForFixed = true;
                send(ActionReleasedEvent{name});
            }
        }
    }

    void InputSystem::applyTouch(const TouchEvent &event) {
        auto it =
            std::ranges::find_if(m_contacts, [&](const TouchContact &contact) {
                return contact.deviceId == event.contact.deviceId &&
                       contact.fingerId == event.contact.fingerId;
            });
        if (m_capture.touch) {
            if (it != m_contacts.end()) {
                send(TouchCanceledEvent{*it});
                m_contacts.erase(it);
            }
            return;
        }
        if (event.phase == TouchPhase::started) {
            if (it == m_contacts.end()) {
                m_contacts.push_back(event.contact);
                send(TouchStartedEvent{event.contact});
            }
        } else if (it != m_contacts.end()) {
            if (event.phase == TouchPhase::moved) {
                *it = event.contact;
                send(TouchMovedEvent{event.contact});
            } else {
                if (event.phase == TouchPhase::ended)
                    send(TouchEndedEvent{event.contact});
                else
                    send(TouchCanceledEvent{event.contact});
                m_contacts.erase(it);
            }
        }
    }

    void InputSystem::update() {
        for (auto &[name, state] : m_actions) {
            state.pressed = false;
            state.released = false;
        }
        if (m_contextChanged) {
            for (auto &[name, state] : m_actions) {
                if (state.down) {
                    state.down = false;
                    state.released = state.releasedForFixed = true;
                    send(ActionReleasedEvent{name});
                }
            }
            m_contextChanged = false;
        }
        for (auto &[key, state] : m_controls) {
            const auto &[source, id, axis, code] = key;
            if (source == InputSource::mouse && axis) {
                state = {};
            } else if (isCaptured(source)) {
                setRouted(key, state, 0.0f);
                state.blocked =
                    std::abs(state.physical) > (axis ? 0.15f : 0.001f);
            }
        }
        if (m_capture.touch) {
            for (const auto &contact : m_contacts)
                send(TouchCanceledEvent{contact});
            m_contacts.clear();
        }
        evaluateActions();
        std::vector<PendingEvent> pending;
        pending.swap(m_pending);
        for (const auto &event : pending) {
            if (const auto *control = std::get_if<ControlEvent>(&event)) {
                applyControl(*control);
                evaluateActions();
            } else if (const auto *touch = std::get_if<TouchEvent>(&event)) {
                applyTouch(*touch);
            } else if (const auto *text = std::get_if<TextInputEvent>(&event)) {
                // Text is delivered to the application only when the UI does
                // not own it.
                if (!m_capture.keyboard)
                    send(*text);
            } else if (const auto *position =
                           std::get_if<PositionEvent>(&event)) {
                if (!m_capture.mouse)
                    m_mousePosition = position->position;
            } else if (const auto *reset = std::get_if<ResetEvent>(&event)) {
                for (auto &[key, state] : m_controls) {
                    const auto &[source, id, axis, code] = key;
                    if (!reset->source ||
                        (id == reset->id &&
                         (source == *reset->source ||
                          (*reset->source == InputSource::joystick &&
                           source == InputSource::joystickHat)))) {
                        setRouted(key, state, 0.0f);
                        state = {};
                    }
                }
                if (!reset->source) {
                    for (const auto &contact : m_contacts)
                        send(TouchCanceledEvent{contact});
                    m_contacts.clear();
                }
                evaluateActions();
            }
        }
    }

    bool InputSystem::isActionPressed(const std::string &action) const {
        const auto it = m_actions.find(action);
        return it != m_actions.end() && it->second.down;
    }

    bool InputSystem::wasActionPressed(const std::string &action) const {
        const auto it = m_actions.find(action);
        return it != m_actions.end() &&
               (m_inFixedStep ? it->second.pressedForFixed : it->second.pressed);
    }

    bool InputSystem::wasActionReleased(const std::string &action) const {
        const auto it = m_actions.find(action);
        return it != m_actions.end() &&
               (m_inFixedStep ? it->second.releasedForFixed : it->second.released);
    }

    float InputSystem::getAxis(const std::string &axis) const {
        const auto *context = getActiveContext();
        if (!context)
            return 0.0f;
        const auto &axes = context->getActionMap().m_axes;
        const auto it = axes.find(axis);
        if (it == axes.end())
            return 0.0f;
        float value = 0.0f;
        for (const auto &binding : it->second) {
            float input = getControl(binding.control);
            if (std::abs(input) < binding.deadzone)
                input = 0.0f;
            value += input * binding.scale * (binding.invert ? -1.0f : 1.0f);
        }
        return value;
    }

    glm::vec2 InputSystem::getAxis2D(const std::string &axis) const {
        const auto *context = getActiveContext();
        if (!context)
            return glm::vec2(0.0f);
        const auto &vectors = context->getActionMap().m_vectors;
        const auto it = vectors.find(axis);
        if (it == vectors.end())
            return glm::vec2(0.0f);
        return {getAxis(it->second.x), getAxis(it->second.y)};
    }

} // namespace axiom
