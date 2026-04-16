#pragma once
#define VK_NO_PROTOTYPES
#include "defs.h"
#include "utils/error_utils.h"
#include "vk_mem_alloc.h"
#include "volk.h"
#include <SDL3/SDL_vulkan.h>
#include <memory>
#include <stdexcept>
#include <vulkan/vulkan.h>

namespace GPU {
class Device;
class Allocator;
class Context {
  public:
    Context();
    ~Context();
    VkInstance get_instance() const {return _instance;}
    void create_vulkan_surface_window(SDL_Window *window);

  public:
    void create_device();

  private:
    quill::Logger *_vulkan_logger;
    VkInstance _instance;
    VkDebugUtilsMessengerEXT _debug_messenger;
    std::unique_ptr<Device> _device;
    std::unique_ptr<Allocator> _allocator;
    std::vector<VkSurfaceKHR> _surfaces;
};

class Device {
  public:
    Device(VkInstance instance);
    ~Device();
    VkQueue get_queue(/* u32 queue_index */);
    VkPhysicalDevice get_physical_device() const {
        return _physical_devices[_physical_device_index];
    }
    VkDevice get_device() const { return _device; }
    VkInstance get_instance() const { return _instance; }

  private:
    quill::Logger *_vulkan_logger;
    VkInstance _instance;
    VkDevice _device;

    std::vector<VkPhysicalDevice> _physical_devices;
    u32 _physical_device_index;
    u32 _queue_family_index;
    VkQueue _queue;
};

class Allocator {
  public:
    Allocator(Device &device);
    ~Allocator();
    VmaAllocator _allocator;
};
} // namespace GPU