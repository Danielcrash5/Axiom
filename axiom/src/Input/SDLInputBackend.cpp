/**
 * @file SDLInputBackend.cpp
 * @brief Translates SDL input and owns optional device capabilities.
 */
#include "axiom/Input/SDLInputBackend.h"
#include "axiom/Input/InputSystem.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <array>
#include <limits>
#include <map>
#include <memory>
#include <string>

namespace axiom {
    namespace {

        class NamedDevice final : public IInputDevice {
          public:
            NamedDevice(InputSource source, uint32_t id, std::string name)
                : m_source(source), m_id(id), m_name(std::move(name)) {}
            [[nodiscard]] uint32_t getId() const override { return m_id; }
            [[nodiscard]] InputSource getSource() const override {
                return m_source;
            }
            [[nodiscard]] std::string getName() const override {
                return m_name;
            }

          private:
            InputSource m_source;
            uint32_t m_id;
            std::string m_name;
        };

        Uint16 motorStrength(float value) {
            return static_cast<Uint16>(std::clamp(value, 0.0f, 1.0f) *
                                       65535.0f);
        }

        Uint32 durationMs(std::chrono::milliseconds duration) {
            return static_cast<Uint32>(std::clamp<int64_t>(
                duration.count(), 0, std::numeric_limits<Uint32>::max()));
        }

        SDL_SensorType sensorType(MotionSensor sensor) {
            return sensor == MotionSensor::accelerometer ? SDL_SENSOR_ACCEL
                                                         : SDL_SENSOR_GYRO;
        }

