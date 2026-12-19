/**
 * @file SDLInputBackend.h
 * @brief Adapts SDL input events and device capabilities to InputSystem.
 */
#pragma once

#include <memory>

union SDL_Event;
struct SDL_Window;

namespace axiom {

    class InputSystem;

    /** @brief Owns SDL device handles for an input system. */
    class SDLInputBackend {
      public:
        explicit SDLInputBackend(InputSystem &input);
        ~SDLInputBackend();
        SDLInputBackend(const SDLInputBackend &) = delete;
        SDLInputBackend &operator=(const SDLInputBackend &) = delete;
        SDLInputBackend(SDLInputBackend &&) = delete;
        SDLInputBackend &operator=(SDLInputBackend &&) = delete;
        /** @brief Discover devices after SDL has been initialized. */
        void init(SDL_Window *window);
        /** @brief Release handles before SDL shuts down. */
        void shutdown();
        /** @brief Observe every native event, including events captured by the
         * UI. */
        void processEvent(const SDL_Event &event);

      private:
        struct Impl;
        std::unique_ptr<Impl> m_impl;
    };

} // namespace axiom
