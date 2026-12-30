// Adapted from animu-sphere/kumihimo examples/game-ui/window/main.cpp
// (Apache-2.0). Modified for Klondike input, static sprite atlas, HUD, timing
// and GPU capture.
#include "felt_pipeline.hpp"
#include "platform/assets.hpp"
using namespace kumihimo;
namespace app {
void FeltPipeline::create(VkDevice device, VkRenderPass pass) {
    const VkPushConstantRange range{VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(Color)};
    VkPipelineLayoutCreateInfo info{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
    info.pushConstantRangeCount = 1;
    info.pPushConstantRanges = &range;
    vk(vkCreatePipelineLayout(device, &info, nullptr, &layout), "create felt layout");

    struct Module {
        VkDevice device;
        VkShaderModule handle = VK_NULL_HANDLE;
        Module(VkDevice device, const char* file) : device(device) {
            const auto words = shader(executableDirectory() / "shaders" / file);
            VkShaderModuleCreateInfo code{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
            code.codeSize = words.size() * sizeof(uint32_t);
            code.pCode = words.data();
            vk(vkCreateShaderModule(device, &code, nullptr, &handle), "create felt shader");
        }
        ~Module() { vkDestroyShaderModule(device, handle, nullptr); }
    };
    const Module vertex(device, "felt.vertex.spv"), fragment(device, "felt.fragment.spv");
    const VkPipelineShaderStageCreateInfo stages[]{{VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0,
                                                    VK_SHADER_STAGE_VERTEX_BIT, vertex.handle, "vertexMain"},
                                                   {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0,
                                                    VK_SHADER_STAGE_FRAGMENT_BIT, fragment.handle, "fragmentMain"}};
    VkPipelineVertexInputStateCreateInfo input{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
    VkPipelineInputAssemblyStateCreateInfo assembly{VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};
    assembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    VkPipelineViewportStateCreateInfo viewport{VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};
    viewport.viewportCount = viewport.scissorCount = 1;
    VkPipelineRasterizationStateCreateInfo raster{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
    raster.lineWidth = 1;
    VkPipelineMultisampleStateCreateInfo samples{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};
    samples.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
    VkPipelineColorBlendAttachmentState color{};
    color.colorWriteMask = 0xf;
    VkPipelineColorBlendStateCreateInfo blend{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
    blend.attachmentCount = 1;
    blend.pAttachments = &color;
    const VkDynamicState states[]{VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
    VkPipelineDynamicStateCreateInfo dynamic{VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO};
    dynamic.dynamicStateCount = 2;
    dynamic.pDynamicStates = states;
    VkGraphicsPipelineCreateInfo draw{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
    draw.stageCount = 2;
    draw.pStages = stages;
    draw.pVertexInputState = &input;
    draw.pInputAssemblyState = &assembly;
    draw.pViewportState = &viewport;
    draw.pRasterizationState = &raster;
    draw.pMultisampleState = &samples;
    draw.pColorBlendState = &blend;
    draw.pDynamicState = &dynamic;
    draw.layout = layout;
    draw.renderPass = pass;
    vk(vkCreateGraphicsPipelines(device, VK_NULL_HANDLE, 1, &draw, nullptr, &pipeline), "create felt pipeline");
}

void FeltPipeline::record(VkCommandBuffer commands, VkExtent2D extent, Color color) const {
    const VkViewport viewport{0, 0, float(extent.width), float(extent.height), 0, 1};
    const VkRect2D scissor{{0, 0}, extent};
    vkCmdBindPipeline(commands, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);
    vkCmdSetViewport(commands, 0, 1, &viewport);
    vkCmdSetScissor(commands, 0, 1, &scissor);
    vkCmdPushConstants(commands, layout, VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(color), &color);
    vkCmdDraw(commands, 3, 1, 0, 0);
}

void FeltPipeline::destroy(VkDevice device) {
    vkDestroyPipeline(device, pipeline, nullptr);
    vkDestroyPipelineLayout(device, layout, nullptr);
}
}
