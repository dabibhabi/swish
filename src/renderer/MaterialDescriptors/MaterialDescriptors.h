#pragma once

#include "scene/SceneTypes.h"

#include <vulkan/vulkan.h>

#include <string>
#include <unordered_set>
#include <vector>

namespace swish {

class TextureManager;

class MaterialDescriptors {
public:
    void init(VkDevice device);     // initialize the descriptor pool and sets
    void cleanup(VkDevice device);  // cleanup the descriptor pool and sets

    void rebuild(VkDevice device, TextureManager& textures);  // rebuild the descriptor pool and sets

    // Every texture name the material table binds (base + "", "_normal", "_roughness"). The loader uses it to
    // skip files nothing references, so unused images cost no VRAM or startup decode (BP-09).
    [[nodiscard]] static std::unordered_set<std::string> texture_names();

    VkDescriptorSetLayout         get_layout() const { return m_setLayout; }
    [[nodiscard]] VkDescriptorSet get_set(MaterialId mat) const;

private:
    VkDescriptorSetLayout        m_setLayout = VK_NULL_HANDLE;
    VkDescriptorPool             m_pool      = VK_NULL_HANDLE;
    std::vector<VkDescriptorSet> m_sets;
};

}  // namespace swish
