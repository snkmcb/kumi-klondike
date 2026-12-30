// Adapted from animu-sphere/kumihimo examples/game-ui/window/main.cpp
// (Apache-2.0). Modified for Klondike input, static sprite atlas, HUD, timing
// and GPU capture.
#pragma once
#include "presentation/table.hpp"
#include <vulkan/vulkan.h>
#include <filesystem>
namespace app {
void vk(VkResult result, const char* operation);
std::vector<std::uint32_t> shader(const std::filesystem::path& path);
struct FeltPipeline {
    VkPipelineLayout layout = VK_NULL_HANDLE;
    VkPipeline pipeline = VK_NULL_HANDLE;

    void create(VkDevice device, VkRenderPass pass);
    void record(VkCommandBuffer commands, VkExtent2D extent, kumihimo::Color color) const;
    void destroy(VkDevice device);
};
}
