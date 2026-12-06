#pragma once

#include <vulkan/vulkan.h>

namespace swish {

using vk_instance = VkInstance;
using vk_surface_khr = VkSurfaceKHR;
using vk_device = VkDevice;
using vk_queue = VkQueue;
inline constexpr auto vk_null_handle = VK_NULL_HANDLE;
} // namespace swish