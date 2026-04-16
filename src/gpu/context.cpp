#include "gpu/context.h"
#include "quill/Backend.h"
#include "quill/Frontend.h"
#include "quill/LogMacros.h"
#include "quill/Logger.h"
#include "quill/sinks/ConsoleSink.h"
#include <string>
#include <vulkan/vulkan_core.h>

#define VMA_IMPLEMENTATION
#include "vk_mem_alloc.h"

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
    return VK_FALSE;
}

GPU::Context::Context() {

    quill::ConsoleSinkConfig csc;
    csc.set_colour_mode(quill::ConsoleSinkConfig::ColourMode::Always);
    csc.set_stream("stderr");
    auto console_sink = quill::Frontend::create_or_get_sink<quill::ConsoleSink>("sink_id_1", csc);
    _vulkan_logger =
        quill::Frontend::create_or_get_logger("Vulkan Layers/Instance", std::move(console_sink));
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
    for(auto surface : _surfaces) {
        SDL_Vulkan_DestroySurface(_instance, surface, nullptr);
    }
    _allocator.reset();
    _device.reset();
    LOG_TRACE_L3(_vulkan_logger, "Destructor: ~Context()");
    _vulkan_logger->flush_log();
    for (auto logger : quill::Frontend::get_all_loggers()) {
        logger->flush_log();
    }
    vkDestroyDebugUtilsMessengerEXT(_instance, _debug_messenger, nullptr);
    vkDestroyInstance(_instance, nullptr);
}

void GPU::Context::create_device() {
    _device = std::make_unique<GPU::Device>(_instance);
    _allocator = std::make_unique<GPU::Allocator>(*_device);
}

void GPU::Context::create_vulkan_surface_window(SDL_Window* window) {
    VkSurfaceKHR surface;
    LOG_TRACE_L3(quill::Frontend::get_logger("root"), "window = {}", (void*)window);
    quill::Frontend::get_logger("root")->flush_log();
    SDL_Vulkan_CreateSurface(window, _instance, nullptr, &surface) | csdl();
    _surfaces.emplace_back(surface);
}

