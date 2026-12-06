#include "Globals.h"
#include "ModuleVulkan.h"

#include <algorithm>
#include <map>
#include <utility>
#include <vulkan/vulkan.hpp>

#include "Application.h"

ModuleVulkan::ModuleVulkan() {
}


// Debug callback for vk::raii - uses raw Vulkan C types for cross-platform compatibility
static VKAPI_ATTR VkBool32 VKAPI_CALL debugCallbackVkRaii(
    VkDebugUtilsMessageSeverityFlagBitsEXT messageSeverity,
    [[maybe_unused]] VkDebugUtilsMessageTypeFlagsEXT messageType,
    const VkDebugUtilsMessengerCallbackDataEXT *pCallbackData,
    [[maybe_unused]] void *pUserData) {
    if (messageSeverity >= VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT) {
        // Print a message to the console
        LOG_ERROR("VK_DEBUG", "Validation layer: "+ std::string(pCallbackData->pMessage));
    } else {
        LOG_INFO("VK_DEBUG", "Validation layer: "+ std::string(pCallbackData->pMessage));
        // Print a message to the console
    }

    return VK_FALSE;
}

// Vulkan-Hpp style callback signature for newer headers expecting vk:: types
static VKAPI_ATTR vk::Bool32 VKAPI_CALL debugCallbackVkHpp(
    vk::DebugUtilsMessageSeverityFlagBitsEXT messageSeverity,
    [[maybe_unused]] vk::DebugUtilsMessageTypeFlagsEXT messageType,
    const vk::DebugUtilsMessengerCallbackDataEXT *pCallbackData,
    [[maybe_unused]] void *pUserData) {
    if (messageSeverity >= vk::DebugUtilsMessageSeverityFlagBitsEXT::eWarning) {
        LOG_ERROR("VK_DEBUG", "Validation layer: "+ std::string(pCallbackData->pMessage));
    } else {
        LOG_INFO("VK_DEBUG", "Validation layer: "+ std::string(pCallbackData->pMessage));
    }
    return vk::False;
}


bool ModuleVulkan::cleanUp() {
    // The surface must be destroyed before the window it was created from.
    if (surface != nullptr) {
        surface.clear();
        if (window != nullptr) {
            SDL_DestroyWindow(window);
            window = nullptr;
        }
    }
    return true;
}

bool ModuleVulkan::init() {
    bool ok = initWindow();
    ok = ok && initVulkan();

    return ok;
}

void ModuleVulkan::preRender() {
}

void ModuleVulkan::render() {
}

void ModuleVulkan::postRender() {
}

bool ModuleVulkan::initWindow() {
    bool ok = SDL_Init(SDL_INIT_VIDEO);
    if (!ok) {
        LOG_ERROR("SDL", "Failed to initialize SDL: " + std::string(SDL_GetError()));
        return false;
    }
    // Check if Vulkan is supported
    if (ok = ok && SDL_Vulkan_LoadLibrary(nullptr); !ok) {
        LOG_ERROR("SDL", "Failed to load Vulkan library: " + std::string(SDL_GetError()));
        return false;
    }

    LOG_INFO("SDL", "Vulkan library loaded successfully");

    // Create window
    window = SDL_CreateWindow(
        ENGINE_NAME,
        windowWidth, windowHeight,
        SDL_WINDOW_VULKAN | SDL_WINDOW_RESIZABLE
    );

    if (!window) {
        LOG_ERROR("SDL", "Failed to create SDL window: " + std::string(SDL_GetError()));
        return false;
    }
    return true;
}

bool ModuleVulkan::createInstance() {
    uint32_t extensionCount = 0;
    const char *const*extensions = SDL_Vulkan_GetInstanceExtensions(&extensionCount);
    if (!extensions) {
        LOG_ERROR("VK", "Failed to get required Vulkan instance extensions: " + std::string(SDL_GetError()));
        return false;
    }
    vk::ApplicationInfo appInfo = {};
    appInfo.pApplicationName = APP_NAME;
    appInfo.applicationVersion = VK_MAKE_VERSION(APP_VERSION_MAJOR, APP_VERSION_MINOR, APP_VERSION_PATCH);
    appInfo.pEngineName = ENGINE_NAME;
    appInfo.engineVersion = VK_MAKE_VERSION(APP_VERSION_MAJOR, APP_VERSION_MINOR, APP_VERSION_PATCH);
    // Request 1.4, but never more than what the installed loader actually supports.
    appInfo.apiVersion = std::min(vk::ApiVersion14, context.enumerateInstanceVersion());


    vk::InstanceCreateInfo createInfo;
    createInfo.pApplicationInfo = &appInfo;


    createInfo.enabledExtensionCount = extensionCount;
    createInfo.ppEnabledExtensionNames = extensions;
    instance = vk::raii::Instance(context, createInfo);

    return true;
}

