#pragma once
#include "defs.h"
#include "gpu/context.h"
#include "utils/error_utils.h"
#include <SDL3/SDL.h>

namespace System {
class Window {
  public:
    Window(std::string title, u32 w, u32 h, SDL_WindowFlags flags) {
        LOG_TRACE_L3(quill::Frontend::get_logger("root"), "Window()");
        _window = SDL_CreateWindow(title.c_str(), w, h, flags);
        if (_window == NULL) {
            false | csdl(false);
        }
        LOG_TRACE_L3(
            quill::Frontend::get_logger("root"), "Window() - _window = {}", (void *)_window);
        quill::Frontend::get_logger("root")->flush_log();
    }

    ~Window() {
        LOG_TRACE_L3(quill::Frontend::get_logger("root"), "~Window()");
        quill::Frontend::get_logger("root")->flush_log();
        SDL_DestroyWindow(_window);
        _window = NULL;
    }

    Window(Window &&w) : _window(std::move(w._window)) {}
    Window(const Window&) = delete;

    SDL_Window *raw_ptr() const { return _window; }

  private:
    SDL_Window *_window;
};
} // namespace System