        class SDLControllerDevice final : public IInputDevice,
                                          public IRumbleDevice,
                                          public ILedDevice,
                                          public ITouchInput,
                                          public IMotionSensor,
                                          public IForceFeedbackDevice {
          public:
            explicit SDLControllerDevice(SDL_Gamepad *gamepad)
                : m_gamepad(gamepad),
                  m_joystick(SDL_GetGamepadJoystick(gamepad)),
                  m_source(InputSource::gamepad),
                  m_id(SDL_GetGamepadID(gamepad)) {
                m_properties = SDL_GetGamepadProperties(gamepad);
            }

            explicit SDLControllerDevice(SDL_Joystick *joystick)
                : m_joystick(joystick), m_source(InputSource::joystick),
                  m_id(SDL_GetJoystickID(joystick)) {
                m_properties = SDL_GetJoystickProperties(joystick);
                m_haptic = SDL_OpenHapticFromJoystick(joystick);
            }

            SDLControllerDevice(const SDLControllerDevice &) = delete;
            SDLControllerDevice &
            operator=(const SDLControllerDevice &) = delete;
            SDLControllerDevice(SDLControllerDevice &&) = delete;
            SDLControllerDevice &operator=(SDLControllerDevice &&) = delete;

            ~SDLControllerDevice() override {
                stopForceFeedback();
                if (m_haptic)
                    SDL_CloseHaptic(m_haptic);
                if (m_gamepad)
                    SDL_CloseGamepad(m_gamepad);
                else if (m_joystick)
                    SDL_CloseJoystick(m_joystick);
            }

            [[nodiscard]] uint32_t getId() const override { return m_id; }
            [[nodiscard]] InputSource getSource() const override {
                return m_source;
            }
            [[nodiscard]] std::string getName() const override {
                const char *name = m_gamepad ? SDL_GetGamepadName(m_gamepad)
                                             : SDL_GetJoystickName(m_joystick);
                return name ? name : "";
            }

            IRumbleDevice *getRumbleDevice() override {
                return property(SDL_PROP_JOYSTICK_CAP_RUMBLE_BOOLEAN) ||
                               supportsTriggerRumble()
                           ? this
                           : nullptr;
            }
            ILedDevice *getLedDevice() override {
                return property(SDL_PROP_JOYSTICK_CAP_RGB_LED_BOOLEAN) ||
                               property(SDL_PROP_JOYSTICK_CAP_MONO_LED_BOOLEAN)
                           ? this
                           : nullptr;
            }
            ITouchInput *getTouchInput() override {
                return getTouchpadCount() > 0 ? this : nullptr;
            }
            IMotionSensor *getMotionSensor() override {
                return hasSensor(MotionSensor::accelerometer) ||
                               hasSensor(MotionSensor::gyroscope)
                           ? this
                           : nullptr;
            }
            IForceFeedbackDevice *getForceFeedbackDevice() override {
                return m_haptic && (SDL_GetHapticFeatures(m_haptic) &
                                    SDL_HAPTIC_CONSTANT)
                           ? this
                           : nullptr;
            }

            bool rumble(float low, float high,
                        std::chrono::milliseconds duration) override {
                return m_gamepad
                           ? SDL_RumbleGamepad(m_gamepad, motorStrength(low),
                                               motorStrength(high),
                                               durationMs(duration))
                           : SDL_RumbleJoystick(m_joystick, motorStrength(low),
                                                motorStrength(high),
                                                durationMs(duration));
            }
            [[nodiscard]] bool supportsTriggerRumble() const override {
                return property(SDL_PROP_JOYSTICK_CAP_TRIGGER_RUMBLE_BOOLEAN);
            }
            bool rumbleTriggers(float left, float right,
                                std::chrono::milliseconds duration) override {
                if (!supportsTriggerRumble())
                    return false;
                return m_gamepad
                           ? SDL_RumbleGamepadTriggers(
                                 m_gamepad, motorStrength(left),
                                 motorStrength(right), durationMs(duration))
                           : SDL_RumbleJoystickTriggers(
                                 m_joystick, motorStrength(left),
                                 motorStrength(right), durationMs(duration));
            }
            [[nodiscard]] bool supportsRgb() const override {
                return property(SDL_PROP_JOYSTICK_CAP_RGB_LED_BOOLEAN);
            }
            bool setLedColor(uint8_t red, uint8_t green,
                             uint8_t blue) override {
                return m_gamepad
                           ? SDL_SetGamepadLED(m_gamepad, red, green, blue)
                           : SDL_SetJoystickLED(m_joystick, red, green, blue);
            }
            [[nodiscard]] int getTouchpadCount() const override {
                return m_gamepad
                           ? std::max(0, SDL_GetNumGamepadTouchpads(m_gamepad))
                           : 0;
            }
            [[nodiscard]] int getFingerCount(int pad) const override {
                return m_gamepad ? std::max(0, SDL_GetNumGamepadTouchpadFingers(
                                                   m_gamepad, pad))
                                 : 0;
            }
            bool getFinger(int pad, int finger, bool &down, float &x, float &y,
                           float &pressure) const override {
                return m_gamepad &&
                       SDL_GetGamepadTouchpadFinger(m_gamepad, pad, finger,
                                                    &down, &x, &y, &pressure);
            }
            [[nodiscard]] bool hasSensor(MotionSensor sensor) const override {
                return m_gamepad &&
                       SDL_GamepadHasSensor(m_gamepad, sensorType(sensor));
            }
            bool setSensorEnabled(MotionSensor sensor, bool enabled) override {
                return hasSensor(sensor) &&
                       SDL_SetGamepadSensorEnabled(m_gamepad,
                                                   sensorType(sensor), enabled);
            }
            bool getSensorData(MotionSensor sensor,
                               glm::vec3 &value) const override {
                std::array<float, 3> data{};
                if (!hasSensor(sensor) ||
                    !SDL_GetGamepadSensorData(m_gamepad, sensorType(sensor),
                                              data.data(), 3))
                    return false;
                value = {data[0], data[1], data[2]};
                return true;
            }
            bool playConstantForce(const ForceFeedbackEffect &effect) override {
                if (!m_haptic)
                    return false;
                stopForceFeedback();
                SDL_HapticEffect native{};
                native.type = SDL_HAPTIC_CONSTANT;
                native.constant.type = SDL_HAPTIC_CONSTANT;
                native.constant.direction.type = SDL_HAPTIC_CARTESIAN;
                native.constant.direction.dir[0] = 1;
                native.constant.length = durationMs(effect.duration);
                native.constant.level = static_cast<Sint16>(
                    std::clamp(effect.strength, -1.0f, 1.0f) * 32767.0f);
                if (!SDL_HapticEffectSupported(m_haptic, &native))
                    return false;
                m_effect = SDL_CreateHapticEffect(m_haptic, &native);
                if (m_effect < 0)
                    return false;
                if (!SDL_RunHapticEffect(m_haptic, m_effect, 1)) {
                    SDL_DestroyHapticEffect(m_haptic, m_effect);
                    m_effect = -1;
                    return false;
                }
                return true;
            }
            void stopForceFeedback() override {
                if (m_haptic && m_effect >= 0) {
                    SDL_DestroyHapticEffect(m_haptic, m_effect);
                    m_effect = -1;
                }
            }

          private:
            bool property(const char *name) const {
                return m_properties &&
                       SDL_GetBooleanProperty(m_properties, name, false);
            }
            SDL_Gamepad *m_gamepad = nullptr;
            SDL_Joystick *m_joystick = nullptr;
            SDL_Haptic *m_haptic = nullptr;
            SDL_HapticEffectID m_effect = -1;
            InputSource m_source;
            uint32_t m_id;
            SDL_PropertiesID m_properties = 0;
        };

