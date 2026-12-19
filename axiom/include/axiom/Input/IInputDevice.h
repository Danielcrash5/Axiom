/**
 * @file IInputDevice.h
 * @brief Interfaces for input devices and their optional capabilities.
 */
#pragma once

#include "InputTypes.h"

#include <chrono>
#include <cstdint>
#include <string>

namespace axiom {

    /** @brief Controls vibration on a device that supports it. */
    class IRumbleDevice {
      public:
        IRumbleDevice() = default;
        virtual ~IRumbleDevice() = default;
        IRumbleDevice(const IRumbleDevice &) = delete;
        IRumbleDevice &operator=(const IRumbleDevice &) = delete;
        IRumbleDevice(IRumbleDevice &&) = delete;
        IRumbleDevice &operator=(IRumbleDevice &&) = delete;
        /**
         * @brief Set motor strengths in [0, 1].
         * @param low Low-frequency motor strength.
         * @param high High-frequency motor strength.
         * @param duration Playback duration.
         * @return Whether the backend accepted the request.
         */
        virtual bool rumble(float low, float high,
                            std::chrono::milliseconds duration) = 0;
        /**
         * @brief Set trigger motor strengths when supported.
         * @param left Left trigger strength in [0, 1].
         * @param right Right trigger strength in [0, 1].
         * @param duration Playback duration.
         * @return Whether the backend accepted the request.
         */
        virtual bool rumbleTriggers(float left, float right,
                                    std::chrono::milliseconds duration) = 0;
        [[nodiscard]] virtual bool supportsTriggerRumble() const = 0;
    };

    /** @brief Controls an adjustable device light. */
    class ILedDevice {
      public:
        ILedDevice() = default;
        virtual ~ILedDevice() = default;
        ILedDevice(const ILedDevice &) = delete;
        ILedDevice &operator=(const ILedDevice &) = delete;
        ILedDevice(ILedDevice &&) = delete;
        ILedDevice &operator=(ILedDevice &&) = delete;
        /**
         * @brief Set the light color using 8-bit RGB channels.
         * @param red Red intensity.
         * @param green Green intensity.
         * @param blue Blue intensity.
         * @return Whether the backend accepted the request.
         */
        virtual bool setLedColor(uint8_t red, uint8_t green, uint8_t blue) = 0;
        [[nodiscard]] virtual bool supportsRgb() const = 0;
    };

    /** @brief Exposes a controller's touch surfaces. */
    class ITouchInput {
      public:
        ITouchInput() = default;
        virtual ~ITouchInput() = default;
        ITouchInput(const ITouchInput &) = delete;
        ITouchInput &operator=(const ITouchInput &) = delete;
        ITouchInput(ITouchInput &&) = delete;
        ITouchInput &operator=(ITouchInput &&) = delete;
        [[nodiscard]] virtual int getTouchpadCount() const = 0;
        [[nodiscard]] virtual int getFingerCount(int pad) const = 0;
        /**
         * @brief Read a controller touchpad finger slot.
         * @param pad Touchpad index.
         * @param finger Finger slot index.
         * @param down Receives the contact state.
         * @param x Receives the normalized horizontal position.
         * @param y Receives the normalized vertical position.
         * @param pressure Receives the reported pressure.
         * @return Whether the slot was available.
         */
        virtual bool getFinger(int pad, int finger, bool &down, float &x,
                               float &y, float &pressure) const = 0;
    };

    /** @brief Supported motion sensor kinds. */
    enum class MotionSensor : uint8_t { accelerometer, gyroscope };

    /** @brief Exposes motion sensors on a device. */
    class IMotionSensor {
      public:
        IMotionSensor() = default;
        virtual ~IMotionSensor() = default;
        IMotionSensor(const IMotionSensor &) = delete;
        IMotionSensor &operator=(const IMotionSensor &) = delete;
        IMotionSensor(IMotionSensor &&) = delete;
        IMotionSensor &operator=(IMotionSensor &&) = delete;
        [[nodiscard]] virtual bool hasSensor(MotionSensor sensor) const = 0;
        /** @brief Enable or disable sensor updates. */
        virtual bool setSensorEnabled(MotionSensor sensor, bool enabled) = 0;
        /** @brief Read three sensor components in SDL's documented units. */
        virtual bool getSensorData(MotionSensor sensor,
                                   glm::vec3 &value) const = 0;
    };

    /** @brief Opaque device-specific force feedback effect parameters are
     * backend dependent. */
    struct ForceFeedbackEffect {
        float strength = 0.0f;
        std::chrono::milliseconds duration{0};
    };

    /** @brief Plays supported force feedback effects. */
    class IForceFeedbackDevice {
      public:
        IForceFeedbackDevice() = default;
        virtual ~IForceFeedbackDevice() = default;
        IForceFeedbackDevice(const IForceFeedbackDevice &) = delete;
        IForceFeedbackDevice &operator=(const IForceFeedbackDevice &) = delete;
        IForceFeedbackDevice(IForceFeedbackDevice &&) = delete;
        IForceFeedbackDevice &operator=(IForceFeedbackDevice &&) = delete;
        /** @brief Play a constant force if supported by the device. */
        virtual bool playConstantForce(const ForceFeedbackEffect &effect) = 0;
        virtual void stopForceFeedback() = 0;
    };

    /** @brief Controls adaptive trigger resistance through a device-specific
     * backend. */
    class IAdaptiveTriggerDevice {
      public:
        IAdaptiveTriggerDevice() = default;
        virtual ~IAdaptiveTriggerDevice() = default;
        IAdaptiveTriggerDevice(const IAdaptiveTriggerDevice &) = delete;
        IAdaptiveTriggerDevice &
        operator=(const IAdaptiveTriggerDevice &) = delete;
        IAdaptiveTriggerDevice(IAdaptiveTriggerDevice &&) = delete;
        IAdaptiveTriggerDevice &operator=(IAdaptiveTriggerDevice &&) = delete;
        /** @brief Set resistance and start position in [0, 1] for one trigger.
         */
        virtual bool setTriggerResistance(bool left, float start,
                                          float resistance) = 0;
    };

    /** @brief Base interface for a connected physical input device. */
    class IInputDevice {
      public:
        IInputDevice() = default;
        virtual ~IInputDevice() = default;
        IInputDevice(const IInputDevice &) = delete;
        IInputDevice &operator=(const IInputDevice &) = delete;
        IInputDevice(IInputDevice &&) = delete;
        IInputDevice &operator=(IInputDevice &&) = delete;
        [[nodiscard]] virtual uint32_t getId() const = 0;
        [[nodiscard]] virtual InputSource getSource() const = 0;
        [[nodiscard]] virtual std::string getName() const = 0;
        /** @brief Return an optional capability, or nullptr when unsupported.
         */
        [[nodiscard]] virtual IRumbleDevice *getRumbleDevice() {
            return nullptr;
        }
        [[nodiscard]] virtual ILedDevice *getLedDevice() { return nullptr; }
        [[nodiscard]] virtual ITouchInput *getTouchInput() { return nullptr; }
        [[nodiscard]] virtual IMotionSensor *getMotionSensor() {
            return nullptr;
        }
        [[nodiscard]] virtual IForceFeedbackDevice *getForceFeedbackDevice() {
            return nullptr;
        }
        [[nodiscard]] virtual IAdaptiveTriggerDevice *
        getAdaptiveTriggerDevice() {
            return nullptr;
        }
    };

} // namespace axiom
