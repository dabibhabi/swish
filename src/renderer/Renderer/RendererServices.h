#pragma once

#include <vulkan/vulkan.h>

typedef struct VmaAllocator_T* VmaAllocator;  // forward-declared (see Device.h)

namespace swish {

struct RendererServices {
    VkDevice         device          = VK_NULL_HANDLE;
    VkPhysicalDevice physicalDevice  = VK_NULL_HANDLE;
    VkCommandPool    commandPool     = VK_NULL_HANDLE;
    VkQueue          graphicsQueue   = VK_NULL_HANDLE;
    VkExtent2D       swapchainExtent = {0, 0};
    VmaAllocator     allocator       = nullptr;

    bool dynamicRendering = false;
    bool synchronization2 = false;

    VkPipelineCache pipelineCache = VK_NULL_HANDLE;
};

}  // namespace swish