        float normalizeAxis(Sint16 value) {
            return value < 0 ? static_cast<float>(value) / 32768.0f
                             : static_cast<float>(value) / 32767.0f;
        }
    } // namespace

    struct SDLInputBackend::Impl {
        explicit Impl(InputSystem &system) : input(system) {}
        InputSystem &input;
        SDL_WindowID windowId = 0;
        std::map<std::pair<InputSource, uint32_t>,
                 std::unique_ptr<IInputDevice>>
            devices;

        void add(std::unique_ptr<IInputDevice> device) {
            const auto key =
                std::make_pair(device->getSource(), device->getId());
            if (devices.contains(key))
                return;
            input.addDevice(*device);
            devices.emplace(key, std::move(device));
        }

        void open(InputSource source, SDL_JoystickID id) {
            if (devices.contains({source, id}))
                return;
            if (source == InputSource::gamepad) {
                if (auto *pad = SDL_OpenGamepad(id)) {
                    add(std::make_unique<SDLControllerDevice>(pad));
                    for (int button = 0; button < SDL_GAMEPAD_BUTTON_COUNT;
                         ++button) {
                        if (SDL_GetGamepadButton(
                                pad, static_cast<SDL_GamepadButton>(button)))
                            input.submit({source, button, id}, 1.0f);
                    }
                    for (int axis = 0; axis < SDL_GAMEPAD_AXIS_COUNT; ++axis) {
                        float value = normalizeAxis(SDL_GetGamepadAxis(
                            pad, static_cast<SDL_GamepadAxis>(axis)));
                        if (axis == SDL_GAMEPAD_AXIS_LEFT_TRIGGER ||
                            axis == SDL_GAMEPAD_AXIS_RIGHT_TRIGGER)
                            value = std::max(0.0f, value);
                        if (value != 0.0f)
                            input.submit({source, axis, id, true}, value);
                    }
                }
            } else if (auto *stick = SDL_OpenJoystick(id)) {
                add(std::make_unique<SDLControllerDevice>(stick));
                for (int button = 0; button < SDL_GetNumJoystickButtons(stick);
                     ++button) {
                    if (SDL_GetJoystickButton(stick, button))
                        input.submit({source, button, id}, 1.0f);
                }
                for (int axis = 0; axis < SDL_GetNumJoystickAxes(stick);
                     ++axis) {
                    const float value =
                        normalizeAxis(SDL_GetJoystickAxis(stick, axis));
                    if (value != 0.0f)
                        input.submit({source, axis, id, true}, value);
                }
                for (int hat = 0; hat < SDL_GetNumJoystickHats(stick); ++hat) {
                    const unsigned int value = SDL_GetJoystickHat(stick, hat);
                    for (unsigned int mask : {SDL_HAT_UP, SDL_HAT_RIGHT,
                                              SDL_HAT_DOWN, SDL_HAT_LEFT}) {
                        if (value & mask)
                            input.submit({InputSource::joystickHat,
                                          hat * 256 + static_cast<int>(mask),
                                          id},
                                         1.0f);
                    }
                }
            }
        }

