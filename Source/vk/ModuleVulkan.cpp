#include "Globals.h"
#include "ModuleVulkan.h"

#include <algorithm>
#include <cstdlib>
#include <limits>
#include <map>
#include <string_view>
#include <utility>
#include <vulkan/vulkan.hpp>

#include "Application.h"
#include "core/ModuleCamera.h"
#include "SDL3/SDL_init.h"
#include "SDL3/SDL_iostream.h"
#include "SDL3/SDL_vulkan.h"

namespace {
    std::string formatVersion(uint32_t version) {
        return std::to_string(VK_VERSION_MAJOR(version)) + "." +
               std::to_string(VK_VERSION_MINOR(version)) + "." +
               std::to_string(VK_VERSION_PATCH(version));
    }

    bool hasExtension(const std::vector<vk::ExtensionProperties> &extensions, const char *name) {
        return std::ranges::any_of(extensions, [name](const vk::ExtensionProperties &extension) {
            return std::string_view(extension.extensionName.data()) == name;
        });
    }
}

ModuleVulkan::ModuleVulkan() {
}

// Vulkan-Hpp style debug callback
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
    // Wait until the GPU is done with every submitted frame before destroying
    // the objects those submissions reference.
    device.waitIdle();
    delete imGui; // free imgui before or imgui will not be able to free its vk references
    imGui =nullptr;

    // Framebuffers reference the image views and the render pass, so destroy
    // them first (in that order).
    swapChainFramebuffers.clear();
    swapChainImageViews.clear();
    swapChainRenderPass.clear();
    swapChain.clear();
    commandBuffers.clear();
    commandPool.clear();
    surface.clear();

    // The surface must be destroyed before the window it was created from.
    SDL_DestroyWindow(window);
    window = nullptr;

    return true;
}

bool ModuleVulkan::init() {
    bool ok = initWindow();
    ok = ok && initVulkan();
    imGui = new ImGuiVK();

    return ok;
}

void ModuleVulkan::preRender() {
    frameActive = false;
    if (*device == nullptr || *swapChain == nullptr) {
        return;
    }

    // Wait until the previous frame that used this slot has finished.
    const vk::Result fenceResult = device.waitForFences(*inFlightFences[currentFrameIndex], vk::True, UINT64_MAX);
    if (fenceResult != vk::Result::eSuccess) {
        LOG_ERROR("VK", "Failed to wait for the in flight fence");
        return;
    }

    uint32_t imageIndex = 0;
    try {
        auto [result, acquiredImageIndex] =
                swapChain.acquireNextImage(UINT64_MAX, *presentCompleteSemaphores[currentFrameIndex]);
        if (result != vk::Result::eSuccess && result != vk::Result::eSuboptimalKHR) {
            LOG_ERROR("VK", "Failed to acquire the next swap chain image");
            return;
        }
        imageIndex = acquiredImageIndex;
    } catch (const vk::OutOfDateKHRError &) {
        recreateSwapChain();
        return;
    }

    currentImageIndex = imageIndex;

    // Reset the fence only when we are actually going to submit work.
    device.resetFences(*inFlightFences[currentFrameIndex]);

    auto &commandBuffer = commandBuffers[currentFrameIndex];
    commandBuffer.reset();
    commandBuffer.begin(vk::CommandBufferBeginInfo{
        .flags = vk::CommandBufferUsageFlagBits::eOneTimeSubmit
    });

    frameActive = true;
    if (imGui != nullptr) {
        imGui->startFrame();
    }
}

void ModuleVulkan::render() {
}

