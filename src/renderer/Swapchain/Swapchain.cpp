#include "Swapchain.h"

#include "renderer/Pipeline/Device/Device.h"
#include "utils/vulkan/Check.h"

#include <algorithm>
#include <iostream>
#include <limits>

// Implemented swapchain creation, fetching images, formatting images views,
// and handling cleanup gracefully.

namespace swish {

void Swapchain::init(Device& device, VkSurfaceKHR surface, uint32_t width, uint32_t height) { // a pool of images the renders the scene
    /**
     * @brief 
     * @def Pool : A pool is a collection of images that are used to render the scene.
     * @def Image : An image is a 2D array of pixels.
     * @def VMA : vk mem allocator, manages memory for the images.
     */
    auto swapChainSupport = device.querySwapChainSupport(device.getPhysicalDevice(), surface);
    auto surfaceFormat    = chooseSwapSurfaceFormat(swapChainSupport.formats);
    auto presentMode      = chooseSwapPresentMode(swapChainSupport.presentModes);
    auto extent           = chooseSwapExtent(swapChainSupport.capabilities, width, height);

    std::cerr << "Swapchain: format=" << surfaceFormat.format << " colorSpace=" << surfaceFormat.colorSpace
              << " presentMode=" << presentMode << " extent=" << extent.width << "x" << extent.height << '\n';

    uint32_t imageCount = swapChainSupport.capabilities.minImageCount + 1;
    if (swapChainSupport.capabilities.maxImageCount > 0 && imageCount > swapChainSupport.capabilities.maxImageCount) {
        imageCount = swapChainSupport.capabilities.maxImageCount;
    }

    VkSwapchainCreateInfoKHR createInfo{};
    createInfo.sType            = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
    createInfo.surface          = surface;
    createInfo.minImageCount    = imageCount;
    createInfo.imageFormat      = surfaceFormat.format;
    createInfo.imageColorSpace  = surfaceFormat.colorSpace;
    createInfo.imageExtent      = extent;
    createInfo.imageArrayLayers = 1;
    createInfo.imageUsage       = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
#ifdef SWISH_DEBUG_UI
    // Frame capture (FrameCapture) copies the presented image out; debug builds only, release usage is unchanged.
    m_transferSrc = (swapChainSupport.capabilities.supportedUsageFlags & VK_IMAGE_USAGE_TRANSFER_SRC_BIT) != 0;
    if (m_transferSrc) createInfo.imageUsage |= VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
#endif

    QueueFamilyIndices indices              = device.findQueueFamilies(device.getPhysicalDevice(), surface);
    uint32_t           queueFamilyIndices[] = {indices.graphicsFamily.value(), indices.presentFamily.value()};

    if (indices.graphicsFamily != indices.presentFamily) {
        createInfo.imageSharingMode      = VK_SHARING_MODE_CONCURRENT;
        createInfo.queueFamilyIndexCount = 2;
        createInfo.pQueueFamilyIndices   = queueFamilyIndices;
    } else {
        createInfo.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    }

    createInfo.preTransform   = swapChainSupport.capabilities.currentTransform;
    createInfo.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    createInfo.presentMode    = presentMode;
    createInfo.clipped        = VK_TRUE;
    createInfo.oldSwapchain   = VK_NULL_HANDLE;

    VK_CHECK(vkCreateSwapchainKHR(device.getDevice(), &createInfo, nullptr, &m_swapchain));

    vkGetSwapchainImagesKHR(device.getDevice(), m_swapchain, &imageCount, nullptr);
    m_images.resize(imageCount);
    vkGetSwapchainImagesKHR(device.getDevice(), m_swapchain, &imageCount, m_images.data());

    m_imageFormat = surfaceFormat.format;
    m_extent      = extent;

    m_imageViews.resize(m_images.size());
    for (size_t i = 0; i < m_images.size(); i++) {
        VkImageViewCreateInfo viewInfo{};
        viewInfo.sType                           = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
        viewInfo.image                           = m_images[i];
        viewInfo.viewType                        = VK_IMAGE_VIEW_TYPE_2D;
        viewInfo.format                          = m_imageFormat;
        viewInfo.subresourceRange.aspectMask     = VK_IMAGE_ASPECT_COLOR_BIT;
        viewInfo.subresourceRange.baseMipLevel   = 0;
        viewInfo.subresourceRange.levelCount     = 1;
        viewInfo.subresourceRange.baseArrayLayer = 0;
        viewInfo.subresourceRange.layerCount     = 1;

        VK_CHECK(vkCreateImageView(device.getDevice(), &viewInfo, nullptr, &m_imageViews[i]));
    }
}

void Swapchain::cleanup(VkDevice device) {
    for (auto imageView : m_imageViews) { vkDestroyImageView(device, imageView, nullptr); }
    m_imageViews.clear();

    if (m_swapchain != VK_NULL_HANDLE) {
        vkDestroySwapchainKHR(device, m_swapchain, nullptr);
        m_swapchain = VK_NULL_HANDLE;
    }
}

VkSwapchainKHR                  Swapchain::getSwapchain() const { return m_swapchain; }
VkFormat                        Swapchain::getImageFormat() const { return m_imageFormat; }
VkExtent2D                      Swapchain::getExtent() const { return m_extent; }
const std::vector<VkImageView>& Swapchain::getImageViews() const { return m_imageViews; }
uint32_t                        Swapchain::getImageCount() const { return static_cast<uint32_t>(m_images.size()); }

VkSurfaceFormatKHR Swapchain::chooseSwapSurfaceFormat(const std::vector<VkSurfaceFormatKHR>& availableFormats) const {
    // Prefer standard 8-bit sRGB. On Linux (NVIDIA + Wayland/Hyprland) the
    // R16G16B16A16_SFLOAT + EXTENDED_SRGB_LINEAR_EXT path can flip the display into
    // a broken HDR mode and produce a black screen; macOS/MoltenVK often never
    // offers that pair, which is why the same build looked fine there.
    // AgX already outputs linear [0,1] — correct for sRGB swapchains (HW encodes).
    for (const auto& f : availableFormats)
        if (f.format == VK_FORMAT_B8G8R8A8_SRGB && f.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) return f;

    for (const auto& f : availableFormats)
        if (f.format == VK_FORMAT_B8G8R8A8_UNORM && f.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) return f;

    // Optional wide-gamut path — only if nothing standard is available.
    for (const auto& f : availableFormats)
        if (f.format == VK_FORMAT_R16G16B16A16_SFLOAT && f.colorSpace == VK_COLOR_SPACE_EXTENDED_SRGB_LINEAR_EXT)
            return f;

    return availableFormats[0];
}

VkPresentModeKHR Swapchain::chooseSwapPresentMode(
    const std::vector<VkPresentModeKHR>& /*availablePresentModes*/) const {
    // FIFO waits for vblank (vsync). Cap FPS to the display refresh rate instead of
    // uncapped MAILBOX (~hundreds of fps). Spec guarantees FIFO is always available.
    return VK_PRESENT_MODE_FIFO_KHR;
}

VkExtent2D Swapchain::chooseSwapExtent(const VkSurfaceCapabilitiesKHR& capabilities, uint32_t width,
                                       uint32_t height) const {
    if (capabilities.currentExtent.width != std::numeric_limits<uint32_t>::max()) {
        return capabilities.currentExtent;
    } else {
        VkExtent2D actualExtent = {width, height};
        actualExtent.width =
            std::clamp(actualExtent.width, capabilities.minImageExtent.width, capabilities.maxImageExtent.width);
        actualExtent.height =
            std::clamp(actualExtent.height, capabilities.minImageExtent.height, capabilities.maxImageExtent.height);
        return actualExtent;
    }
}

}  // namespace swish