        void remove(InputSource source, uint32_t id) {
            const auto it = devices.find({source, id});
            if (it != devices.end()) {
                input.removeDevice(source, id);
                devices.erase(it);
            }
        }
    };

    SDLInputBackend::SDLInputBackend(InputSystem &input)
        : m_impl(std::make_unique<Impl>(input)) {}
    SDLInputBackend::~SDLInputBackend() { shutdown(); }

    void SDLInputBackend::init(SDL_Window *window) {
        m_impl->windowId = SDL_GetWindowID(window);
        m_impl->add(std::make_unique<NamedDevice>(InputSource::keyboard, 0,
                                                  "Keyboard"));
        m_impl->add(
            std::make_unique<NamedDevice>(InputSource::mouse, 0, "Mouse"));
        m_impl->add(std::make_unique<NamedDevice>(InputSource::touchscreen, 0,
                                                  "Touchscreen"));
        int count = 0;
        SDL_JoystickID *ids = SDL_GetGamepads(&count);
        for (int i = 0; ids && i < count; ++i)
            m_impl->open(InputSource::gamepad, ids[i]);
        SDL_free(ids);
        ids = SDL_GetJoysticks(&count);
        for (int i = 0; ids && i < count; ++i)
            m_impl->open(InputSource::joystick, ids[i]);
        SDL_free(ids);
    }

    void SDLInputBackend::shutdown() {
        while (!m_impl->devices.empty()) {
            const auto [source, id] = m_impl->devices.begin()->first;
            m_impl->remove(source, id);
        }
    }

