/**
 * @file InputTypes.h
 * @brief Device-independent input identifiers and events.
 */
#pragma once

#include <glm/glm.hpp>

#include <cstdint>
#include <optional>
#include <string>

namespace axiom {

    /** @brief The source of a control. */
    enum class InputSource : uint8_t {
        keyboard,
        mouse,
        gamepad,
        joystick,
        joystickHat,
        touchscreen,
        custom
    };

    /** @brief Identifies a control on one device or on any device of its
     * source. */
    struct InputControl {
        InputSource source = InputSource::keyboard;
        int code = 0;
        std::optional<uint32_t> deviceId;
        bool axis = false;
    };

    /** @brief Mouse axis codes used by bindings. Values are per-frame deltas.
     */
    enum class MouseAxis : uint8_t { deltaX, deltaY, scrollX, scrollY };

    /** @brief Controls which input sources are reserved for the UI. */
    struct InputCapture {
        bool keyboard = false;
        bool mouse = false;
        bool touch = false;
        bool gamepad = false;
    };

    /** @brief Lifecycle of a touch contact. */
    enum class TouchPhase : uint8_t { started, moved, ended, canceled };

    /** @brief A contact on a touchscreen, in window-relative coordinates. */
    struct TouchContact {
        uint64_t deviceId = 0;
        uint64_t fingerId = 0;
        glm::vec2 position{0.0f};
        glm::vec2 delta{0.0f};
        float pressure = 0.0f;
    };

    /** @brief Published when a logical action changes state. */
    struct ActionPressedEvent {
        std::string action;
    };
    /** @brief Published when a logical action is released. */
    struct ActionReleasedEvent {
        std::string action;
    };
    /** @brief A routed keyboard key changed state. */
    struct KeyPressedEvent {
        int key;
    };
    struct KeyReleasedEvent {
        int key;
    };
    /** @brief A routed mouse button changed state. */
    struct MouseButtonPressedEvent {
        int button;
    };
    struct MouseButtonReleasedEvent {
        int button;
    };
    /** @brief UTF-8 text entered by the user. */
    struct TextInputEvent {
        std::string text;
    };
    /** @brief A touchscreen contact changed. */
    struct TouchStartedEvent {
        TouchContact contact;
    };
    /** @brief A touchscreen contact moved. */
    struct TouchMovedEvent {
        TouchContact contact;
    };
    /** @brief A touchscreen contact ended. */
    struct TouchEndedEvent {
        TouchContact contact;
    };
    /** @brief A touchscreen contact was canceled. */
    struct TouchCanceledEvent {
        TouchContact contact;
    };
    /** @brief A device became available. */
    struct InputDeviceConnectedEvent {
        InputSource source;
        uint32_t deviceId;
    };
    /** @brief A device was removed. */
    struct InputDeviceDisconnectedEvent {
        InputSource source;
        uint32_t deviceId;
    };

} // namespace axiom
