// Adapted from animu-sphere/kumihimo examples/game-ui/window/main.cpp
// (Apache-2.0). Modified for Klondike input, static sprite atlas, HUD, timing
// and GPU capture.
#define VK_USE_PLATFORM_WIN32_KHR
#include "vulkan_renderer.hpp"
#include "felt_pipeline.hpp"
#include "emblem.hpp"
#include "platform/assets.hpp"
#include "platform/windows/verification/screenshots.hpp"
#include "presentation/card_atlas.hpp"
#include "ui/diagnostics.hpp"
#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstring>
#include <cwchar>
#include <filesystem>
#include <fstream>

#include <iostream>
#include <kumihimo/render/glyph_atlas.hpp>
#include <kumihimo/text/glyph_cache.hpp>
#include <kumihimo/ui/runtime.hpp>
#include <kumihimo/vulkan/renderer.hpp>
#include <limits>
#include <memory>
#include <native_win32.hpp>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace app {
using namespace kumihimo;
namespace fs = std::filesystem;
using Clock = std::chrono::steady_clock;
void vk(VkResult result, const char* operation) {
    if (result != VK_SUCCESS) throw std::runtime_error(std::string(operation) + ": " + std::to_string(result));
}
std::string read_bytes(const fs::path& path) {
    std::ifstream f(path, std::ios::binary);
    if (!f) throw std::runtime_error("Cannot read " + path.filename().string());
    return {std::istreambuf_iterator<char>(f), {}};
}
std::vector<std::uint32_t> shader(const fs::path& path) {
    const auto bytes = read_bytes(path);
    require(!bytes.empty() && bytes.size() % 4 == 0, "Malformed shader artifact " + path.filename().string());
    std::vector<std::uint32_t> words(bytes.size() / 4);
    std::memcpy(words.data(), bytes.data(), bytes.size());
    return words;
}

namespace {
constexpr std::uint32_t frames_in_flight = 2;
const GlyphAtlasLimits atlas_limits{.page_size = 512, .pages = 8, .glyphs = 8192};
std::vector<std::uint32_t> primitive(const char* stage) {
    return shader(executableDirectory() / "shaders" / ("primitive." + std::string(stage) + ".spv"));
}

std::atomic<unsigned> validation_errors = 0;
VKAPI_ATTR VkBool32 VKAPI_CALL validation_message(VkDebugUtilsMessageSeverityFlagBitsEXT severity,
                                                  VkDebugUtilsMessageTypeFlagsEXT,
                                                  const VkDebugUtilsMessengerCallbackDataEXT* data, void*) {
    if (severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT) ++validation_errors;
    std::cerr << "Vulkan validation: " << data->pMessage << '\n';
    return VK_FALSE;
}

struct Buffer {
    VkBuffer buffer = VK_NULL_HANDLE;
    VkDeviceMemory memory = VK_NULL_HANDLE;
    VkDeviceSize size = 0;
};
struct Page {
    ImageHandle handle;
    VkImage image = VK_NULL_HANDLE;
    VkDeviceMemory memory = VK_NULL_HANDLE;
    VkImageView view = VK_NULL_HANDLE;
    Buffer staging;
    bool bound = false;
};
struct FrameSlot {
    // `layers` holds the glyph uploads and the renderer's layer passes and runs
    // before `commands`.
    VkCommandBuffer commands = VK_NULL_HANDLE, layers = VK_NULL_HANDLE;
    VkSemaphore acquired = VK_NULL_HANDLE;
    VkFence fence = VK_NULL_HANDLE;
    std::uint64_t frame = 0; // The renderer's frame that the fence covers.
    std::vector<Page> pages; // Its glyphs, kept until then.
};
struct Target {
    VkImage image = VK_NULL_HANDLE;
    VkImageView view = VK_NULL_HANDLE;
    VkFramebuffer framebuffer = VK_NULL_HANDLE;
    VkSemaphore rendered = VK_NULL_HANDLE;
};
// The pixels of a presented frame, as sRGB bytes.
struct Capture {
    VkExtent2D extent{};
    std::vector<std::array<std::uint8_t, 3>> pixels;
};

}
struct WindowsRenderer::State {
    const Options options;
    explicit State(const Options& options) : options(options) {}
    ~State() { shutdown(); }
    FrameSlot staticImages;
    FeltPipeline felt;
    VkQueryPool timestamps = VK_NULL_HANDLE;
    uint64_t timestampMask = 0;
    double tickNs = 0;
    std::vector<double> tableMs, recordMs, gpuMs;
    std::vector<benchmark::Recording> recordings;
    settings_native::Glyphs glyphs; // Readable fixed cells for the placeholder text.
    GlyphCache cache{glyphs};
    VkInstance instance = VK_NULL_HANDLE;
    VkDebugUtilsMessengerEXT messenger = VK_NULL_HANDLE;
    VkSurfaceKHR surface = VK_NULL_HANDLE;
    VkPhysicalDevice physical = VK_NULL_HANDLE;
    VkDevice device = VK_NULL_HANDLE;
    VkQueue queue = VK_NULL_HANDLE;
    std::uint32_t family = 0;
    VkSurfaceFormatKHR format{};
    VkRenderPass pass = VK_NULL_HANDLE;
    VkCommandPool pool = VK_NULL_HANDLE;
    VkSampler sampler = VK_NULL_HANDLE;
    std::array<FrameSlot, frames_in_flight> slots{};
    std::uint32_t slot_index = 0;
    VkSwapchainKHR swapchain = VK_NULL_HANDLE;
    bool swapchain_stale = true;
    VkExtent2D extent{};
    std::vector<Target> targets;
    std::unique_ptr<VulkanRenderer> renderer;
    std::uint64_t submitted = 0; // The renderer's last accepted frame.
    // Acquired for a frame the renderer refused, whose semaphore the next frame
    // still waits for.
    std::optional<std::uint32_t> held_target;
    std::optional<UiDrawList> presented; // What the window shows.
    bool capture_next = false;
    Capture captured;
    Buffer readback;