    void SDLInputBackend::processEvent(const SDL_Event &event) {
        auto &input = m_impl->input;
        SDL_WindowID windowId = 0;
        switch (event.type) {
        case SDL_EVENT_KEY_DOWN:
        case SDL_EVENT_KEY_UP:
            windowId = event.key.windowID;
            break;
        case SDL_EVENT_MOUSE_BUTTON_DOWN:
        case SDL_EVENT_MOUSE_BUTTON_UP:
            windowId = event.button.windowID;
            break;
        case SDL_EVENT_MOUSE_MOTION:
            windowId = event.motion.windowID;
            break;
        case SDL_EVENT_MOUSE_WHEEL:
            windowId = event.wheel.windowID;
            break;
        case SDL_EVENT_TEXT_INPUT:
            windowId = event.text.windowID;
            break;
        case SDL_EVENT_FINGER_DOWN:
        case SDL_EVENT_FINGER_MOTION:
        case SDL_EVENT_FINGER_UP:
        case SDL_EVENT_FINGER_CANCELED:
            windowId = event.tfinger.windowID;
            break;
        case SDL_EVENT_WINDOW_FOCUS_LOST:
            windowId = event.window.windowID;
            break;
        default:
            break;
        }
        if (windowId && windowId != m_impl->windowId)
            return;

        switch (event.type) {
        case SDL_EVENT_KEY_DOWN:
        case SDL_EVENT_KEY_UP:
            if (!event.key.repeat)
                input.submit({InputSource::keyboard,
                              static_cast<int>(event.key.scancode), 0},
                             event.key.down ? 1.0f : 0.0f);
            break;
        case SDL_EVENT_MOUSE_BUTTON_DOWN:
        case SDL_EVENT_MOUSE_BUTTON_UP:
            if (event.button.which != SDL_TOUCH_MOUSEID)
                input.submit({InputSource::mouse, event.button.button, 0},
                             event.button.down ? 1.0f : 0.0f);
            break;
        case SDL_EVENT_MOUSE_MOTION:
            if (event.motion.which != SDL_TOUCH_MOUSEID) {
                input.setMousePosition({event.motion.x, event.motion.y});
                input.addMouseDelta({event.motion.xrel, event.motion.yrel});
            }
            break;
        case SDL_EVENT_MOUSE_WHEEL:
            if (event.wheel.which != SDL_TOUCH_MOUSEID)
                input.addMouseScroll({event.wheel.x, event.wheel.y});
            break;
        case SDL_EVENT_TEXT_INPUT:
            if (event.text.text)
                input.submitText(event.text.text);
            break;
        case SDL_EVENT_FINGER_DOWN:
        case SDL_EVENT_FINGER_MOTION:
        case SDL_EVENT_FINGER_UP:
        case SDL_EVENT_FINGER_CANCELED: {
            if (event.tfinger.touchID == SDL_MOUSE_TOUCHID)
                break;
            const auto &finger = event.tfinger;
            const TouchPhase phase =
                event.type == SDL_EVENT_FINGER_DOWN     ? TouchPhase::started
                : event.type == SDL_EVENT_FINGER_MOTION ? TouchPhase::moved
                : event.type == SDL_EVENT_FINGER_UP     ? TouchPhase::ended
                                                        : TouchPhase::canceled;
            input.submitTouch({finger.touchID,
                               finger.fingerID,
                               {finger.x, finger.y},
                               {finger.dx, finger.dy},
                               finger.pressure},
                              phase);
            break;
        }
        case SDL_EVENT_GAMEPAD_ADDED:
            m_impl->open(InputSource::gamepad, event.gdevice.which);
            break;
        case SDL_EVENT_GAMEPAD_REMOVED:
            m_impl->remove(InputSource::gamepad, event.gdevice.which);
            break;
        case SDL_EVENT_JOYSTICK_ADDED:
            m_impl->open(InputSource::joystick, event.jdevice.which);
            break;
        case SDL_EVENT_JOYSTICK_REMOVED:
            m_impl->remove(InputSource::joystick, event.jdevice.which);
            break;
        case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
        case SDL_EVENT_GAMEPAD_BUTTON_UP:
            input.submit({InputSource::gamepad, event.gbutton.button,
                          event.gbutton.which},
                         event.gbutton.down ? 1.0f : 0.0f);
            break;
        case SDL_EVENT_GAMEPAD_AXIS_MOTION: {
            float value = normalizeAxis(event.gaxis.value);
            if (event.gaxis.axis == SDL_GAMEPAD_AXIS_LEFT_TRIGGER ||
                event.gaxis.axis == SDL_GAMEPAD_AXIS_RIGHT_TRIGGER)
                value = std::max(0.0f, value);
            input.submit({InputSource::gamepad, event.gaxis.axis,
                          event.gaxis.which, true},
                         value);
            break;
        }
        case SDL_EVENT_JOYSTICK_BUTTON_DOWN:
        case SDL_EVENT_JOYSTICK_BUTTON_UP:
            input.submit({InputSource::joystick, event.jbutton.button,
                          event.jbutton.which},
                         event.jbutton.down ? 1.0f : 0.0f);
            break;
        case SDL_EVENT_JOYSTICK_AXIS_MOTION:
            input.submit({InputSource::joystick, event.jaxis.axis,
                          event.jaxis.which, true},
                         normalizeAxis(event.jaxis.value));
            break;
        case SDL_EVENT_JOYSTICK_HAT_MOTION:
            for (unsigned int mask :
                 {SDL_HAT_UP, SDL_HAT_RIGHT, SDL_HAT_DOWN, SDL_HAT_LEFT})
                input.submit({InputSource::joystickHat,
                              static_cast<int>(event.jhat.hat * 256U + mask),
                              event.jhat.which},
                             (event.jhat.value & mask) ? 1.0f : 0.0f);
            break;
        case SDL_EVENT_WINDOW_FOCUS_LOST:
            input.releaseAll();
            break;
        default:
            break;
        }
    }

} // namespace axiom
