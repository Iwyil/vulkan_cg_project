#pragma once
#include "cpptrace/cpptrace.hpp"
#include <SDL3/SDL_error.h>
#include <stacktrace>
#include <stdexcept>
#include <string>
#include <vulkan/vulkan.h>
#include <vulkan/vk_enum_string_helper.h>
#include "quill/Frontend.h"
#include "quill/LogMacros.h"

class ErrorHandlerVulkan {
    public:
    ErrorHandlerVulkan(std::string message, bool continue_on_error) : error_message{message}, continue_on_error(continue_on_error){
        logger = quill::Frontend::get_logger("root");
    }

    void handler(VkResult error) const {
        if(error_message.empty()) {
        LOG_ERROR(logger, "Vulkan error: VkResult code: {} - {}", static_cast<int>(error), string_VkResult(error));
        } else {
            LOG_ERROR(logger, "Vulkan error: {}; VkResult code: {} - {}", error_message, static_cast<int>(error), string_VkResult(error));
        }
        //LOG_INFO(logger, "{}", std::to_string(std::stacktrace::current()));
        cpptrace::generate_trace().print();
        if(!continue_on_error) {
            throw std::runtime_error("Vulkan error");
        }
    }

    private:
        quill::Logger *logger=nullptr;
        std::string error_message;
        bool continue_on_error = true;
};

inline ErrorHandlerVulkan chkVk(std::string error_message, bool continue_on_error) {
    return ErrorHandlerVulkan(error_message, continue_on_error);
}

inline ErrorHandlerVulkan cvk(std::string error_message, bool continue_on_error) {
    return chkVk(error_message, continue_on_error);
}

inline ErrorHandlerVulkan cvk(bool continue_on_error) {
    return cvk("", continue_on_error);
}

inline ErrorHandlerVulkan cvk(std::string error_message) {
    return cvk(error_message, true);
}

inline ErrorHandlerVulkan cvk() {
    return cvk("", true);
}

inline VkResult operator|(const VkResult result, const ErrorHandlerVulkan &handler){
    if(result != VK_SUCCESS)
        handler.handler(result);
    return result;
}

class ErrorHandlerSDL {
        public:
    ErrorHandlerSDL(std::string message, bool continue_on_error) : error_message{message}, continue_on_error(continue_on_error){
        logger = quill::Frontend::get_logger("root");
    }

    void handler() const {
        if(error_message.empty()) {
        LOG_ERROR(logger, "SDL error: {}", SDL_GetError());
        } else {
            LOG_ERROR(logger, "SDL error: {}; {}", error_message, SDL_GetError());
        }
        //LOG_INFO(logger, "{}", std::to_string(std::stacktrace::current()));
        cpptrace::generate_trace().print();
        if(!continue_on_error) {
            throw std::runtime_error("SDL error");
        }
    }

    private:
        quill::Logger *logger=nullptr;
        std::string error_message;
        bool continue_on_error = true;
};

inline ErrorHandlerSDL chkSDL(std::string error_message, bool continue_on_error) {
    return ErrorHandlerVulkan(error_message, continue_on_error);
}

inline ErrorHandlerSDL csdl(std::string error_message, bool continue_on_error) {
    return chkSDL(error_message, continue_on_error);
}

inline ErrorHandlerSDL csdl(bool continue_on_error) {
    return csdl("", continue_on_error);
}

inline ErrorHandlerSDL csdl(std::string error_message) {
    return csdl(error_message, true);
}

inline ErrorHandlerSDL csdl() {
    return csdl("", true);
}

inline bool operator|(const bool result, const ErrorHandlerSDL &handler){
    if(!result)
        handler.handler();
    return result;
}