bool ModuleVulkan::createSurface() {
    VkSurfaceKHR rawSurface = VK_NULL_HANDLE;
    if (!SDL_Vulkan_CreateSurface(window, *instance, nullptr, &rawSurface)) {
        LOG_ERROR("VK", "Failed to create Window surface: " + std::string(SDL_GetError()));
        return false;
    }
    surface = vk::raii::SurfaceKHR(instance, rawSurface);
    return true;
}


bool ModuleVulkan::createLogicalDevice() {
    std::vector<const char *> requiredDeviceExtension = {
        vk::KHRSwapchainExtensionName,
    };
    std::vector<vk::QueueFamilyProperties> queueFamilyProperties = physicalDevice.getQueueFamilyProperties();

    // get the first index into queueFamilyProperties which supports both graphics and present
    uint32_t queueIndex = ~0;
    for (uint32_t qfpIndex = 0; qfpIndex < queueFamilyProperties.size(); qfpIndex++) {
        if ((queueFamilyProperties[qfpIndex].queueFlags & vk::QueueFlagBits::eGraphics) &&
            physicalDevice.getSurfaceSupportKHR(qfpIndex, *surface)) {
            // found a queue family that supports both graphics and present
            queueIndex = qfpIndex;
            break;
        }
    }
    if (queueIndex == ~0) {
        LOG_ERROR("VK", "Could not find a queue for graphics and present");
    }

    // query for Vulkan 1.3 features
    vk::StructureChain<vk::PhysicalDeviceFeatures2,
                vk::PhysicalDeviceVulkan11Features,
                vk::PhysicalDeviceVulkan13Features,
                vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT>
            featureChain = {
                {}, // vk::PhysicalDeviceFeatures2
                {.shaderDrawParameters = true}, // vk::PhysicalDeviceVulkan11Features
                {.dynamicRendering = true}, // vk::PhysicalDeviceVulkan13Features
                {.extendedDynamicState = true} // vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT
            };

    // create a Device
    float queuePriority = 0.5f;
    vk::DeviceQueueCreateInfo deviceQueueCreateInfo{
        .queueFamilyIndex = queueIndex, .queueCount = 1, .pQueuePriorities = &queuePriority
    };
    vk::DeviceCreateInfo deviceCreateInfo{
        .pNext = &featureChain.get<vk::PhysicalDeviceFeatures2>(),
        .queueCreateInfoCount = 1,
        .pQueueCreateInfos = &deviceQueueCreateInfo,
        .enabledExtensionCount = static_cast<uint32_t>(requiredDeviceExtension.size()),
        .ppEnabledExtensionNames = requiredDeviceExtension.data()
    };

    device = vk::raii::Device(physicalDevice, deviceCreateInfo);
    queue = vk::raii::Queue(device, queueIndex, 0);

    return true;
}

bool ModuleVulkan::createDevices() {
    auto physicalDevices = instance.enumeratePhysicalDevices();

    if (physicalDevices.empty()) {
        LOG_ERROR("VK", "Failed to find a suitable GPU! No devices met minimum requirements.");
        return false;
    }
    std::multimap<int, vk::raii::PhysicalDevice> candidates;
    for (auto &candidateDevice: physicalDevices) {
        auto deviceProperties = candidateDevice.getProperties();
        auto features = candidateDevice.getFeatures();

        if (!features.geometryShader) continue;

        uint32_t score = 0;
        auto type = deviceProperties.deviceType;
        switch (type) {
            case vk::PhysicalDeviceType::eDiscreteGpu:
                score += 1000;
                break;
            case vk::PhysicalDeviceType::eIntegratedGpu:
                score += 500;
                break;
            case vk::PhysicalDeviceType::eCpu:
            case vk::PhysicalDeviceType::eOther:
                score += 50;
                break;
            case vk::PhysicalDeviceType::eVirtualGpu:
                score += 200;
                break;
        }


        // Maximum possible size of textures affects graphics quality
        score += deviceProperties.limits.maxImageDimension2D / 1000;

        candidates.emplace(score, std::move(candidateDevice));
    }
    // Select the device with the highest score
    // candidates is sorted by score (key), so rbegin() gives us the highest score
    if (!candidates.empty() && candidates.rbegin()->first > 0) {
        physicalDevice = std::move(candidates.rbegin()->second);
    } else {
        LOG_ERROR("VK", "Failed to find a suitable GPU! No devices met minimum requirements.");
        return false;
    }
    return createLogicalDevice();
}

