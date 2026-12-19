/**
 * @file InputSystemTests.cpp
 * @brief Tests input routing without physical devices.
 */
#include "axiom/Input/InputSystem.h"
#include "axiom/Input/KeyCodes.h"
#include "axiom/events/EventBus.h"

#include <gtest/gtest.h>

#include <memory>
#include <vector>

namespace {

    using namespace axiom;

    constexpr int jumpKey = SDL_SCANCODE_SPACE;

    void configure(InputSystem &input) {
        auto context = std::make_shared<InputContext>("game");
        context->getActionMap().bindButton("Jump",
                                           {InputSource::keyboard, jumpKey});
        context->getActionMap().bindAxis("Scroll",
                                         {{InputSource::mouse, 3, 0, true}});
        context->getActionMap().bindAxis(
            "MoveX", {{InputSource::keyboard, SDL_SCANCODE_D}});
        context->getActionMap().bindAxis(
            "MoveX", {{InputSource::keyboard, SDL_SCANCODE_A}, -1.0f});
        context->getActionMap().bindAxis2D("Move", "MoveX", "MoveY");
        input.registerContext(context);
        ASSERT_TRUE(input.pushContext("game"));
        input.update();
    }

    TEST(InputSystem, ShortPressPreservesBothEdgesAndPublishesEvents) {
        EventBus bus;
        InputSystem input;
        input.setEventBus(&bus);
        configure(input);
        std::vector<std::string> events;
        bus.subscribe<ActionPressedEvent>([&](ActionPressedEvent &event) {
            events.push_back("+" + event.action);
            return false;
        });
        bus.subscribe<ActionReleasedEvent>([&](ActionReleasedEvent &event) {
            events.push_back("-" + event.action);
            return false;
        });
        input.submit({InputSource::keyboard, jumpKey}, 1.0f);
        input.submit({InputSource::keyboard, jumpKey}, 0.0f);
        input.update();
        EXPECT_FALSE(input.isActionPressed("Jump"));
        EXPECT_TRUE(input.wasActionPressed("Jump"));
        EXPECT_TRUE(input.wasActionReleased("Jump"));
        EXPECT_EQ(events, (std::vector<std::string>{"+Jump", "-Jump"}));
        input.update();
        EXPECT_FALSE(input.wasActionPressed("Jump"));
        EXPECT_FALSE(input.wasActionReleased("Jump"));
    }

    TEST(InputSystem, UiCaptureBlocksHeldKeysUntilReleased) {
        InputSystem input;
        configure(input);
        input.submit({InputSource::keyboard, jumpKey}, 1.0f);
        input.update();
        ASSERT_TRUE(input.isActionPressed("Jump"));
        input.setCapture({true, false, false, false});
        input.update();
        EXPECT_FALSE(input.isActionPressed("Jump"));
        EXPECT_TRUE(input.wasActionReleased("Jump"));
        input.setCapture({});
        input.update();
        EXPECT_FALSE(input.isActionPressed("Jump"));
        input.submit({InputSource::keyboard, jumpKey}, 0.0f);
        input.submit({InputSource::keyboard, jumpKey}, 1.0f);
        input.update();
        EXPECT_TRUE(input.wasActionPressed("Jump"));
    }

    TEST(InputSystem, UiCaptureSuppressesPointerAndText) {
        EventBus bus;
        InputSystem input;
        input.setEventBus(&bus);
        configure(input);
        int texts = 0;
        bus.subscribe<TextInputEvent>([&](TextInputEvent &) {
            ++texts;
            return false;
        });
        input.setCapture({true, true, true, false});
        input.addMouseScroll({0.0f, 4.0f});
        input.submitText("hello");
        input.update();
        EXPECT_FLOAT_EQ(input.getAxis("Scroll"), 0.0f);
        EXPECT_EQ(texts, 0);
        input.setCapture({});
        input.addMouseScroll({0.0f, 2.0f});
        input.update();
        EXPECT_FLOAT_EQ(input.getAxis("Scroll"), 2.0f);
        input.update();
        EXPECT_FLOAT_EQ(input.getAxis("Scroll"), 0.0f);
    }

    TEST(InputSystem, TouchCaptureCancelsActiveContacts) {
        EventBus bus;
        InputSystem input;
        input.setEventBus(&bus);
        int canceled = 0;
        bus.subscribe<TouchCanceledEvent>([&](TouchCanceledEvent &) {
            ++canceled;
            return false;
        });
        TouchContact contact{12, 34, {0.5f, 0.5f}, {}, 0.8f};
        input.submitTouch(contact, TouchPhase::started);
        input.update();
        ASSERT_EQ(input.getTouchContacts().size(), 1u);
        input.setCapture({false, false, true, false});
        input.update();
        EXPECT_TRUE(input.getTouchContacts().empty());
        EXPECT_EQ(canceled, 1);
        input.setCapture({});
        input.submitTouch(contact, TouchPhase::moved);
        input.update();
        EXPECT_TRUE(input.getTouchContacts().empty());
    }

    TEST(InputSystem, DisconnectReleasesJoystickHats) {
        InputSystem input;
        auto context = std::make_shared<InputContext>("flight");
        context->getActionMap().bindButton("HatUp",
                                           {InputSource::joystickHat, 1, 42});
        input.registerContext(context);
        ASSERT_TRUE(input.pushContext("flight"));
        input.submit({InputSource::joystickHat, 1, 42}, 1.0f);
        input.update();
        ASSERT_TRUE(input.isActionPressed("HatUp"));
        input.releaseDevice(InputSource::joystick, 42);
        input.update();
        EXPECT_FALSE(input.isActionPressed("HatUp"));
        EXPECT_TRUE(input.wasActionReleased("HatUp"));
    }

    TEST(InputSystem, AxesAndContextStack) {
        InputSystem input;
        configure(input);
        input.submit({InputSource::keyboard, SDL_SCANCODE_D}, 1.0f);
        input.update();
        EXPECT_FLOAT_EQ(input.getAxis2D("Move").x, 1.0f);
        auto menu = std::make_shared<InputContext>("menu");
        input.registerContext(menu);
        ASSERT_TRUE(input.pushContext("menu"));
        input.update();
        EXPECT_FLOAT_EQ(input.getAxis("MoveX"), 0.0f);
        input.popContext();
        input.update();
        EXPECT_FLOAT_EQ(input.getAxis("MoveX"), 1.0f);
        input.releaseAll();
        input.update();
        EXPECT_FLOAT_EQ(input.getAxis("MoveX"), 0.0f);
    }

} // namespace