void ModuleVulkan::postRender() {
    if (!frameActive) {
        return;
    }
    frameActive = false;

    auto &commandBuffer = commandBuffers[currentFrameIndex];
    commandBuffer.end();

    vk::PipelineStageFlags waitDestinationStageMask(vk::PipelineStageFlagBits::eColorAttachmentOutput);
    const vk::Semaphore waitSemaphore = *presentCompleteSemaphores[currentFrameIndex];
    const vk::Semaphore signalSemaphore = *renderFinishedSemaphores[currentImageIndex];

    const vk::SubmitInfo submitInfo{
        .waitSemaphoreCount = 1,
        .pWaitSemaphores = &waitSemaphore,
        .pWaitDstStageMask = &waitDestinationStageMask,
        .commandBufferCount = 1,
        .pCommandBuffers = &*commandBuffer,
        .signalSemaphoreCount = 1,
        .pSignalSemaphores = &signalSemaphore
    };
    queue.submit(submitInfo, *inFlightFences[currentFrameIndex]);

    const vk::PresentInfoKHR presentInfo{
        .waitSemaphoreCount = 1,
        .pWaitSemaphores = &signalSemaphore,
        .swapchainCount = 1,
        .pSwapchains = &*swapChain,
        .pImageIndices = &currentImageIndex
    };

    vk::Result result = vk::Result::eSuccess;
    try {
        result = queue.presentKHR(presentInfo);
    } catch (const vk::OutOfDateKHRError &) {
        recreateSwapChain();
        return;
    }

    if (result == vk::Result::eSuboptimalKHR || result == vk::Result::eErrorOutOfDateKHR) {
        recreateSwapChain();
        return;
    }
    if (result != vk::Result::eSuccess) {
        LOG_ERROR("VK", "Failed to present the swap chain image");
        return;
    }

    currentFrameIndex = (currentFrameIndex + 1) % FRAMES_IN_FLIGHT;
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

    int pixelW = 0;
    int pixelH = 0;
    if (SDL_GetWindowSizeInPixels(window, &pixelW, &pixelH) && pixelW > 0 && pixelH > 0) {
        windowWidth = static_cast<uint32_t>(pixelW);
        windowHeight = static_cast<uint32_t>(pixelH);
    }
    return true;
}

