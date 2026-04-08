#pragma once
#include "defs.h"
#include "fmt/format.h"
#include <stdexcept>
#include <vulkan/vulkan.h>
static void check_vk_result(VkResult err) {
  if (err == VK_SUCCESS)
    return;
  if (err < 0) {
    throw std::runtime_error(
        fmt::format("[vulkan] Error: VkResult = {}", static_cast<int>(err)));
  } else {
    LOG_ERROR(g_logger, "[vulkan] Error: VkResult = {}", err);
  }
}