    unsigned step = 0;
    unsigned captures = 0;
    Size logical_size(float scale) const {
        // The renderer covers ceil(size * scale) pixels, which must be the
        // swapchain's.
        const auto length = [scale](std::uint32_t pixels) {
            auto value = static_cast<float>(double(pixels) / scale);
            while (std::ceil(double(value) * scale) > pixels) value = std::nextafter(value, 0.f);
            while (std::ceil(double(value) * scale) < pixels)
                value = std::nextafter(value, std::numeric_limits<float>::infinity());
            return value;
        };
        return {length(extent.width), length(extent.height)};
    }

    // ---- Device
    // ----------------------------------------------------------------------------
    void open_device(HWND window) {
        std::uint32_t count = 0;
        vk(vkEnumerateInstanceLayerProperties(&count, nullptr), "enumerate layers");
        std::vector<VkLayerProperties> layers(count);
        vk(vkEnumerateInstanceLayerProperties(&count, layers.data()), "enumerate layers");
        const char* layer = "VK_LAYER_KHRONOS_validation";
        const bool validation = !options.profiling && std::ranges::any_of(layers, [&](const auto& found) {
            return std::strcmp(found.layerName, layer) == 0;
        });
        if (options.smoke && !options.screenshots && !validation)
            throw std::runtime_error("The smoke requires VK_LAYER_KHRONOS_validation");
        std::vector<const char*> extensions{VK_KHR_SURFACE_EXTENSION_NAME, VK_KHR_WIN32_SURFACE_EXTENSION_NAME};
        const VkValidationFeatureEnableEXT synchronization =
            VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT;
        VkValidationFeaturesEXT features{VK_STRUCTURE_TYPE_VALIDATION_FEATURES_EXT};
        features.enabledValidationFeatureCount = 1;
        features.pEnabledValidationFeatures = &synchronization;
        VkDebugUtilsMessengerCreateInfoEXT debug{VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT};
        debug.messageSeverity =
            VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
        debug.messageType =
            VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT;
        debug.pfnUserCallback = validation_message;
        debug.pNext = &features;
        VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
        app.apiVersion = VK_API_VERSION_1_1;
        app.pApplicationName = "kumi-klondike";
        VkInstanceCreateInfo info{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
        info.pApplicationInfo = &app;
        if (validation) {
            extensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
            extensions.push_back(VK_EXT_VALIDATION_FEATURES_EXTENSION_NAME);
            info.enabledLayerCount = 1;
            info.ppEnabledLayerNames = &layer;
            info.pNext = &debug;
        }
        info.enabledExtensionCount = static_cast<std::uint32_t>(extensions.size());
        info.ppEnabledExtensionNames = extensions.data();
        vk(vkCreateInstance(&info, nullptr, &instance), "create instance");
        if (validation) {
            debug.pNext = nullptr;
            const auto create = reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(
                vkGetInstanceProcAddr(instance, "vkCreateDebugUtilsMessengerEXT"));
            vk(create(instance, &debug, nullptr, &messenger), "create debug messenger");
        }
        VkWin32SurfaceCreateInfoKHR shown{VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR};
        shown.hinstance = GetModuleHandleW(nullptr);
        shown.hwnd = window;
        vk(vkCreateWin32SurfaceKHR(instance, &shown, nullptr, &surface), "create window surface");
        select_device();
        create_device();
    }
    // The first device with one queue family that draws and presents, and an sRGB
    // swapchain.
    void select_device() {
        std::uint32_t count = 0;
        vk(vkEnumeratePhysicalDevices(instance, &count, nullptr), "enumerate GPUs");
        std::vector<VkPhysicalDevice> devices(count);
        vk(vkEnumeratePhysicalDevices(instance, &count, devices.data()), "enumerate GPUs");
        for (const auto candidate : devices) {
            VkPhysicalDeviceProperties properties;
            vkGetPhysicalDeviceProperties(candidate, &properties);
            if (properties.apiVersion < VK_API_VERSION_1_1) continue;
            vk(vkEnumerateDeviceExtensionProperties(candidate, nullptr, &count, nullptr), "enumerate extensions");
            std::vector<VkExtensionProperties> extensions(count);
            vk(vkEnumerateDeviceExtensionProperties(candidate, nullptr, &count, extensions.data()),
               "enumerate extensions");
            if (std::ranges::none_of(extensions, [](const auto& extension) {
                    return std::strcmp(extension.extensionName, VK_KHR_SWAPCHAIN_EXTENSION_NAME) == 0;
                }))
                continue;
            vkGetPhysicalDeviceQueueFamilyProperties(candidate, &count, nullptr);
            std::vector<VkQueueFamilyProperties> families(count);
            vkGetPhysicalDeviceQueueFamilyProperties(candidate, &count, families.data());
            std::optional<std::uint32_t> drawing;
            for (std::uint32_t i = 0; i < count && !drawing; ++i) {
                VkBool32 presents = VK_FALSE;
                vk(vkGetPhysicalDeviceSurfaceSupportKHR(candidate, i, surface, &presents), "query presentation");
                if ((families[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) && presents) drawing = i;
            }
            if (!drawing) continue;
            vk(vkGetPhysicalDeviceSurfaceFormatsKHR(candidate, surface, &count, nullptr), "query formats");
            std::vector<VkSurfaceFormatKHR> formats(count);
            vk(vkGetPhysicalDeviceSurfaceFormatsKHR(candidate, surface, &count, formats.data()), "query formats");
            const auto wanted = std::ranges::find_if(formats, [](const auto& f) {
                return (f.format == VK_FORMAT_B8G8R8A8_SRGB || f.format == VK_FORMAT_R8G8B8A8_SRGB) &&
                       f.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR;
            });
            if (wanted == formats.end()) continue;
            physical = candidate;
            family = *drawing;
            format = *wanted;
            std::cout << "GPU: " << properties.deviceName << '\n';
            return;
        }
        throw std::runtime_error("No Vulkan 1.1 device presents an sRGB swapchain to this window");
    }
    void create_device() {
        const float priority = 1;
        VkDeviceQueueCreateInfo queues{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
        queues.queueFamilyIndex = family;
        queues.queueCount = 1;
        queues.pQueuePriorities = &priority;
        const char* extension = VK_KHR_SWAPCHAIN_EXTENSION_NAME;
        VkDeviceCreateInfo info{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
        info.queueCreateInfoCount = 1;
        info.pQueueCreateInfos = &queues;
        info.enabledExtensionCount = 1;
        info.ppEnabledExtensionNames = &extension;
        vk(vkCreateDevice(physical, &info, nullptr, &device), "create device");
        vkGetDeviceQueue(device, family, 0, &queue);
        create_pass();
        VkCommandPoolCreateInfo commands{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
        commands.queueFamilyIndex = family;
        commands.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
        vk(vkCreateCommandPool(device, &commands, nullptr, &pool), "create command pool");
        for (auto& slot : slots) {
            VkCommandBufferAllocateInfo buffers{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
            buffers.commandPool = pool;
            buffers.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
            buffers.commandBufferCount = 1;
            vk(vkAllocateCommandBuffers(device, &buffers, &slot.commands), "allocate commands");
            vk(vkAllocateCommandBuffers(device, &buffers, &slot.layers), "allocate commands");
            slot.acquired = semaphore();
            VkFenceCreateInfo fence{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
            fence.flags = VK_FENCE_CREATE_SIGNALED_BIT;
            vk(vkCreateFence(device, &fence, nullptr, &slot.fence), "create fence");
        }
        VkSamplerCreateInfo smooth{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
        smooth.magFilter = smooth.minFilter = VK_FILTER_LINEAR;
        smooth.addressModeU = smooth.addressModeV = smooth.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
        vk(vkCreateSampler(device, &smooth, nullptr, &sampler), "create glyph sampler");

        if (options.independent) felt.create(device, pass);
        const auto vertex = primitive("vertex"), fragment = primitive("fragment"), image = primitive("image"),
                   batch = primitive("batch");
        renderer =
            std::make_unique<VulkanRenderer>(VulkanContext{.physical_device = physical,
                                                           .device = device,
                                                           .render_pass = pass,
                                                           .format = format.format,
                                                           .vertex_spirv = vertex,
                                                           .fragment_spirv = fragment,
                                                           .image_spirv = image,
                                                           .max_images = atlas_limits.pages * frames_in_flight + 1,
                                                           .batch_vertex_spirv = batch});
    }
    void create_pass() {
        VkAttachmentDescription color{};
        color.format = format.format;
        color.samples = VK_SAMPLE_COUNT_1_BIT;
        color.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        color.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        color.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
        color.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        color.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        color.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
        const VkAttachmentReference reference{0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
        VkSubpassDescription subpass{};
        subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
        subpass.colorAttachmentCount = 1;
        subpass.pColorAttachments = &reference;
        // The clear waits for the image's acquisition, which signals at color
        // output; a capture's copy waits for the pass.
        const VkSubpassDependency dependencies[]{
            {VK_SUBPASS_EXTERNAL, 0, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
             VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, 0, VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, 0},
            {0, VK_SUBPASS_EXTERNAL, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT,
             VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, VK_ACCESS_TRANSFER_READ_BIT, 0}};
        VkRenderPassCreateInfo info{VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO};
        info.attachmentCount = 1;
        info.pAttachments = &color;
        info.subpassCount = 1;
        info.pSubpasses = &subpass;
        info.dependencyCount = 2;
        info.pDependencies = dependencies;
        vk(vkCreateRenderPass(device, &info, nullptr, &pass), "create render pass");
    }
    VkSemaphore semaphore() const {
        const VkSemaphoreCreateInfo info{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
        VkSemaphore created;
        vk(vkCreateSemaphore(device, &info, nullptr, &created), "create semaphore");
        return created;
    }
    VkDeviceMemory allocate(const VkMemoryRequirements& needs, VkMemoryPropertyFlags flags) const {
        VkPhysicalDeviceMemoryProperties memory;
        vkGetPhysicalDeviceMemoryProperties(physical, &memory);
        for (std::uint32_t i = 0; i < memory.memoryTypeCount; ++i) {
            if (!(needs.memoryTypeBits & (1u << i)) || (memory.memoryTypes[i].propertyFlags & flags) != flags) continue;
            VkMemoryAllocateInfo info{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
            info.allocationSize = needs.size;
            info.memoryTypeIndex = i;
            VkDeviceMemory allocated;
            vk(vkAllocateMemory(device, &info, nullptr, &allocated), "allocate memory");
            return allocated;
        }
        throw std::runtime_error("The device has no memory of the needed kind");
    }
    // Memory the host maps, for uploads and for reading a frame back.
    void create_buffer(Buffer& made, VkDeviceSize size, VkBufferUsageFlags usage) const {
        VkBufferCreateInfo info{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
        info.size = made.size = size;
        info.usage = usage;
        vk(vkCreateBuffer(device, &info, nullptr, &made.buffer), "create buffer");
        VkMemoryRequirements needs;
        vkGetBufferMemoryRequirements(device, made.buffer, &needs);
        made.memory = allocate(needs, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
        vk(vkBindBufferMemory(device, made.buffer, made.memory, 0), "bind buffer");
    }
    void destroy(Buffer& buffer) const {
        if (buffer.buffer) vkDestroyBuffer(device, buffer.buffer, nullptr);
        if (buffer.memory) vkFreeMemory(device, buffer.memory, nullptr);
        buffer = {};
    }
    void shutdown() {
        if (device) {
            vkDeviceWaitIdle(device);
            if (timestamps) vkDestroyQueryPool(device, timestamps, nullptr);
            if (renderer) renderer->retire(submitted);
            renderer.reset();
            felt.destroy(device);
            clear_pages(staticImages);
            for (auto& slot : slots) {
                clear_pages(slot);
                if (slot.fence) vkDestroyFence(device, slot.fence, nullptr);
                if (slot.acquired) vkDestroySemaphore(device, slot.acquired, nullptr);
            }
            destroy(readback);
            destroy_targets();
            if (swapchain) vkDestroySwapchainKHR(device, swapchain, nullptr);
            if (sampler) vkDestroySampler(device, sampler, nullptr);
            if (pool) vkDestroyCommandPool(device, pool, nullptr);
            if (pass) vkDestroyRenderPass(device, pass, nullptr);
            vkDestroyDevice(device, nullptr);
            device = VK_NULL_HANDLE;
        }
        if (surface) vkDestroySurfaceKHR(instance, std::exchange(surface, VK_NULL_HANDLE), nullptr);
        if (messenger)
            reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(
                vkGetInstanceProcAddr(instance, "vkDestroyDebugUtilsMessengerEXT"))(
                instance, std::exchange(messenger, VK_NULL_HANDLE), nullptr);
        if (instance) vkDestroyInstance(std::exchange(instance, VK_NULL_HANDLE), nullptr);
    }

    // ---- Swapchain
    // -------------------------------------------------------------------------
    void destroy_targets() {
        for (auto& target : targets) {
            if (target.framebuffer) vkDestroyFramebuffer(device, target.framebuffer, nullptr);
            if (target.view) vkDestroyImageView(device, target.view, nullptr);
            if (target.rendered) vkDestroySemaphore(device, target.rendered, nullptr);
        }
        targets.clear();
    }
    // Fits the swapchain and the game's screen to the window; false while the
    // window has no area.
    bool fit_window(Table& game, float dpiScale, bool fullscreen, float& scale) {
        vk(vkDeviceWaitIdle(device), "wait before a new swapchain");
        renderer->retire(submitted);
        VkSurfaceCapabilitiesKHR surface_now;
        vk(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(physical, surface, &surface_now), "query surface");
        const auto size = surface_now.currentExtent; // Win32 always gives the client area.
        if (!size.width || !size.height) return false;
        // A fullscreen monitor cannot grow to satisfy the window's minimum tracking size.
        scale = fullscreen ? std::min({dpiScale, size.width / 800.f, size.height / 600.f}) : dpiScale;
        if (options.smoke && !(surface_now.supportedUsageFlags & VK_IMAGE_USAGE_TRANSFER_SRC_BIT))
            throw std::runtime_error("The smoke reads frames back, which this surface does not allow");
        destroy_targets();
        VkSwapchainCreateInfoKHR info{VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR};
        info.surface = surface;
        info.minImageCount = surface_now.minImageCount + 1;
        if (surface_now.maxImageCount) info.minImageCount = std::min(info.minImageCount, surface_now.maxImageCount);
        info.imageFormat = format.format;
        info.imageColorSpace = format.colorSpace;
        info.imageExtent = extent = size;
        info.imageArrayLayers = 1;
        info.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | (options.smoke ? VK_IMAGE_USAGE_TRANSFER_SRC_BIT : 0);
        info.preTransform = surface_now.currentTransform;
        info.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
        info.presentMode = VK_PRESENT_MODE_FIFO_KHR;
        info.clipped = VK_TRUE;
        info.oldSwapchain = swapchain;
        VkSwapchainKHR next;
        vk(vkCreateSwapchainKHR(device, &info, nullptr, &next), "create swapchain");
        if (swapchain) vkDestroySwapchainKHR(device, swapchain, nullptr);
        swapchain = next;
        if (held_target) {
            // Its image is gone with a signaled semaphore that no frame will wait
            // for.
            held_target.reset();
            auto& acquired = slots[slot_index].acquired;
            vkDestroySemaphore(device, std::exchange(acquired, VK_NULL_HANDLE), nullptr);
            acquired = semaphore();
        }
        std::uint32_t count = 0;
        vk(vkGetSwapchainImagesKHR(device, swapchain, &count, nullptr), "get swapchain images");
        std::vector<VkImage> images(count);
        vk(vkGetSwapchainImagesKHR(device, swapchain, &count, images.data()), "get swapchain images");
        for (const auto image : images) {
            auto& target = targets.emplace_back();
            target.image = image;
            target.view = view(image, format.format);
            target.rendered = semaphore();
            VkFramebufferCreateInfo framebuffer{VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO};
            framebuffer.renderPass = pass;
            framebuffer.attachmentCount = 1;
            framebuffer.pAttachments = &target.view;
            framebuffer.width = extent.width;
            framebuffer.height = extent.height;
            framebuffer.layers = 1;
            vk(vkCreateFramebuffer(device, &framebuffer, nullptr, &target.framebuffer), "create framebuffer");
        }
        swapchain_stale = false;
        presented.reset();
        const auto logical = logical_size(scale);
        game.screen(logical);
        return true;
    }
    VkImageView view(VkImage image, VkFormat image_format) const {
        VkImageViewCreateInfo info{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
        info.image = image;
        info.viewType = VK_IMAGE_VIEW_TYPE_2D;
        info.format = image_format;
        info.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
        VkImageView created;
        vk(vkCreateImageView(device, &info, nullptr, &created), "create image view");
        return created;
    }

    // ---- Glyphs
    // ----------------------------------------------------------------------------
    void clear_pages(FrameSlot& slot) {
        for (auto& page : slot.pages) {
            if (page.bound && renderer)
                if (const auto errors = renderer->unbind_image(page.handle); !errors.empty()) {
                    print(errors);
                    throw std::runtime_error("A glyph page is still in use");
                }
            if (page.view) vkDestroyImageView(device, page.view, nullptr);
            if (page.image) vkDestroyImage(device, page.image, nullptr);
            if (page.memory) vkFreeMemory(device, page.memory, nullptr);
            destroy(page.staging);
        }
        slot.pages.clear();
    }
    static void transition(VkCommandBuffer commands, VkImage image, VkImageLayout from, VkImageLayout to,
                           VkPipelineStageFlags after, VkAccessFlags written, VkPipelineStageFlags before,
                           VkAccessFlags used) {
        VkImageMemoryBarrier barrier{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
        barrier.srcAccessMask = written;
        barrier.dstAccessMask = used;
        barrier.oldLayout = from;
        barrier.newLayout = to;
        barrier.srcQueueFamilyIndex = barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        barrier.image = image;
        barrier.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
        vkCmdPipelineBarrier(commands, after, before, 0, 0, nullptr, 0, nullptr, 1, &barrier);
    }
    // Records the upload of a page of glyph coverage, as white with that alpha,
    // and binds it.
    void upload(FrameSlot& slot, const GlyphAtlasPage& source, const void* pixels = nullptr) {
        auto& page = slot.pages.emplace_back();
        page.handle = source.image;
        create_buffer(page.staging,
                      pixels ? VkDeviceSize(source.size) * source.size * 4 : VkDeviceSize(source.coverage.size()) * 4,
                      VK_BUFFER_USAGE_TRANSFER_SRC_BIT);
        void* mapped = nullptr;
        vk(vkMapMemory(device, page.staging.memory, 0, VK_WHOLE_SIZE, 0, &mapped), "map glyphs");
        auto* bytes = static_cast<std::uint8_t*>(mapped);
        if (pixels)
            std::memcpy(mapped, pixels, page.staging.size);
        else
            for (const auto coverage : source.coverage) {
                bytes[0] = bytes[1] = bytes[2] = 255;
                bytes[3] = coverage;
                bytes += 4;
            }
        vkUnmapMemory(device, page.staging.memory);
        VkImageCreateInfo info{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
        info.imageType = VK_IMAGE_TYPE_2D;
        info.format = pixels ? VK_FORMAT_B8G8R8A8_SRGB : VK_FORMAT_R8G8B8A8_UNORM;
        info.extent = {source.size, source.size, 1};
        info.mipLevels = info.arrayLayers = 1;
        info.samples = VK_SAMPLE_COUNT_1_BIT;
        info.usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
        vk(vkCreateImage(device, &info, nullptr, &page.image), "create glyph page");
        VkMemoryRequirements needs;
        vkGetImageMemoryRequirements(device, page.image, &needs);
        page.memory = allocate(needs, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
        vk(vkBindImageMemory(device, page.image, page.memory, 0), "bind glyph page");
        page.view = view(page.image, info.format);
        transition(slot.layers, page.image, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                   VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, 0, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_ACCESS_TRANSFER_WRITE_BIT);
        VkBufferImageCopy copy{};
        copy.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
        copy.imageExtent = info.extent;
        vkCmdCopyBufferToImage(slot.layers, page.staging.buffer, page.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1,
                               &copy);
        transition(slot.layers, page.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                   VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_PIPELINE_STAGE_TRANSFER_BIT,
                   VK_ACCESS_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, VK_ACCESS_SHADER_READ_BIT);
        if (const auto errors = renderer->bind_image(page.handle, page.view, sampler); !errors.empty()) {
            print(errors);
            throw std::runtime_error("A glyph page was refused");
        }
        page.bound = true;
    }

    void startBenchmark() {
        for (auto* series : {&tableMs, &recordMs, &gpuMs}) series->reserve(options.benchmarkFrames - benchmark::cycle);
        if (options.trace) recordings.reserve(options.benchmarkFrames - benchmark::cycle);
        VkPhysicalDeviceProperties properties{};
        vkGetPhysicalDeviceProperties(physical, &properties);
        uint32_t count = 0;
        vkGetPhysicalDeviceQueueFamilyProperties(physical, &count, nullptr);
        std::vector<VkQueueFamilyProperties> families(count);
        vkGetPhysicalDeviceQueueFamilyProperties(physical, &count, families.data());
        const auto bits = families[family].timestampValidBits;
        require(bits > 0, "Graphics queue does not support Vulkan timestamps");
        timestampMask = UINT64_MAX >> (64 - bits);
        tickNs = properties.limits.timestampPeriod;
        VkQueryPoolCreateInfo info{VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO};
        info.queryType = VK_QUERY_TYPE_TIMESTAMP;
        info.queryCount = 2;
        vk(vkCreateQueryPool(device, &info, nullptr, &timestamps), "create timestamp pool");
        std::cout << "Benchmark on " << properties.deviceName << ", seed " << benchmark::seed << ", "
                  << options.replaySize.width << 'x' << options.replaySize.height
                  << (options.independent ? ", independent" : ", shared") << '\n';
    }

    void sampleBenchmark(VkFence fence) {
        // Serialize only this run so the next frame can reuse both queries.
        vk(vkWaitForFences(device, 1, &fence, VK_TRUE, UINT64_MAX), "wait for benchmark");
        uint64_t ticks[2]{};
        vk(vkGetQueryPoolResults(device, timestamps, 0, 2, sizeof(ticks), ticks, sizeof(uint64_t),
                                 VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WAIT_BIT),
           "read timestamps");
        if (step >= benchmark::cycle) gpuMs.push_back(((ticks[1] - ticks[0]) & timestampMask) * tickNs / 1e6);
        if (++step == options.benchmarkFrames) {
            // Preserve frame correlations before summarize sorts each interval independently.
            if (options.trace) benchmark::writeTrace(std::cout, tableMs, recordMs, gpuMs, recordings);
            const auto table = benchmark::summarize(tableMs);
            const auto record = benchmark::summarize(recordMs);
            const auto gpu = benchmark::summarize(gpuMs);
            auto report = [&](const char* label, double benchmark::Summary::* value) {
                std::cout << gpuMs.size() << " frames, " << label << " ms/frame: CPU table " << table.*value
                          << ", CPU record and submit " << record.*value << ", GPU " << gpu.*value << '\n';
            };
            report("mean", &benchmark::Summary::mean);
            report("p95", &benchmark::Summary::p95);
            report("max", &benchmark::Summary::peak);
        }
    }

    // ---- Frame
    // -----------------------------------------------------------------------------
    // Draws the HUD with the menus above it. Returns whether the window shows a
    // new frame.
    bool render(Table& game, float dpiScale, bool fullscreen, float& scale) {
        if (swapchain_stale && !fit_window(game, dpiScale, fullscreen, scale)) return false;
        Clock::time_point start;
        if (options.profiling) {
            require(extent.width == options.replaySize.width && extent.height == options.replaySize.height &&
                        scale == 1,
                    "Benchmark viewport changed");
            start = Clock::now();
            benchmark::advance(game, step);
        }
        auto frame = game.frame(options.independent ? Table::Felt::external : Table::Felt::included);
        const bool measure = options.profiling && step >= benchmark::cycle;
        if (measure) tableMs.push_back(std::chrono::duration<double, std::milli>(Clock::now() - start).count());
        if (!options.scripted() && presented == frame) return false;
        auto& slot = slots[slot_index];
        vk(vkWaitForFences(device, 1, &slot.fence, VK_TRUE, UINT64_MAX), "wait for a frame");
        renderer->retire(slot.frame);
        // The first slot fence covers both one-time uploads.
        if (slot_index == 0 && slot.frame)
            for (auto& page : staticImages.pages) destroy(page.staging);
        clear_pages(slot);
        if (!held_target) {
            std::uint32_t next = 0;
            const auto result =
                vkAcquireNextImageKHR(device, swapchain, UINT64_MAX, slot.acquired, VK_NULL_HANDLE, &next);
            if (result == VK_ERROR_OUT_OF_DATE_KHR) {
                swapchain_stale = true;
                return false;
            }
            if (result != VK_SUBOPTIMAL_KHR) vk(result, "acquire swapchain image");
            held_target = next;
        }
        const auto index = *held_target;
        const bool detail = measure && options.trace;
        Clock::time_point uploadStart, drawStart, submitStart;
        if (measure) start = Clock::now();
        const auto& target = targets[index];
        VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
        begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
        for (const auto commands : {slot.commands, slot.layers}) {
            vk(vkResetCommandBuffer(commands, 0), "reset commands");
            vk(vkBeginCommandBuffer(commands, &begin), "begin commands");
        }
        if (options.profiling) {
            vkCmdResetQueryPool(slot.layers, timestamps, 0, 2);
            vkCmdWriteTimestamp(slot.layers, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, timestamps, 0);
        }
        const auto atlas =
            take(prepare_glyph_atlas(frame, cache, scale, {1 + slot_index * atlas_limits.pages}, atlas_limits));
        if (detail) uploadStart = Clock::now();
        if (staticImages.pages.empty()) {
            staticImages.layers = slot.layers;
            upload(staticImages, {deck_image, atlas_size, {}}, make_cards().data());
            upload(staticImages, {Hud::emblem, Hud::emblemSize, {}}, loadEmblem().data());
        }
        for (const auto& page : atlas.pages) upload(slot, page);
        if (detail) drawStart = Clock::now();
        VkClearValue black{};
        black.color.float32[3] = 1;
        VkRenderPassBeginInfo area{VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO};
        area.renderPass = pass;
        area.framebuffer = target.framebuffer;
        area.renderArea = {{0, 0}, extent};
        area.clearValueCount = 1;
        area.pClearValues = &black;
        vkCmdBeginRenderPass(slot.commands, &area, VK_SUBPASS_CONTENTS_INLINE);
        if (options.independent) felt.record(slot.commands, extent, game.feltColor());
        renderer->set_target({.commands = slot.commands, .extent = extent, .layers = slot.layers});
        if (const auto errors = renderer->submit({submitted + 1, logical_size(scale), scale}, atlas.draw_list);
            !errors.empty()) {
            print(errors);
            throw std::runtime_error("The renderer refused a frame");
        }
        ++submitted;
        vkCmdEndRenderPass(slot.commands);
        if (options.profiling) vkCmdWriteTimestamp(slot.commands, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, timestamps, 1);
        const bool capture = std::exchange(capture_next, false);
        if (capture) record_capture(slot.commands, target.image);
        vk(vkEndCommandBuffer(slot.commands), "end commands");
        vk(vkEndCommandBuffer(slot.layers), "end commands");
        // The uploads and layers need no swapchain image, so only the drawing waits
        // for it.
        const VkPipelineStageFlags waits = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
        VkSubmitInfo batches[2]{{VK_STRUCTURE_TYPE_SUBMIT_INFO}, {VK_STRUCTURE_TYPE_SUBMIT_INFO}};
        batches[0].commandBufferCount = batches[1].commandBufferCount = 1;
        batches[0].pCommandBuffers = &slot.layers;
        batches[1].pCommandBuffers = &slot.commands;
        batches[1].waitSemaphoreCount = batches[1].signalSemaphoreCount = 1;
        batches[1].pWaitSemaphores = &slot.acquired;
        batches[1].pWaitDstStageMask = &waits;
        batches[1].pSignalSemaphores = &target.rendered;
        vk(vkResetFences(device, 1, &slot.fence), "reset fence");
        if (detail) submitStart = Clock::now();
        vk(vkQueueSubmit(queue, 2, batches, slot.fence), "submit frame");
        if (measure) {
            const auto end = Clock::now();
            auto ms = [](Clock::duration interval) {
                return std::chrono::duration<double, std::milli>(interval).count();
            };
            recordMs.push_back(ms(end - start));
            if (detail)
                recordings.push_back({ms(uploadStart - start), ms(drawStart - uploadStart), ms(submitStart - drawStart),
                                      ms(end - submitStart)});
        }
        held_target.reset();
        slot.frame = submitted;
        VkPresentInfoKHR present{VK_STRUCTURE_TYPE_PRESENT_INFO_KHR};
        present.waitSemaphoreCount = 1;
        present.pWaitSemaphores = &target.rendered;
        present.swapchainCount = 1;
        present.pSwapchains = &swapchain;
        present.pImageIndices = &index;
        const auto result = vkQueuePresentKHR(queue, &present);
        if (result == VK_ERROR_OUT_OF_DATE_KHR || result == VK_SUBOPTIMAL_KHR)
            swapchain_stale = true;
        else
            vk(result, "present");
        slot_index = (slot_index + 1) % frames_in_flight;
        presented = std::move(frame);
        if (options.profiling) sampleBenchmark(slot.fence);
        if (capture) {
            vk(vkWaitForFences(device, 1, &slot.fence, VK_TRUE, UINT64_MAX), "wait for a capture");
            read_capture();
        }
        return true;
    }
    void record_capture(VkCommandBuffer commands, VkImage image) {
        const auto size = VkDeviceSize(extent.width) * extent.height * 4;
        if (size != readback.size) {
            destroy(readback); // Every capture was waited for.
            create_buffer(readback, size, VK_BUFFER_USAGE_TRANSFER_DST_BIT);
        }
        transition(commands, image, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                   VK_PIPELINE_STAGE_TRANSFER_BIT, 0, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_ACCESS_TRANSFER_READ_BIT);
        VkBufferImageCopy copy{};
        copy.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
        copy.imageExtent = {extent.width, extent.height, 1};
        vkCmdCopyImageToBuffer(commands, image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, readback.buffer, 1, &copy);
        transition(commands, image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
                   VK_PIPELINE_STAGE_TRANSFER_BIT, 0, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, 0);
        VkBufferMemoryBarrier host{VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER};
        host.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
        host.dstAccessMask = VK_ACCESS_HOST_READ_BIT;
        host.srcQueueFamilyIndex = host.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        host.buffer = readback.buffer;
        host.size = VK_WHOLE_SIZE;
        vkCmdPipelineBarrier(commands, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_HOST_BIT, 0, 0, nullptr, 1,
                             &host, 0, nullptr);
    }
    // Reads the captured frame and writes it beside the other GPU artifacts.
    void read_capture() {
        void* mapped = nullptr;
        vk(vkMapMemory(device, readback.memory, 0, VK_WHOLE_SIZE, 0, &mapped), "map a capture");
        const auto* bytes = static_cast<const std::uint8_t*>(mapped);
        const bool bgra = format.format == VK_FORMAT_B8G8R8A8_SRGB;
        captured.extent = extent;
        captured.pixels.resize(std::size_t(extent.width) * extent.height);
        for (auto& pixel : captured.pixels) {
            pixel = {bytes[bgra ? 2 : 0], bytes[1], bytes[bgra ? 0 : 2]};
            bytes += 4;
        }
        vkUnmapMemory(device, readback.memory);
        ++captures;
        if (options.screenshots) {
            writeScreenshot(captures - 1, extent.width, extent.height, captured.pixels);
            return;
        }
        std::ofstream file("klondike-" + std::to_string(captures) + ".ppm", std::ios::binary);
        file << "P6\n" << extent.width << ' ' << extent.height << "\n255\n";
        file.write(reinterpret_cast<const char*>(captured.pixels.data()),
                   static_cast<std::streamsize>(captured.pixels.size() * 3));
        require(bool(file), "Cannot write a capture");
    }
};
WindowsRenderer::WindowsRenderer(HWND window, const Options& options) : state(std::make_unique<State>(options)) {
    state->open_device(window);
    if (options.profiling) state->startBenchmark();
}
WindowsRenderer::~WindowsRenderer() = default;
bool WindowsRenderer::render(Table& game, float dpiScale, bool fullscreen, float& scale) {
    return state->render(game, dpiScale, fullscreen, scale);
}
void WindowsRenderer::invalidateSurface() { state->swapchain_stale = true; }
void WindowsRenderer::invalidateFrame() { state->presented.reset(); }
void WindowsRenderer::captureNext() { state->capture_next = true; }
unsigned WindowsRenderer::captureCount() const { return state->captures; }
SIZE WindowsRenderer::pixelSize() const { return {LONG(state->extent.width), LONG(state->extent.height)}; }
bool WindowsRenderer::benchmarkFinished() const { return state->step == state->options.benchmarkFrames; }
bool WindowsRenderer::validationFailed() { return validation_errors != 0; }
}
