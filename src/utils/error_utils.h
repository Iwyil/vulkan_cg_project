#pragma once
#include "cpptrace/cpptrace.hpp"
#include "quill/Frontend.h"
#include "quill/LogMacros.h"
#include <SDL3/SDL_error.h>
#include <stacktrace>
#include <stdexcept>
#include <string>
#include <vulkan/vk_enum_string_helper.h>
#include <vulkan/vulkan.h>

class ErrorHandlerVulkan {
  public:
    ErrorHandlerVulkan(std::string& message, bool continue_on_error)
        : error_message{message}, continue_on_error(continue_on_error) {}

    void handler(VkResult error) const {
        quill::Logger *logger = quill::Frontend::get_logger("root");
        if (error_message.empty()) {
            LOG_ERROR(logger,
                      "Vulkan error: VkResult code: {} - {}",
                      static_cast<int>(error),
                      string_VkResult(error));
        } else {
            LOG_ERROR(logger,
                      "Vulkan error: {}; VkResult code: {} - {}",
                      error_message,
                      static_cast<int>(error),
                      string_VkResult(error));
        }
        // LOG_INFO(logger, "{}", std::to_string(std::stacktrace::current()));
        cpptrace::generate_trace().print();
        if (!continue_on_error) {
            throw std::runtime_error("Vulkan error");
        }
    }

  private:
    std::string& error_message;
    bool continue_on_error = true;
};

class ErrorHandlerSDL {
  public:
    ErrorHandlerSDL(std::string& message, bool continue_on_error)
        : error_message{message}, continue_on_error(continue_on_error) {}

    void handler() const {
        quill::Logger *logger = quill::Frontend::get_logger("root");
        if (error_message.empty()) {
            LOG_ERROR(logger, "SDL error: {}", SDL_GetError());
        } else {
            LOG_ERROR(logger, "SDL error: {}; {}", error_message, SDL_GetError());
        }
        // LOG_INFO(logger, "{}", std::to_string(std::stacktrace::current()));
        cpptrace::generate_trace().print();
        if (!continue_on_error) {
            throw std::runtime_error("SDL error");
        }
    }

  private:
    std::string& error_message;
    bool continue_on_error = true;
};

#define ERROR_FUNCTIONS(ErrorClassName, full_fun_name, short_fun_name)                             \
    inline ErrorClassName full_fun_name(std::string error_message, bool continue_on_error) {       \
        return ErrorClassName(error_message, continue_on_error);                                   \
    }                                                                                              \
                                                                                                   \
    inline ErrorClassName short_fun_name(std::string error_message, bool continue_on_error) {      \
        return full_fun_name(error_message, continue_on_error);                                    \
    }                                                                                              \
                                                                                                   \
    inline ErrorClassName short_fun_name(bool continue_on_error) {                                 \
        return short_fun_name("", continue_on_error);                                              \
    }                                                                                              \
                                                                                                   \
    inline ErrorClassName short_fun_name(std::string error_message) {                              \
        return short_fun_name(error_message, true);                                                \
    }                                                                                              \
                                                                                                   \
    inline ErrorClassName short_fun_name() { return short_fun_name("", true); }

ERROR_FUNCTIONS(ErrorHandlerVulkan, chkVk, cvk)
ERROR_FUNCTIONS(ErrorHandlerSDL, chkSDL, csdl)

inline VkResult operator|(const VkResult result, const ErrorHandlerVulkan &handler) {
    if (result != VK_SUCCESS)
        handler.handler(result);
    return result;
}

inline bool operator|(const bool result, const ErrorHandlerSDL &handler) {
    if (!result)
        handler.handler();
    return result;
}