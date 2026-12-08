#pragma once
#include "Globals.h"
#include "Module.h"
#include "imgui/ImGuiVK.h"
#include "SDL3/SDL_video.h"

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

    void recreateSwapChain();

    // void initCommandPool();

    [[nodiscard]] vk::Instance getInstance() const { return *instance; }
    [[nodiscard]] vk::Device getDevice() const { return *device; }
    [[nodiscard]] vk::PhysicalDevice getPhysicalDevice() const { return *physicalDevice; }
    [[nodiscard]] vk::raii::Device &getRaiiDevice() { return device; }
    [[nodiscard]] vk::raii::PhysicalDevice &getRaiiPhysicalDevice() { return physicalDevice; }
    [[nodiscard]] vk::raii::Queue &getRaiiQueue() { return queue; }
    [[nodiscard]] uint32_t getQueueIndex() const { return queueIndex; }
    [[nodiscard]] vk::SurfaceFormatKHR getSwapChainSurfaceFormat() const { return swapChainSurfaceFormat; }
    [[nodiscard]] bool isValidationEnabled() const { return validationEnabled; }
    [[nodiscard]] bool isDebugUtilsEnabled() const { return debugUtilsEnabled; }
    [[nodiscard]] SDL_Window *getWindow() const { return window; }

    [[nodiscard]] vk::ShaderModule createShaderModule(const std::vector<char> &code) const;

    [[nodiscard]] ImGuiVK * getImgui() const { return imGui;};

    [[nodiscard]] static std::vector<char> readFile(const std::string &filename);

    [[nodiscard]] vk::raii::Queue getQueue() const { return queue; }
    [[nodiscard]] vk::CommandPool getCommandPool() const { return commandPool;};
    // [[nodiscard]] vk::raii::DescriptorSetLayout getDescriptorSetLayout() const { return  ;};
    // [[nodiscard]] vk::raii::PipelineLayout getPipelineLayout() const { return pipelineLayout ;};
    // [[nodiscard]] vk::raii::Pipeline getPipeline() const { return  pipeline;};
    // [[nodiscard]] vk::raii::RenderPass getRenderPass() const { return  ;};
    // [[nodiscard]] vk::raii::Framebuffer getFramebuffer() const { return  ;};
    // [[nodiscard]] vk::raii::Semaphore getSemaphore() const { return  ;};
    [[nodiscard]] vk::Fence getFence() const { return  inFlightFences[currentFrameIndex];};
    [[nodiscard]] vk::raii::CommandBuffer &getCommandBuffer() { return commandBuffers[currentFrameIndex]; };

    // Frame accessors
    // its own draw commands between preRender() and postRender().
    [[nodiscard]] uint32_t getCurrentImageIndex() const { return currentImageIndex; }
    [[nodiscard]] vk::Image getCurrentImage() const { return swapChainImages[currentImageIndex]; }
    [[nodiscard]] vk::raii::ImageView &getCurrentImageView() { return swapChainImageViews[currentImageIndex]; }
    [[nodiscard]] vk::Extent2D getSwapChainExtent() const { return swapChainExtent; }
    [[nodiscard]] uint32_t getSwapChainImageCount() const { return static_cast<uint32_t>(swapChainImages.size()); }
    [[nodiscard]] bool isFrameActive() const { return frameActive; }
    [[nodiscard]] uint32_t getCurrentFrameIndex() const { return currentFrameIndex; }
    [[nodiscard]] uint32_t getWindowWidth() const { return windowWidth; }
    [[nodiscard]] uint32_t getWindowHeight() const { return windowHeight; }


private:
    bool initWindow();

    bool createInstance();

    bool createSurface();

    bool createLogicalDevice();

    bool createDevices();

    bool createDebugMessenger();

    static vk::SurfaceFormatKHR chooseSwapSurfaceFormat(const std::vector<vk::SurfaceFormatKHR> &avail_format);

    bool createSwapChain();

    bool createImageViews();

    bool createCommands();

    bool createSyncObjects();

    bool initVulkan();

    vk::raii::Context context;
    vk::raii::Instance instance = nullptr;
    vk::raii::SurfaceKHR surface = nullptr;
    vk::raii::DebugUtilsMessengerEXT debugMessenger = nullptr;
    vk::raii::PhysicalDevice physicalDevice = nullptr;
    vk::raii::Device device = nullptr;
    vk::raii::Queue queue = nullptr;
    vk::raii::SwapchainKHR swapChain = nullptr;
    std::vector<vk::Image> swapChainImages;
    vk::raii::PipelineLayout pipelineLayout = nullptr;
    vk::raii::Pipeline graphicsPipeline = nullptr;
    vk::raii::CommandPool commandPool = nullptr;

    vk::raii::Semaphore presentCompleteSemaphore = nullptr;
    vk::raii::Semaphore renderFinishedSemaphore = nullptr;
    vk::raii::Fence drawFence = nullptr;
    std::vector<vk::raii::ImageView> swapChainImageViews;
    std::vector<vk::raii::CommandBuffer> commandBuffers;

    std::vector<vk::raii::Semaphore> presentCompleteSemaphores;
    std::vector<vk::raii::Semaphore> renderFinishedSemaphores;
    std::vector<vk::raii::Fence> inFlightFences;
    uint32_t currentFrameIndex = 0;
    uint32_t lastCompletedFrame=0;
    uint32_t currentImageIndex = 0;
    bool frameActive = false;
    bool validationEnabled = enableValidationLayers;
    bool debugUtilsEnabled = false;

    //default initial size
    uint32_t windowWidth = 980;
    uint32_t windowHeight = 720;
    uint32_t queueIndex = ~0u;

    SDL_Window *window = nullptr;
    vk::SurfaceFormatKHR swapChainSurfaceFormat;
    vk::Extent2D swapChainExtent{};
    ImGuiVK* imGui = nullptr;
};
