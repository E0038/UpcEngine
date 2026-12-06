#include "Globals.h"
#include "ModuleVulkan.h"

#include <map>
#include <vulkan/vulkan.hpp>

#include "Application.h"

ModuleVulkan::ModuleVulkan() {
}

bool ModuleVulkan::cleanUp() {
    if (window != nullptr) {
        SDL_DestroyWindow(window);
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
        LOG_ERROR("Failed to initialize SDL: " + std::string(SDL_GetError()), "SDL");
        return false;
    }

    LOG_INFO("SDL initialized successfully", "SDL");

    // Check if Vulkan is supported
    if (ok = ok && SDL_Vulkan_LoadLibrary(nullptr); !ok) {
        LOG_ERROR("Failed to load Vulkan library: " + std::string(SDL_GetError()), "SDL");
        return false;
    }

    LOG_INFO("Vulkan library loaded successfully", "SDL");

    // Create window
    window = SDL_CreateWindow(
        ENGINE_NAME,
        windowWidth, windowHeight,
        SDL_WINDOW_VULKAN | SDL_WINDOW_RESIZABLE
    );

    if (!window) {
        LOG_ERROR("Failed to create SDL window: " + std::string(SDL_GetError()), "SDL");
        return false;
    }
    return true;
}

bool ModuleVulkan::createInstance() {
    uint32_t extensionCount = 0;
    const char *const*extensions = SDL_Vulkan_GetInstanceExtensions(&extensionCount);
    if (!extensions) {
        return false;
    }
    vk::ApplicationInfo appInfo = {};
    appInfo.pApplicationName = APP_NAME;
    appInfo.applicationVersion = VK_MAKE_VERSION(APP_VERSION_MAJOR, APP_VERSION_MINOR, APP_VERSION_PATCH);
    appInfo.pEngineName = ENGINE_NAME;
    appInfo.engineVersion = VK_MAKE_VERSION(APP_VERSION_MAJOR, APP_VERSION_MINOR, APP_VERSION_PATCH);
    appInfo.apiVersion = vk::ApiVersion14;


    vk::InstanceCreateInfo createInfo;
    createInfo.pApplicationInfo = &appInfo;

    createInfo.enabledExtensionCount = extensionCount;
    createInfo.ppEnabledExtensionNames = extensions;
    instance = vk::raii::Instance(context, createInfo);

    return true;
}

bool ModuleVulkan::createSurface() {
    bool ok = SDL_Vulkan_CreateSurface(window, instance, nullptr, &surface);
    if (!ok) {
        LOG_ERROR("SDL", "Failed to create Window surface: " + std::string(SDL_GetError()));
    }
    return ok;
}


//ignore this warning for this method
bool ModuleVulkan::createDevices() {
    auto physicalDevices = instance.enumeratePhysicalDevices();

    if (physicalDevices.empty()) {
        LOG_ERROR("VK", "Failed to find a suitable GPU! No devices met minimum requirements.");
        return false;
    }
    std::multimap<int, vk::PhysicalDevice> candidates;
    for (const auto &candidateDevice: physicalDevices) {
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

        candidates.insert(std::make_pair(score, candidateDevice));
    }
    // Select the device with the highest score
    // candidates is sorted by score (key), so rbegin() gives us the highest score
    if (!candidates.empty() && candidates.rbegin()->first > 0) {
        physicalDevice = candidates.rbegin()->second;
    } else {
        LOG_ERROR("VK", "Failed to find a suitable GPU! No devices met minimum requirements.");
        return false;
    }
    std::vector<const char*> requiredDeviceExtension = {
        vk::KHRSwapchainExtensionName,
    };

    VkDeviceCreateInfo createInfo{};
    createInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    createInfo.pEnabledFeatures = physicalDevice.getFeatures();
    createInfo.enabledExtensionCount = static_cast<uint32_t>(requiredDeviceExtension.size());
    createInfo.ppEnabledExtensionNames = requiredDeviceExtension.data();

    device = physicalDevice.createDevice(createInfo);

    return true;
}

bool ModuleVulkan::createDebugMessenger() { // NOLINT(*-convert-member-functions-to-static)
    //todo finish
    // vk::DebugUtilsMessageSeverityFlagsEXT severityFlags(vk::DebugUtilsMessageSeverityFlagBitsEXT::eWarning |
    //                                                 vk::DebugUtilsMessageSeverityFlagBitsEXT::eError);
    // vk::DebugUtilsMessageTypeFlagsEXT     messageTypeFlags(
    //         vk::DebugUtilsMessageTypeFlagBitsEXT::eGeneral | vk::DebugUtilsMessageTypeFlagBitsEXT::ePerformance | vk::DebugUtilsMessageTypeFlagBitsEXT::eValidation);
    // vk::DebugUtilsMessengerCreateInfoEXT debugUtilsMessengerCreateInfoEXT{.messageSeverity = severityFlags,
    //                                                                       .messageType     = messageTypeFlags,
    //                                                                       .pfnUserCallback = &debugCallback};
    // debugMessenger = instance.createDebugUtilsMessengerEXT( debugUtilsMessengerCreateInfoEXT );
    return true;
}


bool ModuleVulkan::initVulkan() {
    bool ok = true;
    ok = ok && createInstance();
    ok = ok && createDebugMessenger();
    ok = ok && createSurface();
    ok = ok && createDevices();
    // ok = ok && createSwapChain();
    // ok = ok && createSwapChain();

    return ok;
}

void ModuleVulkan::resize() {
    SDL_GetWindowSize(window, &windowWidth, &windowHeight);
    //todo: resize swap and buffers
}
