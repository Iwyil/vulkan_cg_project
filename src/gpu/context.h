#pragma once
#define VK_NO_PROTOTYPES
#include "defs.h"
#include "utils/error_utils.h"
#include "volk.h"
#include <SDL3/SDL_vulkan.h>
#include <vulkan/vulkan.h>
#include <stdexcept>

namespace GPU {
class Context {
  public:
    Context();
    ~Context();

  private:
    VkInstance _instance;
    VkDebugUtilsMessengerEXT _debug_messenger;
    quill::Logger *_vulkan_logger;
};

class Device {
  public:
  private:
    VkDevice _device;
};
} // namespace GPU