GPU::Device::Device(VkInstance instance) : _instance(instance) {
    quill::ConsoleSinkConfig csc;
    csc.set_colour_mode(quill::ConsoleSinkConfig::ColourMode::Always);
    csc.set_stream("stderr");
    auto console_sink = quill::Frontend::create_or_get_sink<quill::ConsoleSink>("sink_id_1", csc);
    _vulkan_logger =
        quill::Frontend::create_or_get_logger("Vulkan Device", std::move(console_sink));
    _vulkan_logger->set_log_level(quill::LogLevel::TraceL3);

    // Physical Device
    u32 device_count{0};
    vkEnumeratePhysicalDevices(_instance, &device_count, nullptr) | cvk(false);
    _physical_devices.resize(device_count, VK_NULL_HANDLE);
    vkEnumeratePhysicalDevices(_instance, &device_count, _physical_devices.data()) | cvk(false);
    // TODO: query end check devices and select the correct one based on something
    // or take the device number from the command line as done in:
    // https://www.howtovulkan.com/#device-selection
    _physical_device_index = 0;
    VkPhysicalDeviceProperties2 device_properties = {
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2};
    vkGetPhysicalDeviceProperties2(_physical_devices[_physical_device_index], &device_properties);
    LOG_INFO(_vulkan_logger,
             "Selecting Vulkan Physical Device: {}; API version: {}",
             device_properties.properties.deviceName,
             device_properties.properties.apiVersion);
    // TODO: print available device and properties just for curiosity (LOG_TRACE_L1 or LOG_DEBUG
    // maybe)

    // Queue Family
    u32 queue_family_count{0};
    vkGetPhysicalDeviceQueueFamilyProperties(
        _physical_devices[_physical_device_index], &queue_family_count, nullptr);
    std::vector<VkQueueFamilyProperties> queue_families{queue_family_count};
    vkGetPhysicalDeviceQueueFamilyProperties(
        _physical_devices[_physical_device_index], &queue_family_count, queue_families.data());
    _queue_family_index = 0;
    for (usize i = 0; i < queue_family_count; i++) {
        if (queue_families[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) {
            _queue_family_index = i;
            break;
        }
    }
    if ((queue_families[_queue_family_index].queueFlags & VK_QUEUE_GRAPHICS_BIT) == 0) {
        LOG_CRITICAL(_vulkan_logger,
                     "NO Vulkan queue was found with VK_QUEUE_GRAPHICS_BIT was found");
        throw std::runtime_error("No suitable vulkan queue found");
    }
    bool presentation_support = SDL_Vulkan_GetPresentationSupport(
        _instance, _physical_devices[_physical_device_index], _queue_family_index);
    if (!presentation_support) {
        LOG_CRITICAL(_vulkan_logger, "The selected vulkan queue does not support presentation");
        throw std::runtime_error("Selected vulkan graphics queue does not support presentation");
    }

    // Logica Device
    const float queue_priorities{1.0f};
    VkDeviceQueueCreateInfo queue_info{.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
                                       .queueFamilyIndex = _queue_family_index,
                                       .queueCount = 1,
                                       .pQueuePriorities = &queue_priorities};

    const std::vector<char const *> device_extensions{VK_KHR_SWAPCHAIN_EXTENSION_NAME};
    VkPhysicalDeviceVulkan12Features enabled_vk_12_features{
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES,
        .descriptorIndexing = true,
        .shaderSampledImageArrayNonUniformIndexing = true,
        .descriptorBindingVariableDescriptorCount = true,
        .runtimeDescriptorArray = true,
        .bufferDeviceAddress = true};
    VkPhysicalDeviceVulkan13Features enabled_vk_13_features{
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES,
        .pNext = &enabled_vk_12_features,
        .synchronization2 = true,
        .dynamicRendering = true,
    };
    VkPhysicalDeviceFeatures enabled_vk_10_features{
        .samplerAnisotropy = VK_TRUE,
    };

    VkDeviceCreateInfo device_info{.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
                                   .pNext = &enabled_vk_13_features,
                                   .queueCreateInfoCount = 1,
                                   .pQueueCreateInfos = &queue_info,
                                   .enabledExtensionCount =
                                       static_cast<u32>(device_extensions.size()),
                                   .ppEnabledExtensionNames = device_extensions.data(),
                                   .pEnabledFeatures = &enabled_vk_10_features};
    vkCreateDevice(_physical_devices[_physical_device_index], &device_info, nullptr, &_device) |
        cvk(false);

    // Set queue handle
    vkGetDeviceQueue(_device, _queue_family_index, 0, &_queue);
}

GPU::Device::~Device() {
    LOG_TRACE_L3(_vulkan_logger, "Destructor: ~Device()");
    vkDestroyDevice(_device, nullptr);
}

VkQueue GPU::Device::get_queue() { return _queue; }

GPU::Allocator::Allocator(GPU::Device &device) {
    VmaVulkanFunctions vk_functions{.vkGetInstanceProcAddr = vkGetInstanceProcAddr,
                                    .vkGetDeviceProcAddr = vkGetDeviceProcAddr,
                                    .vkCreateImage = vkCreateImage};
    VmaAllocatorCreateInfo allocator_info{.flags = VMA_ALLOCATOR_CREATE_BUFFER_DEVICE_ADDRESS_BIT,
                                          .physicalDevice = device.get_physical_device(),
                                          .device = device.get_device(),
                                          .pVulkanFunctions = &vk_functions,
                                          .instance = device.get_instance(),
                                          .vulkanApiVersion = VK_API_VERSION_1_3};
    vmaCreateAllocator(&allocator_info, &_allocator);
}
GPU::Allocator::~Allocator() {
    LOG_TRACE_L3(quill::Frontend::get_logger("Vulkan Layers/Instance"), "Destructor: ~Allocator()");
    vmaDestroyAllocator(_allocator);
}