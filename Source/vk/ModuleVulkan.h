#pragma once

#include "Globals.h"
#include "Module.h"
const std::vector<char const *> validationLayers = {"VK_LAYER_KHRONOS_validation"};
#ifdef NDEBUG
constexpr bool enableValidationLayers = false;
#else
constexpr bool enableValidationLayers = true;
#endif


class ModuleVulkan : public Module {
public:
    ModuleVulkan();

    bool cleanUp() override;

    bool init() override;

    void preRender() override;

    void render() override;

    void postRender() override;

    void resize();


    // void initCommandPool();

    [[nodiscard]] vk::Instance getInstance() const { return instance; };
    [[nodiscard]] vk::Device getDevice() const { return device; };
    [[nodiscard]] vk::PhysicalDevice getPhysicalDevice() const { return physicalDevice; };
    [[nodiscard]] SDL_Window *getWindow() const { return window; };

    /*
    vk::Queue *getQueue() const;

    vk::CommandPool *getCommandPool() const;

    vk::DescriptorPool *getDescriptorPool() const;
    vk::DescriptorSetLayout *getDescriptorSetLayout() const;
    vk::PipelineLayout *getPipelineLayout() const;
    vk::Pipeline *getPipeline() const;
    vk::RenderPass *getRenderPass() const;
    vk::Framebuffer *getFramebuffer() const;
    vk::Semaphore *getSemaphore() const;
    vk::Fence *getFence() const;
    vk::CommandBuffer *getCommandBuffer() const;*/

private:
    bool initWindow();

    bool createInstance();
    bool createSurface();
    bool createDevices();

    bool createDebugMessenger();

    bool initVulkan();

    vk::raii::Context context;
    vk::Instance instance = nullptr;
    VkSurfaceKHR surface = nullptr;
    vk::raii::DebugUtilsMessengerEXT debugMessenger = nullptr;
    vk::PhysicalDevice physicalDevice = nullptr;
    vk::Device device = nullptr;
    uint32_t queueIndex = ~0;
    vk::raii::Queue queue = nullptr;
    vk::raii::SwapchainKHR swapChain = nullptr;
    std::vector<vk::Image> swapChainImages;
    vk::raii::PipelineLayout pipelineLayout = nullptr;
    vk::raii::Pipeline graphicsPipeline = nullptr;

    vk::raii::CommandPool commandPool = nullptr;
    vk::raii::CommandBuffer commandBuffer = nullptr;

    vk::raii::Semaphore presentCompleteSemaphore = nullptr;
    vk::raii::Semaphore renderFinishedSemaphore = nullptr;
    vk::raii::Fence drawFence = nullptr;

    //default initial size
    int windowWidth = 980;
    int windowHeight = 720;

    SDL_Window *window = nullptr;
};