bool ModuleVulkan::createDebugMessenger() { // NOLINT(*-convert-member-functions-to-static)
    if (!enableValidationLayers) {
        return true;
    }

    try {
        // Create debug messenger info
#if defined(__ANDROID__)
        vk::DebugUtilsMessageSeverityFlagsEXT severityFlags(vk::DebugUtilsMessageSeverityFlagBitsEXT::eWarning |
                                                                    vk::DebugUtilsMessageSeverityFlagBitsEXT::eError);
        vk::DebugUtilsMessageTypeFlagsEXT     messageTypeFlags(
            vk::DebugUtilsMessageTypeFlagBitsEXT::eGeneral | vk::DebugUtilsMessageTypeFlagBitsEXT::ePerformance | vk::DebugUtilsMessageTypeFlagBitsEXT::eValidation);
        vk::DebugUtilsMessengerCreateInfoEXT debugUtilsMessengerCreateInfoEXT{
            .messageSeverity = severityFlags,
            .messageType     = messageTypeFlags,
            .pfnUserCallback = &debugCallbackVkRaii
        };
        debugMessenger = instance.createDebugUtilsMessengerEXT(debugUtilsMessengerCreateInfoEXT);
#else
        vk::DebugUtilsMessageSeverityFlagsEXT severityFlags(vk::DebugUtilsMessageSeverityFlagBitsEXT::eWarning |
                                                                    vk::DebugUtilsMessageSeverityFlagBitsEXT::eError);
        vk::DebugUtilsMessageTypeFlagsEXT     messageTypeFlags(
            vk::DebugUtilsMessageTypeFlagBitsEXT::eGeneral | vk::DebugUtilsMessageTypeFlagBitsEXT::ePerformance | vk::DebugUtilsMessageTypeFlagBitsEXT::eValidation);
        vk::DebugUtilsMessengerCreateInfoEXT debugUtilsMessengerCreateInfoEXT{.messageSeverity = severityFlags,
                                                                              .messageType     = messageTypeFlags,
                                                                              .pfnUserCallback = &debugCallbackVkHpp};
        debugMessenger = instance.createDebugUtilsMessengerEXT(debugUtilsMessengerCreateInfoEXT);
#endif
        return true;
    } catch (const std::exception &e) {
        std::cerr << "Failed to set up debug messenger: " << e.what() << std::endl;
        return false;
    }

    return true;
}


vk::SurfaceFormatKHR ModuleVulkan::chooseSwapSurfaceFormat(const std::vector<vk::SurfaceFormatKHR> &availableFormats) {
    assert(!availableFormats.empty());
    const auto formatIt = std::ranges::find_if(
        availableFormats,
        [](const auto &format) {
            return format.format == vk::Format::eR32G32B32A32Sfloat && format.colorSpace ==
                   vk::ColorSpaceKHR::eExtendedSrgbLinearEXT;
        });
    return formatIt != availableFormats.end() ? *formatIt : availableFormats[0];
}

bool ModuleVulkan::createSwapChain() {
    try {
        // Query swap chain support
        vk::SurfaceCapabilitiesKHR surfaceCapabilities = physicalDevice.getSurfaceCapabilitiesKHR(*surface);
        vk::Extent2D swapChainExtent = {
            .width = windowWidth,
            .height = windowHeight,
        };
        auto minImageCount = std::max(3u, surfaceCapabilities.minImageCount);
        if ((surfaceCapabilities.maxImageCount > 0) && (surfaceCapabilities.maxImageCount < minImageCount)) {
            minImageCount = surfaceCapabilities.maxImageCount;
        }

        std::vector<vk::SurfaceFormatKHR> availableFormats = physicalDevice.getSurfaceFormatsKHR(*surface);
        swapChainSurfaceFormat = chooseSwapSurfaceFormat(availableFormats);

        std::vector<vk::PresentModeKHR> availablePresentModes = physicalDevice.getSurfacePresentModesKHR(*surface);

        assert(
            std::ranges::any_of(availablePresentModes, [](auto presentMode) { return presentMode == vk::PresentModeKHR::
                eFifo; }));
        vk::PresentModeKHR presentMode = std::ranges::any_of(availablePresentModes,
                                                             [](const vk::PresentModeKHR value) {
                                                                 return vk::PresentModeKHR::eMailbox == value;
                                                             })
                                             ? vk::PresentModeKHR::eMailbox
                                             : vk::PresentModeKHR::eFifo;

        vk::SwapchainCreateInfoKHR swapChainCreateInfo{
            .surface = *surface,
            .minImageCount = minImageCount,
            .imageFormat = swapChainSurfaceFormat.format,
            .imageColorSpace = swapChainSurfaceFormat.colorSpace,
            .imageExtent = swapChainExtent,
            .imageArrayLayers = 1,
            .imageUsage = vk::ImageUsageFlagBits::eColorAttachment,
            .imageSharingMode = vk::SharingMode::eExclusive,
            .preTransform = surfaceCapabilities.currentTransform,
            .compositeAlpha = vk::CompositeAlphaFlagBitsKHR::eOpaque,
            .presentMode = presentMode,
            .clipped = true
        };

        swapChain = vk::raii::SwapchainKHR(device, swapChainCreateInfo);
        swapChainImages = swapChain.getImages();

        return true;
    } catch (const std::exception &e) {
        LOG_ERROR("VK", "Failed to create swap chain: " +std::string(e.what()));
        return false;
    }
}

