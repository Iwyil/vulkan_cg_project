#include "gpu/context.h"
#include "quill/Backend.h"
#include "quill/Frontend.h"
#include "quill/LogMacros.h"
#include "quill/Logger.h"
#include "quill/sinks/ConsoleSink.h"
#include <string>
#include <vulkan/vulkan_core.h>

PFN_vkDebugUtilsMessengerCallbackEXT debug;
static VkBool32 debug_message_callback(VkDebugUtilsMessageSeverityFlagBitsEXT message_severity,
                                       VkDebugUtilsMessageTypeFlagsEXT message_types,
                                       const VkDebugUtilsMessengerCallbackDataEXT *callback_data,
                                       void *user_data) {
    quill::Logger *logger = static_cast<quill::Logger *>(user_data);
    std::string type = [message_types] {
        if (message_types & VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT)
            return "General";
        if (message_types & VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT)
            return "Performance";
        if (message_types & VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT)
            return "Validation";
        if (message_types & VK_DEBUG_UTILS_MESSAGE_TYPE_DEVICE_ADDRESS_BINDING_BIT_EXT)
            return "Device Address Binding";
        return "VALIDATION LAYER MESSAGE TYPE BUG";
    }();
    if (message_severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT) {
        LOG_DEBUG(logger, "Vulkan layer - type: {}; msg: {}", type, callback_data->pMessage);
    } else if (message_severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT) {
        LOG_INFO(logger, "Vulkan layer - type: {}; msg: {}", type, callback_data->pMessage);
    } else if (message_severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT) {
        LOG_WARNING(logger, "Vulkan layer - type: {}; msg: {}", type, callback_data->pMessage);
    } else if (message_severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT) {
        LOG_ERROR(logger, "Vulkan layer - type: {}; msg: {}", type, callback_data->pMessage);
    } else {
        LOG_ERROR(logger, "Received UNKNOWN SEVERITY Vulkan debug message - BUG!");
    }
}

GPU::Context::Context() {

    quill::ConsoleSinkConfig csc;
    csc.set_colour_mode(quill::ConsoleSinkConfig::ColourMode::Always);
    csc.set_stream("stderr");
    auto console_sink = quill::Frontend::create_or_get_sink<quill::ConsoleSink>("sink_id_1", csc);
    _vulkan_logger =
        quill::Frontend::create_or_get_logger("Vulkan Layers", std::move(console_sink));
    _vulkan_logger->set_log_level(quill::LogLevel::TraceL3);

    VkApplicationInfo app_info{.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
                               .pNext = NULL,
                               .pApplicationName = "VVULKAN",
                               .applicationVersion = 0,
                               .apiVersion = VK_API_VERSION_1_3};
    u32 instance_extension_count{0};
    char const *const *instance_enxtensions_raw{
        SDL_Vulkan_GetInstanceExtensions(&instance_extension_count)};

    std::vector<char const *> instance_extensions(
        instance_enxtensions_raw, instance_enxtensions_raw + instance_extension_count);
    instance_extensions.emplace_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);

    std::vector<char const *> instance_layers{"VK_LAYER_KHRONOS_validation"};

#if 0 // Let Vulkan figure out if some extension/layer is not present/available - let's not add
      // useless code now
    PFN_vkEnumerateInstanceExtensionProperties vkEnumerateInstanceExtensionProperties =
        (PFN_vkEnumerateInstanceExtensionProperties)vkGetInstanceProcAddr(
            nullptr, "vkEnumerateInstanceExtensionProperties");
    if (vkEnumerateInstanceExtensionProperties == nullptr) {
        LOG_ERROR(quill::Frontend::get_logger("root"),
                  "Vulkan: Missing vkEnumerateInstanceExtensionProperties proc "
                  "address! Invalid loader?!\n");
        throw std::runtime_error("Error creating vulkan context");
    }
#endif

    VkInstanceCreateInfo instance_info{
        .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
        .pApplicationInfo = &app_info,
        .enabledLayerCount = static_cast<u32>(instance_layers.size()),
        .ppEnabledLayerNames = instance_layers.data(),
        .enabledExtensionCount = static_cast<u32>(instance_extensions.size()),
        .ppEnabledExtensionNames = instance_extensions.data(),
    };
    vkCreateInstance(&instance_info, NULL, &_instance) | cvk("Create VK instance", false);
    volkLoadInstance(_instance);

    VkDebugUtilsMessengerCreateInfoEXT debug_info{
        .sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT,
        .messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT |
                           VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT |
                           VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
                           VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT,
        .messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT |
                       VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT |
                       VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
                       VK_DEBUG_UTILS_MESSAGE_TYPE_DEVICE_ADDRESS_BINDING_BIT_EXT,
        .pfnUserCallback = debug_message_callback,
        .pUserData = _vulkan_logger};
    vkCreateDebugUtilsMessengerEXT(_instance, &debug_info, nullptr, &_debug_messenger);
}

GPU::Context::~Context() {
    vkDestroyDebugUtilsMessengerEXT(_instance, _debug_messenger, nullptr);
    vkDestroyInstance(_instance, NULL);
}