bool ModuleVulkan::createInstance() {
    uint32_t extensionCount = 0;
    const char *const *sdlExtensions = SDL_Vulkan_GetInstanceExtensions(&extensionCount);
    if (!sdlExtensions) {
        LOG_ERROR("VK", "Failed to get required Vulkan instance extensions: " + std::string(SDL_GetError()));
        return false;
    }

    std::vector<const char *> extensions(sdlExtensions, sdlExtensions + extensionCount);

    if (validationEnabled) {
        const bool layerAvailable = std::ranges::any_of(
            context.enumerateInstanceLayerProperties(), [](const vk::LayerProperties &layer) {
                return std::string_view(layer.layerName.data()) == "VK_LAYER_KHRONOS_validation";
            });
        const bool debugUtilsAvailable = std::ranges::any_of(
            context.enumerateInstanceExtensionProperties(), [](const vk::ExtensionProperties &extension) {
                return std::string_view(extension.extensionName.data()) == vk::EXTDebugUtilsExtensionName;
            });

        const bool alreadyEnabled = std::ranges::any_of(extensions, [](const char *name) {
            return std::string_view(name) == vk::EXTDebugUtilsExtensionName;
        });
        if (!layerAvailable || !debugUtilsAvailable) {
            LOG_WARNING("VK", "Validation layer or VK_EXT_debug_utils is not available, disabling validation");
            validationEnabled = false;
        } else if (!alreadyEnabled) {
            // vkCreateDebugUtilsMessengerEXT is only loaded when this extension is enabled.
            extensions.push_back(vk::EXTDebugUtilsExtensionName);
        }
    }

    vk::ApplicationInfo appInfo = {};
    appInfo.pApplicationName = APP_NAME;
    appInfo.applicationVersion = VK_MAKE_VERSION(APP_VERSION_MAJOR, APP_VERSION_MINOR, APP_VERSION_PATCH);
    appInfo.pEngineName = ENGINE_NAME;
    appInfo.engineVersion = VK_MAKE_VERSION(APP_VERSION_MAJOR, APP_VERSION_MINOR, APP_VERSION_PATCH);
    // The instance version is only the ceiling the loader can provide; every
    // physical device still reports its own version. Cap the request at 1.3
    // (the highest level this engine uses) and never ask for more than the
    // installed loader supports. On a 1.1 device this resolves to 1.1.
    uint32_t loaderVersion = VK_API_VERSION_1_0;
    const auto enumerateInstanceVersion = reinterpret_cast<PFN_vkEnumerateInstanceVersion>(
        vkGetInstanceProcAddr(nullptr, "vkEnumerateInstanceVersion"));
    if (enumerateInstanceVersion != nullptr) {
        enumerateInstanceVersion(&loaderVersion);
    }
    instanceApiVersion = std::min(static_cast<uint32_t>(VK_API_VERSION_1_3), loaderVersion);
    appInfo.apiVersion = instanceApiVersion;

    vk::InstanceCreateInfo createInfo;
    createInfo.pApplicationInfo = &appInfo;
    createInfo.enabledExtensionCount = static_cast<uint32_t>(extensions.size());
    createInfo.ppEnabledExtensionNames = extensions.data();
    if (validationEnabled) {
        createInfo.enabledLayerCount = static_cast<uint32_t>(validationLayers.size());
        createInfo.ppEnabledLayerNames = validationLayers.data();
    }

    instance = vk::raii::Instance(context, createInfo);

    LOG_INFO("VK", "Instance created with Vulkan " + formatVersion(instanceApiVersion) +
                   " (loader " + formatVersion(loaderVersion) + ")");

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

    const auto availableDeviceExtensions = physicalDevice.enumerateDeviceExtensionProperties();

    // Device level debug utils are only needed to name objects, but the function
    // pointers are only valid when the extension is enabled on the device too.
    if (validationEnabled) {
        const bool debugUtilsSupported = std::ranges::any_of(
            availableDeviceExtensions, [](const vk::ExtensionProperties &extension) {
                return std::string_view(extension.extensionName.data()) == vk::EXTDebugUtilsExtensionName;
            });
        if (debugUtilsSupported) {
            requiredDeviceExtension.push_back(vk::EXTDebugUtilsExtensionName);
            debugUtilsEnabled = true;
        }
    }

    std::vector<vk::QueueFamilyProperties> queueFamilyProperties = physicalDevice.getQueueFamilyProperties();

    // get the first index into queueFamilyProperties which supports both graphics and present
    queueIndex = ~0;
    for (uint32_t qfpIndex = 0; qfpIndex < queueFamilyProperties.size(); qfpIndex++) {
        if ((queueFamilyProperties[qfpIndex].queueFlags & vk::QueueFlagBits::eGraphics) &&
            physicalDevice.getSurfaceSupportKHR(qfpIndex, *surface)) {
            // found a queue family that supports both graphics and present
            queueIndex = qfpIndex;
            break;
        }
    }
    if (queueIndex == ~0u) {
        LOG_ERROR("VK", "Could not find a queue for graphics and present");
        return false;
    }

    const vk::PhysicalDeviceProperties properties = physicalDevice.getProperties();
    deviceApiVersion = properties.apiVersion;
    dynamicRenderingMode = detectDynamicRenderingMode(physicalDevice, properties, availableDeviceExtensions);

    // Only enable the extension when we are actually going to use it. On a 1.3
    // device the core entry points are used instead.
    if (dynamicRenderingMode == DynamicRenderingMode::Extension) {
        requiredDeviceExtension.push_back(vk::KHRDynamicRenderingExtensionName);
    }

    float queuePriority = 0.5f;
    vk::DeviceQueueCreateInfo deviceQueueCreateInfo{
        .queueFamilyIndex = queueIndex, .queueCount = 1, .pQueuePriorities = &queuePriority
    };

    // Request only the features selected by the rendering path. The engine does
    // not need shaderDrawParameters (no shader uses SV_VertexID/InstanceID) or
    // any other optional 1.1 feature, so leaving them disabled keeps the 1.1
    // floor as wide as possible.
    vk::PhysicalDeviceFeatures2 features2{};
    vk::PhysicalDeviceVulkan13Features features13{};
    vk::PhysicalDeviceDynamicRenderingFeaturesKHR dynamicRenderingFeaturesKHR{};

    if (dynamicRenderingMode == DynamicRenderingMode::Core) {
        features13.dynamicRendering = vk::True;
        features2.pNext = &features13;
    } else if (dynamicRenderingMode == DynamicRenderingMode::Extension) {
        dynamicRenderingFeaturesKHR.dynamicRendering = vk::True;
        features2.pNext = &dynamicRenderingFeaturesKHR;
    }

    vk::DeviceCreateInfo deviceCreateInfo{
        .pNext = dynamicRenderingMode == DynamicRenderingMode::RenderPass ? nullptr : &features2,
        .queueCreateInfoCount = 1,
        .pQueueCreateInfos = &deviceQueueCreateInfo,
        .enabledExtensionCount = static_cast<uint32_t>(requiredDeviceExtension.size()),
        .ppEnabledExtensionNames = requiredDeviceExtension.data()
    };

    device = vk::raii::Device(physicalDevice, deviceCreateInfo);

    queue = vk::raii::Queue(device, queueIndex, 0);

    const char *renderingPathName = "render pass fallback (Vulkan 1.0/1.1)";
    if (dynamicRenderingMode == DynamicRenderingMode::Core) {
        renderingPathName = "Vulkan 1.3 core dynamic rendering";
    } else if (dynamicRenderingMode == DynamicRenderingMode::Extension) {
        renderingPathName = "VK_KHR_dynamic_rendering";
    }

    LOG_INFO("VK", "Using device '" + std::string(properties.deviceName.data()) +
                   "' (Vulkan " + formatVersion(deviceApiVersion) +
                   ", driver " + std::to_string(properties.driverVersion) + ")");
    LOG_INFO("VK", std::string("Rendering path: ") + renderingPathName);

    return true;
}

