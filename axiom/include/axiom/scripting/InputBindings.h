#pragma once

#include <axiom/Input/Input.h>
#include <axiom/input/InputSystem.h>
#include <axiom/scripting/ScriptSystem.h>

#include <SDL3/SDL.h>

#include <stdexcept>
#include <string>

namespace axiom::scripting {

namespace detail {
inline int Checked(int code, int invalid, const char* kind, const std::string& name) {
    if (code == invalid) throw std::invalid_argument(std::string("Unknown ") + kind + ": " + name);
    return code;
}
inline KeyCode Key(const std::string& name) {
    return Checked(SDL_GetScancodeFromName(name.c_str()), SDL_SCANCODE_UNKNOWN, "key", name);
}
inline MouseCode Mouse(const std::string& name) {
    if (name == "left") return mouse::left;
    if (name == "right") return mouse::right;
    if (name == "middle") return mouse::middle;
    if (name == "x1") return mouse::button4;
    if (name == "x2") return mouse::button5;
    throw std::invalid_argument("Unknown mouse button: " + name);
}
inline GamepadButton Button(const std::string& name) {
    return Checked(SDL_GetGamepadButtonFromString(name.c_str()), SDL_GAMEPAD_BUTTON_INVALID, "gamepad button", name);
}
inline GamepadAxis Axis(const std::string& name) {
    return Checked(SDL_GetGamepadAxisFromString(name.c_str()), SDL_GAMEPAD_AXIS_INVALID, "gamepad axis", name);
}
inline GamepadSensor Sensor(const std::string& name) {
    if (name == "accelerometer") return gamepad_sensors::accelerometer;
    if (name == "gyroscope") return gamepad_sensors::gyroscope;
    throw std::invalid_argument("Unknown sensor: " + name);
}
} // namespace detail

// Gives every script file the read-only table "Input". Call once per ScriptSystem, before
// the first script loads. "input" must outlive the system.
inline void RegisterInputBindings(ScriptSystem& scripts, const InputSystem& input) {
    auto& state = scripts.state();
    state.registerUserType<glm::vec2>("Vec2")
        .property("x", &glm::vec2::x)
        .property("y", &glm::vec2::y);

    std::string fields;
    const auto add = [&](const std::string& name, auto function) {
        state.setFunction("__input_" + name, std::move(function));
        fields += name + " = __input_" + name + ",";
    };
    // Raw "just pressed" state is per frame and would be lost or repeated in
    // fixed steps, so fail loudly there.
    const auto perFrame = [&input] {
        if (input.inFixedStep())
            throw std::runtime_error("Raw press/release edges are not available in onFixedUpdate; use an action");
    };

    // Actions and axes of the active InputContext.
    add("isActionPressed", [&input](std::string n) { return input.isActionPressed(n); });
    add("wasActionPressed", [&input](std::string n) { return input.wasActionPressed(n); });
    add("wasActionReleased", [&input](std::string n) { return input.wasActionReleased(n); });
    add("getAxis", [&input](std::string n) { return input.getAxis(n); });
    add("getAxis2D", [&input](std::string n) { return input.getAxis2D(n); });

    // Keyboard and mouse
    add("isKeyPressed", [](std::string n) { return Input::isKeyPressed(detail::Key(n)); });
    add("wasKeyPressed", [perFrame](std::string n) { perFrame(); return Input::isKeyJustPressed(detail::Key(n)); });
    add("wasKeyReleased", [perFrame](std::string n) { perFrame(); return Input::isKeyReleased(detail::Key(n)); });
    add("isMousePressed", [](std::string n) { return Input::isMousePressed(detail::Mouse(n)); });
    add("wasMousePressed", [perFrame](std::string n) { perFrame(); return Input::isMouseJustPressed(detail::Mouse(n)); });
    add("wasMouseReleased", [perFrame](std::string n) { perFrame(); return Input::isMouseReleased(detail::Mouse(n)); });
    add("getMousePosition", [] { return Input::getMousePosition(); });
    add("getMouseDelta", [] { return Input::getMouseDelta(); });
    add("getMouseScroll", [] { return Input::getMouseScroll(); });

    // Gamepad; id is the slot, 0 for the first one.
    add("isGamepadConnected", [](int id) { return Input::isGamepadConnected(id); });
    add("getGamepadName", [](int id) { return Input::getGamepadName(id); });
    add("isGamepadPressed", [](std::string n, int id) { return Input::isGamepadPressed(detail::Button(n), id); });
    add("wasGamepadPressed", [perFrame](std::string n, int id) { perFrame(); return Input::isGamepadJustPressed(detail::Button(n), id); });
    add("wasGamepadReleased", [perFrame](std::string n, int id) { perFrame(); return Input::isGamepadReleased(detail::Button(n), id); });
    add("getGamepadAxis", [](std::string n, int id) { return Input::getGamepadAxis(detail::Axis(n), id); });
    add("getGamepadLeftStick", [](int id) { return Input::getGamepadLeftStick(id); });
    add("getGamepadRightStick", [](int id) { return Input::getGamepadRightStick(id); });
    add("getGamepadLeftTrigger", [](int id) { return Input::getGamepadLeftTrigger(id); });
    add("getGamepadRightTrigger", [](int id) { return Input::getGamepadRightTrigger(id); });
    add("rumbleGamepad", [](int low, int high, int ms, int id) {
        return Input::rumbleGamepad(static_cast<uint16_t>(low), static_cast<uint16_t>(high), ms, id);
    });
    add("rumbleGamepadTriggers", [](int left, int right, int ms, int id) {
        return Input::rumbleGamepadTriggers(static_cast<uint16_t>(left), static_cast<uint16_t>(right), ms, id);
    });
    add("setGamepadLed", [](int r, int g, int b, int id) {
        return Input::setGamepadLed(static_cast<uint8_t>(r), static_cast<uint8_t>(g), static_cast<uint8_t>(b), id);
    });
    add("setGamepadSensorEnabled", [](std::string n, bool enabled, int id) {
        return Input::setGamepadSensorEnabled(detail::Sensor(n), enabled, id);
    });
    add("getGamepadSensor", [](std::string n, int id) {
        glm::vec3 data{0.0f};
        (void)Input::getGamepadSensorData(detail::Sensor(n), &data.x, 3, id);
        return data;
    });
    add("getGamepadTouchpadCount", [](int id) { return Input::getGamepadTouchpadCount(id); });
    add("getGamepadTouchpadFingerCount", [](int pad, int id) { return Input::getGamepadTouchpadFingerCount(pad, id); });
    // x, y, pressure, down (1 or 0)
    add("getGamepadTouchpadFinger", [](int pad, int finger, int id) {
        bool down = false;
        glm::vec4 result{0.0f};
        if (Input::getGamepadTouchpadFinger(pad, finger, down, result.x, result.y, result.z, id))
            result.w = down ? 1.0f : 0.0f;
        return result;
    });

    // Joystick and custom devices; buttons, axes and hats are zero-based.
    add("isJoystickConnected", [](int id) { return Input::isJoystickConnected(id); });
    add("getJoystickName", [](int id) { return Input::getJoystickName(id); });
    add("getJoystickAxis", [](int axis, int id) { return Input::getJoystickAxis(axis, id); });
    add("isJoystickButtonPressed", [](int b, int id) { return Input::isJoystickButtonPressed(b, id); });
    add("wasJoystickButtonPressed", [perFrame](int b, int id) { perFrame(); return Input::isJoystickButtonJustPressed(b, id); });
    add("wasJoystickButtonReleased", [perFrame](int b, int id) { perFrame(); return Input::isJoystickButtonReleased(b, id); });
    add("getJoystickHat", [](int hat, int id) { return static_cast<int>(Input::getJoystickHat(hat, id)); });
    add("rumbleJoystick", [](int low, int high, int ms, int id) {
        return Input::rumbleJoystick(static_cast<uint16_t>(low), static_cast<uint16_t>(high), ms, id);
    });
    add("setJoystickLed", [](int r, int g, int b, int id) {
        return Input::setJoystickLed(static_cast<uint8_t>(r), static_cast<uint8_t>(g), static_cast<uint8_t>(b), id);
    });
    add("isCustomDeviceConnected", [](int id) { return Input::isCustomDeviceConnected(id); });
    add("getCustomDeviceAxis", [](int axis, int id) { return Input::getCustomDeviceAxis(axis, id); });
    add("isCustomDeviceButtonPressed", [](int b, int id) { return Input::isCustomDeviceButtonPressed(b, id); });
    add("wasCustomDeviceButtonPressed", [perFrame](int b, int id) { perFrame(); return Input::isCustomDeviceButtonJustPressed(b, id); });
    add("wasCustomDeviceButtonReleased", [perFrame](int b, int id) { perFrame(); return Input::isCustomDeviceButtonReleased(b, id); });
    add("getCustomDeviceHat", [](int hat, int id) { return static_cast<int>(Input::getCustomDeviceHat(hat, id)); });

    scripts.addLibrary("Input", fields);
}

} // namespace axiom::scripting