bool ModuleVulkan::createImageViews() {
    assert(swapChainImageViews.empty());

    vk::ImageViewCreateInfo imageViewCreateInfo{
        .viewType = vk::ImageViewType::e2D,
        .format = swapChainSurfaceFormat.format,
        .subresourceRange = {vk::ImageAspectFlagBits::eColor, 0, 1, 0, 1}
    };
    for (auto &image: swapChainImages) {
        imageViewCreateInfo.image = image;
        swapChainImageViews.emplace_back(device, imageViewCreateInfo);
    }
}

[[nodiscard]] vk::raii::ShaderModule ModuleVulkan::createShaderModule(const std::vector<char> &code) const {
    vk::ShaderModuleCreateInfo createInfo{
        .codeSize = code.size() * sizeof(char), .pCode = reinterpret_cast<const uint32_t *>(code.data())
    };
    vk::raii::ShaderModule shaderModule{device, createInfo};

    return shaderModule;
}

std::vector<char> ModuleVulkan::readFile(const std::string &filename) {
    std::ifstream file(filename, std::ios::ate | std::ios::binary);
    if (!file.is_open()) {
        throw std::runtime_error("failed to open file!");
    }
    std::vector<char> buffer(file.tellg());
    file.seekg(0, std::ios::beg);
    file.read(buffer.data(), static_cast<std::streamsize>(buffer.size()));
    file.close();
    return buffer;
}

bool ModuleVulkan::createGraphicsPipeline() {
    return true;
}

bool ModuleVulkan::createCommands() {

        vk::CommandPoolCreateInfo poolInfo{.flags            = vk::CommandPoolCreateFlagBits::eResetCommandBuffer,
                                           .queueFamilyIndex = queueIndex};
        commandPool = vk::raii::CommandPool(device, poolInfo);

        commandBuffers.clear();
        vk::CommandBufferAllocateInfo allocInfo{.commandPool = commandPool, .level = vk::CommandBufferLevel::ePrimary, .commandBufferCount = FRAMES_IN_FLIGHT};
        commandBuffers = vk::raii::CommandBuffers(device, allocInfo);

}

bool ModuleVulkan::createSyncObjects() {
    assert(presentCompleteSemaphores.empty() && renderFinishedSemaphores.empty() && inFlightFences.empty());

    for (size_t i = 0; i < swapChainImages.size(); i++)
    {
        renderFinishedSemaphores.emplace_back(device, vk::SemaphoreCreateInfo());
    }

    for (size_t i = 0; i < FRAMES_IN_FLIGHT; i++)
    {
        presentCompleteSemaphores.emplace_back(device, vk::SemaphoreCreateInfo());
        inFlightFences.emplace_back(device, vk::FenceCreateInfo{.flags = vk::FenceCreateFlagBits::eSignaled});
    }
    return true;
}

bool ModuleVulkan::initVulkan() {
    // RAII handles report failures by throwing, so convert those into the bool API.
    try {
        bool ok = createInstance();
        ok = ok && createDebugMessenger();
        ok = ok && createSurface();
        ok = ok && createDevices();
        ok = ok && createSwapChain();
        ok = ok && createImageViews();
        // ok = ok && createGraphicsPipeline();
        ok = ok && createCommands();
        ok = ok && createSyncObjects();

        return ok;
    } catch (const vk::SystemError &e) {
        LOG_ERROR("VK", std::string("Vulkan initialization failed: ") + e.what());
        return false;
    }
}

void ModuleVulkan::resize() {
    int32_t w, h;
    SDL_GetWindowSize(window, &w, &h);
    if (w > 0 && h > 0 && w != static_cast<int32_t>(windowWidth) && h != static_cast<int32_t>(windowHeight)) {
        windowWidth = w;
        windowHeight = h;
        //todo: handle resize swapchain
    }
}