ModuleVulkan::DynamicRenderingMode ModuleVulkan::detectDynamicRenderingMode(
    const vk::raii::PhysicalDevice &physicalDevice,
    const vk::PhysicalDeviceProperties &properties,
    const std::vector<vk::ExtensionProperties> &extensions) {
    // Optional test hook: force the 1.1 render pass path on a newer desktop so
    // the fallback can be validated without an old phone.
    if (std::getenv("ENGINE_VK_FORCE_RENDER_PASS") != nullptr) {
        return DynamicRenderingMode::RenderPass;
    }

    if (properties.apiVersion >= VK_API_VERSION_1_3) {
        auto features = physicalDevice.getFeatures2<
            vk::PhysicalDeviceFeatures2, vk::PhysicalDeviceVulkan13Features>();
        if (features.template get<vk::PhysicalDeviceVulkan13Features>().dynamicRendering) {
            return DynamicRenderingMode::Core;
        }
    }

    if (hasExtension(extensions, vk::KHRDynamicRenderingExtensionName)) {
        auto features = physicalDevice.getFeatures2<
            vk::PhysicalDeviceFeatures2, vk::PhysicalDeviceDynamicRenderingFeaturesKHR>();
        if (features.template get<vk::PhysicalDeviceDynamicRenderingFeaturesKHR>().dynamicRendering) {
            return DynamicRenderingMode::Extension;
        }
    }

    return DynamicRenderingMode::RenderPass;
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
        const std::string deviceName = deviceProperties.deviceName.data();

        // 1.1 is the engine floor. Anything older cannot run the render pass
        // fallback with the layouts/features this renderer relies on.
        if (deviceProperties.apiVersion < VK_API_VERSION_1_1) {
            LOG_WARNING("VK", "Skipping '" + deviceName + "': Vulkan " +
                              formatVersion(deviceProperties.apiVersion) + " (1.1 is required)");
            continue;
        }

        const auto deviceExtensions = candidateDevice.enumerateDeviceExtensionProperties();
        if (!hasExtension(deviceExtensions, vk::KHRSwapchainExtensionName)) {
            LOG_WARNING("VK", "Skipping '" + deviceName + "': VK_KHR_swapchain is not available");
            continue;
        }

        // Geometry shaders are not used by any shader. Some desktop GPUs expose
        // them while many mobile GPUs do not, so only use it as a scoring bonus.
        auto features = candidateDevice.getFeatures();

        uint32_t score = 0;
        if (features.geometryShader) {
            score += 100;
        }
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
    if (!validationEnabled) {
        return true;
    }

    try {
        vk::DebugUtilsMessageSeverityFlagsEXT severityFlags(vk::DebugUtilsMessageSeverityFlagBitsEXT::eWarning |
                                                            vk::DebugUtilsMessageSeverityFlagBitsEXT::eError);
        vk::DebugUtilsMessageTypeFlagsEXT messageTypeFlags(
            vk::DebugUtilsMessageTypeFlagBitsEXT::eGeneral | vk::DebugUtilsMessageTypeFlagBitsEXT::ePerformance |
            vk::DebugUtilsMessageTypeFlagBitsEXT::eValidation);
        vk::DebugUtilsMessengerCreateInfoEXT debugUtilsMessengerCreateInfoEXT{
            .messageSeverity = severityFlags,
            .messageType = messageTypeFlags,
            .pfnUserCallback = &debugCallbackVkHpp
        };
        debugMessenger = instance.createDebugUtilsMessengerEXT(debugUtilsMessengerCreateInfoEXT);
        return true;
    } catch (const std::exception &e) {
        LOG_ERROR("VK", "Failed to set up debug messenger: " + std::string(e.what()));
        return false;
    }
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

        // If currentExtent is not UINT32_MAX the surface dictates the size (e.g. Wayland).
        vk::Extent2D extent = surfaceCapabilities.currentExtent;
        if (extent.width == std::numeric_limits<uint32_t>::max()) {
            extent.width = std::clamp(windowWidth, surfaceCapabilities.minImageExtent.width,
                                      surfaceCapabilities.maxImageExtent.width);
            extent.height = std::clamp(windowHeight, surfaceCapabilities.minImageExtent.height,
                                       surfaceCapabilities.maxImageExtent.height);
        }
        swapChainExtent = extent;
        windowWidth = extent.width;
        windowHeight = extent.height;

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

        vk::CompositeAlphaFlagBitsKHR compositeAlpha = vk::CompositeAlphaFlagBitsKHR::eOpaque;
        const vk::CompositeAlphaFlagBitsKHR candidateAlphas[] = {
            vk::CompositeAlphaFlagBitsKHR::eOpaque,
            vk::CompositeAlphaFlagBitsKHR::eInherit,
            vk::CompositeAlphaFlagBitsKHR::ePreMultiplied,
            vk::CompositeAlphaFlagBitsKHR::ePostMultiplied,
        };
        for (const auto candidate : candidateAlphas) {
            if (surfaceCapabilities.supportedCompositeAlpha & candidate) {
                compositeAlpha = candidate;
                break;
            }
        }

        vk::SwapchainCreateInfoKHR swapChainCreateInfo{
            .surface = *surface,
            .minImageCount = minImageCount,
            .imageFormat = swapChainSurfaceFormat.format,
            .imageColorSpace = swapChainSurfaceFormat.colorSpace,
            .imageExtent = extent,
            .imageArrayLayers = 1,
            .imageUsage = vk::ImageUsageFlagBits::eColorAttachment,
            .imageSharingMode = vk::SharingMode::eExclusive,
            .preTransform = surfaceCapabilities.currentTransform,
            .compositeAlpha = compositeAlpha,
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
    return true;
}

bool ModuleVulkan::createRenderPass() {
    if (dynamicRenderingMode != DynamicRenderingMode::RenderPass) {
        return true;
    }

    // Reuse the render pass when the swap chain format did not change. The
    // format is normally fixed for the lifetime of a surface, and keeping the
    // same object keeps already-created pipelines (including ImGui's) valid.
    if (swapChainRenderPass != nullptr && renderPassFormat == swapChainSurfaceFormat.format) {
        return true;
    }

    if (swapChainRenderPass != nullptr) {
        LOG_WARNING("VK", "Swap chain format changed (" + std::to_string(static_cast<int>(renderPassFormat)) +
                          " -> " + std::to_string(static_cast<int>(swapChainSurfaceFormat.format)) +
                          "); rebuilding the render pass. Pipelines must be recreated.");
        swapChainRenderPass.clear();
    }

    try {
        const vk::AttachmentDescription colorAttachment{
            .format = swapChainSurfaceFormat.format,
            .samples = vk::SampleCountFlagBits::e1,
            .loadOp = vk::AttachmentLoadOp::eClear,
            .storeOp = vk::AttachmentStoreOp::eStore,
            .stencilLoadOp = vk::AttachmentLoadOp::eDontCare,
            .stencilStoreOp = vk::AttachmentStoreOp::eDontCare,
            .initialLayout = vk::ImageLayout::eUndefined,
            .finalLayout = vk::ImageLayout::ePresentSrcKHR
        };

        const vk::AttachmentReference colorReference{
            .attachment = 0,
            .layout = vk::ImageLayout::eColorAttachmentOptimal
        };

        const vk::SubpassDescription subpass{
            .pipelineBindPoint = vk::PipelineBindPoint::eGraphics,
            .colorAttachmentCount = 1,
            .pColorAttachments = &colorReference
        };

        // The render pass performs the swap chain image layout transitions.
        // This dependency makes the colour writes visible to presentation.
        const vk::SubpassDependency dependency{
            .srcSubpass = VK_SUBPASS_EXTERNAL,
            .dstSubpass = 0,
            .srcStageMask = vk::PipelineStageFlagBits::eColorAttachmentOutput,
            .dstStageMask = vk::PipelineStageFlagBits::eColorAttachmentOutput,
            .srcAccessMask = {},
            .dstAccessMask = vk::AccessFlagBits::eColorAttachmentWrite
        };

        swapChainRenderPass = vk::raii::RenderPass(device, vk::RenderPassCreateInfo{
            .attachmentCount = 1,
            .pAttachments = &colorAttachment,
            .subpassCount = 1,
            .pSubpasses = &subpass,
            .dependencyCount = 1,
            .pDependencies = &dependency
        });
        renderPassFormat = swapChainSurfaceFormat.format;

        LOG_INFO("VK", "Created render pass fallback for swap chain format " +
                       std::to_string(static_cast<int>(renderPassFormat)));
        return true;
    } catch (const std::exception &e) {
        LOG_ERROR("VK", "Failed to create the render pass: " + std::string(e.what()));
        return false;
    }
}

bool ModuleVulkan::createFramebuffers() {
    if (dynamicRenderingMode != DynamicRenderingMode::RenderPass) {
        return true;
    }

    try {
        swapChainFramebuffers.clear();
        swapChainFramebuffers.reserve(swapChainImageViews.size());
        for (const auto &imageView: swapChainImageViews) {
            const vk::ImageView attachments[] = {*imageView};
            swapChainFramebuffers.emplace_back(device, vk::FramebufferCreateInfo{
                .renderPass = *swapChainRenderPass,
                .attachmentCount = 1,
                .pAttachments = attachments,
                .width = swapChainExtent.width,
                .height = swapChainExtent.height,
                .layers = 1
            });
        }
        return true;
    } catch (const std::exception &e) {
        LOG_ERROR("VK", "Failed to create swap chain framebuffers: " + std::string(e.what()));
        return false;
    }
}

void ModuleVulkan::beginColorPass(const vk::raii::CommandBuffer &commandBuffer, vk::ClearColorValue clearColor) {
    const vk::Rect2D renderArea{.offset = {0, 0}, .extent = swapChainExtent};

    if (usesDynamicRendering()) {
        const vk::ImageSubresourceRange subresourceRange{
            vk::ImageAspectFlagBits::eColor, 0, 1, 0, 1
        };
        const vk::ImageMemoryBarrier toColorAttachment{
            .srcAccessMask = {},
            .dstAccessMask = vk::AccessFlagBits::eColorAttachmentWrite,
            .oldLayout = vk::ImageLayout::eUndefined,
            .newLayout = vk::ImageLayout::eColorAttachmentOptimal,
            .image = swapChainImages[currentImageIndex],
            .subresourceRange = subresourceRange
        };
        commandBuffer.pipelineBarrier(vk::PipelineStageFlagBits::eTopOfPipe,
                                      vk::PipelineStageFlagBits::eColorAttachmentOutput,
                                      {}, {}, {}, toColorAttachment);

        const vk::RenderingAttachmentInfo colorAttachment{
            .imageView = *swapChainImageViews[currentImageIndex],
            .imageLayout = vk::ImageLayout::eColorAttachmentOptimal,
            .loadOp = vk::AttachmentLoadOp::eClear,
            .storeOp = vk::AttachmentStoreOp::eStore,
            .clearValue = clearColor
        };
        const vk::RenderingInfo renderingInfo{
            .renderArea = renderArea,
            .layerCount = 1,
            .colorAttachmentCount = 1,
            .pColorAttachments = &colorAttachment
        };

        if (dynamicRenderingMode == DynamicRenderingMode::Core) {
            commandBuffer.beginRendering(renderingInfo);
        } else {
            // VK_KHR_dynamic_rendering doesn't promise the core (1.3) entry
            // point on a 1.1 driver, so use the KHR one explicitly.
            commandBuffer.beginRenderingKHR(renderingInfo);
        }
        return;
    }

    vk::ClearValue clearValue{};
    clearValue.color = clearColor;
    commandBuffer.beginRenderPass(vk::RenderPassBeginInfo{
        .renderPass = *swapChainRenderPass,
        .framebuffer = *swapChainFramebuffers[currentImageIndex],
        .renderArea = renderArea,
        .clearValueCount = 1,
        .pClearValues = &clearValue
    }, vk::SubpassContents::eInline);
}

void ModuleVulkan::endColorPass(const vk::raii::CommandBuffer &commandBuffer) {
    if (!usesDynamicRendering()) {
        // The render pass finalLayout handles the transition to present.
        commandBuffer.endRenderPass();
        return;
    }

    if (dynamicRenderingMode == DynamicRenderingMode::Core) {
        commandBuffer.endRendering();
    } else {
        commandBuffer.endRenderingKHR();
    }

    const vk::ImageSubresourceRange subresourceRange{
        vk::ImageAspectFlagBits::eColor, 0, 1, 0, 1
    };
    const vk::ImageMemoryBarrier toPresent{
        .srcAccessMask = vk::AccessFlagBits::eColorAttachmentWrite,
        .dstAccessMask = {},
        .oldLayout = vk::ImageLayout::eColorAttachmentOptimal,
        .newLayout = vk::ImageLayout::ePresentSrcKHR,
        .image = swapChainImages[currentImageIndex],
        .subresourceRange = subresourceRange
    };
    commandBuffer.pipelineBarrier(vk::PipelineStageFlagBits::eColorAttachmentOutput,
                                  vk::PipelineStageFlagBits::eBottomOfPipe,
                                  {}, {}, {}, toPresent);
}

[[nodiscard]] vk::ShaderModule ModuleVulkan::createShaderModule(const std::vector<char> &code) const {
    vk::ShaderModuleCreateInfo createInfo{
        .codeSize = code.size() * sizeof(char), .pCode = reinterpret_cast<const uint32_t *>(code.data())
    };
    // Return the raw handle (releasing the RAII wrapper's ownership) instead of the
    // owning vk::raii::ShaderModule temporary. Assigning a vk::raii::ShaderModule to a
    // vk::ShaderModule destroys the module as soon as the temporary goes out of scope.
    return vk::raii::ShaderModule{device, createInfo}.release();
}

std::vector<char> ModuleVulkan::readFile(const std::string &filename) {
    size_t dataSize = 0;
    void *data = SDL_LoadFile(filename.c_str(), &dataSize);
    if (data == nullptr) {
        throw std::runtime_error("failed to open file '" + filename + "': " + SDL_GetError());
    }
    const auto *bytes = static_cast<const char *>(data);
    std::vector<char> buffer(bytes, bytes + dataSize);
    SDL_free(data);
    return buffer;
}


bool ModuleVulkan::createCommands() {
    vk::CommandPoolCreateInfo poolInfo{
        .flags = vk::CommandPoolCreateFlagBits::eResetCommandBuffer,
        .queueFamilyIndex = queueIndex
    };
    commandPool = vk::raii::CommandPool(device, poolInfo);

    commandBuffers.clear();
    vk::CommandBufferAllocateInfo allocInfo{
        .commandPool = commandPool, .level = vk::CommandBufferLevel::ePrimary, .commandBufferCount = FRAMES_IN_FLIGHT
    };
    commandBuffers = vk::raii::CommandBuffers(device, allocInfo);

    return true;
}

bool ModuleVulkan::createSyncObjects() {
    assert(presentCompleteSemaphores.empty() && renderFinishedSemaphores.empty() && inFlightFences.empty());

    for (size_t i = 0; i < swapChainImages.size(); i++) {
        renderFinishedSemaphores.emplace_back(device, vk::SemaphoreCreateInfo());
    }

    for (size_t i = 0; i < FRAMES_IN_FLIGHT; i++) {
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

        // Only the 1.0/1.1 fallback needs these;
        if (dynamicRenderingMode == DynamicRenderingMode::RenderPass) {
            ok = ok && createRenderPass();
            ok = ok && createFramebuffers();
        }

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
    SDL_GetWindowSizeInPixels(window, &w, &h);
    if (w > 0 && h > 0 && (w != static_cast<int32_t>(windowWidth) || h != static_cast<int32_t>(windowHeight))) {
        windowWidth = w;
        windowHeight = h;
        recreateSwapChain();
    }
}

void ModuleVulkan::recreateSwapChain() {
    int32_t w, h;
    SDL_GetWindowSizeInPixels(window, &w, &h);
    if (w <= 0 || h <= 0) {
        return;
    }

    windowWidth = static_cast<uint32_t>(w);
    windowHeight = static_cast<uint32_t>(h);

    // No frame must be in flight while the swap chain, its image views and the
    // fallback framebuffers are replaced.
    device.waitIdle();
    swapChainFramebuffers.clear();
    swapChainImageViews.clear();
    renderFinishedSemaphores.clear();
    swapChain.clear();

    if (!createSwapChain() || !createImageViews() || !createRenderPass() || !createFramebuffers()) {
        return;
    }

    if (auto *camera = app->getCamera()) {
        camera->onResize(windowWidth, windowHeight);
    }

    // Render-finished semaphores are indexed by swap chain image.
    renderFinishedSemaphores.reserve(swapChainImages.size());
    for (size_t i = 0; i < swapChainImages.size(); ++i) {
        renderFinishedSemaphores.emplace_back(device, vk::SemaphoreCreateInfo());
    }

    currentFrameIndex = 0;
}
