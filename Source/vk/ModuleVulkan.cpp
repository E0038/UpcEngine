#include "Globals.h"
#include "ModuleVulkan.h"

#include <algorithm>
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

    swapChainImageViews.clear();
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
    // Request 1.4, but never more than what the installed loader actually supports.
    appInfo.apiVersion = std::min(vk::ApiVersion14, context.enumerateInstanceVersion());

    vk::InstanceCreateInfo createInfo;
    createInfo.pApplicationInfo = &appInfo;
    createInfo.enabledExtensionCount = static_cast<uint32_t>(extensions.size());
    createInfo.ppEnabledExtensionNames = extensions.data();
    if (validationEnabled) {
        createInfo.enabledLayerCount = static_cast<uint32_t>(validationLayers.size());
        createInfo.ppEnabledLayerNames = validationLayers.data();
    }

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

    const uint32_t deviceApiVersion = physicalDevice.getProperties().apiVersion;
    const bool supportsVulkan13 = deviceApiVersion >= VK_API_VERSION_1_3;

    float queuePriority = 0.5f;
    vk::DeviceQueueCreateInfo deviceQueueCreateInfo{
        .queueFamilyIndex = queueIndex, .queueCount = 1, .pQueuePriorities = &queuePriority
    };

    if (supportsVulkan13) {
        // query for Vulkan 1.3 features
        vk::StructureChain<vk::PhysicalDeviceFeatures2,
                    vk::PhysicalDeviceVulkan11Features,
                    vk::PhysicalDeviceVulkan13Features>
                featureChain = {
                    {}, // vk::PhysicalDeviceFeatures2
                    {.shaderDrawParameters = true}, // vk::PhysicalDeviceVulkan11Features
                    {.dynamicRendering = true} // vk::PhysicalDeviceVulkan13Features
                };

        vk::DeviceCreateInfo deviceCreateInfo{
            .pNext = &featureChain.get<vk::PhysicalDeviceFeatures2>(),
            .queueCreateInfoCount = 1,
            .pQueueCreateInfos = &deviceQueueCreateInfo,
            .enabledExtensionCount = static_cast<uint32_t>(requiredDeviceExtension.size()),
            .ppEnabledExtensionNames = requiredDeviceExtension.data()
        };

        device = vk::raii::Device(physicalDevice, deviceCreateInfo);
    } else {
        const bool hasDynamicRenderingExt = std::ranges::any_of(
            availableDeviceExtensions, [](const vk::ExtensionProperties &extension) {
                return std::string_view(extension.extensionName.data()) == vk::KHRDynamicRenderingExtensionName;
            });
        if (!hasDynamicRenderingExt) {
            LOG_ERROR("VK", "Physical device supports neither Vulkan 1.3 nor VK_KHR_dynamic_rendering");
            return false;
        }
        requiredDeviceExtension.push_back(vk::KHRDynamicRenderingExtensionName);

        vk::StructureChain<vk::PhysicalDeviceFeatures2,
                    vk::PhysicalDeviceDynamicRenderingFeaturesKHR>
                featureChain = {
                    {},
                    {.dynamicRendering = true}
                };

        vk::DeviceCreateInfo deviceCreateInfo{
            .pNext = &featureChain.get<vk::PhysicalDeviceFeatures2>(),
            .queueCreateInfoCount = 1,
            .pQueueCreateInfos = &deviceQueueCreateInfo,
            .enabledExtensionCount = static_cast<uint32_t>(requiredDeviceExtension.size()),
            .ppEnabledExtensionNames = requiredDeviceExtension.data()
        };

        device = vk::raii::Device(physicalDevice, deviceCreateInfo);
    }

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

#ifndef PLATFORM_ANDROID
        if (!features.geometryShader) continue;
#endif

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

    // No frame must be in flight while the swap chain and its image views are replaced.
    device.waitIdle();
    swapChainImageViews.clear();
    renderFinishedSemaphores.clear();
    swapChain.clear();

    if (!createSwapChain() || !createImageViews()) {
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
