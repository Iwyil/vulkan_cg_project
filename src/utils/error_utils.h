#pragma once
#include <cstddef>
#include <stdexcept>
#include <string>
#include <vulkan/vulkan.h>
#include <vulkan/vk_enum_string_helper.h>
#include "quill/Frontend.h"
#include "quill/LogMacros.h"

class ErrorHandlerVulkan {
    public:
    void set_logger(std::string logger_name) {
        logger = quill::Frontend::get_logger(logger_name);
    }

    void handler(VkResult error) const {
        if(error_message.empty()) {
        LOG_ERROR(logger, "Vulkan error: VkResult code: {} - {}", static_cast<int>(error), string_VkResult(error));
        } else {
            LOG_ERROR(logger, "Vulkan error: {}; VkResult code: {} - {}", error_message, static_cast<int>(error), string_VkResult(error));
        }
        if(!continue_on_error) {
            throw std::runtime_error("Vulkan error");
        }
    }

    ErrorHandlerVulkan& operator()(std::string message="", bool continue_on_error=true){
        this->continue_on_error = continue_on_error;
        this->error_message = message;
        return *this;
    }

    private:
        quill::Logger *logger=nullptr;
        std::string error_message;
        bool continue_on_error = true;
};

extern ErrorHandlerVulkan chkVk;

inline VkResult operator|(const VkResult result, const ErrorHandlerVulkan &handler){
    if(result != VK_SUCCESS)
        handler.handler(result);
    return result;
}