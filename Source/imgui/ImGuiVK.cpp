#include "ImGuiVK.h"

#include "vk/ModuleVulkan.h"

#include <algorithm>
#include <stdexcept>

#include "Application.h"

namespace {
    [[maybe_unused]] void MainMenuUI() {
        if (ImGui::BeginMainMenuBar()) {
            if (ImGui::BeginMenu("File")) {
                ImGui::EndMenu();
            }
            if (ImGui::BeginMenu("Edit")) {
                if (ImGui::MenuItem("Cut", "Ctrl+X")) {
                }
                if (ImGui::MenuItem("Copy", "Ctrl+C")) {
                }
                if (ImGui::MenuItem("Paste", "Ctrl+V")) {
                }
                ImGui::EndMenu();
            }
            if (ImGui::BeginMenu("Help")) {
                if (ImGui::MenuItem("About")) {
                }
                ImGui::EndMenu();
            }
            ImGui::EndMainMenuBar();
        }
    }
}

ImGuiVK::ImGuiVK() {

    auto vk = app->getModuleVk();

    // Setup Dear ImGui context
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    (void) io;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard; // Enable Keyboard Controls
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad; // Enable Gamepad Controls
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;

    // Setup Dear ImGui style
    ImGui::StyleColorsDark();

    // Setup Platform/Renderer backends
    if (!ImGui_ImplSDL3_InitForVulkan(vk->getWindow())) {
        ImGui::DestroyContext();
        throw std::runtime_error("Failed to initialize the ImGui SDL3 backend");
    }

    ImGui_ImplVulkan_InitInfo initInfo{};
    initInfo.ApiVersion = vk->getInstanceApiVersion();
    initInfo.Instance = static_cast<VkInstance>(vk->getInstance());
    initInfo.PhysicalDevice = static_cast<VkPhysicalDevice>(vk->getPhysicalDevice());
    initInfo.Device = static_cast<VkDevice>(vk->getDevice());
    initInfo.QueueFamily = vk->getQueueIndex();
    initInfo.Queue = static_cast<VkQueue>(*vk->getRaiiQueue());

    // Let the backend create and own the descriptor pool used by the font texture.
    initInfo.DescriptorPool = VK_NULL_HANDLE;
    initInfo.DescriptorPoolSize = IMGUI_IMPL_VULKAN_MINIMUM_IMAGE_SAMPLER_POOL_SIZE;

    // The backend keeps one set of vertex/index buffers per swap chain image.
    const uint32_t imageCount = std::max(2u, vk->getSwapChainImageCount());
    initInfo.MinImageCount = 2;
    initInfo.ImageCount = imageCount;

    initInfo.PipelineInfoMain.MSAASamples = VK_SAMPLE_COUNT_1_BIT;

    VkFormat colorFormat = static_cast<VkFormat>(vk->getSwapChainSurfaceFormat().format);

    if (vk->usesDynamicRendering()) {
        initInfo.UseDynamicRendering = true;
        initInfo.PipelineInfoMain.PipelineRenderingCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO_KHR;
        initInfo.PipelineInfoMain.PipelineRenderingCreateInfo.colorAttachmentCount = 1;
        initInfo.PipelineInfoMain.PipelineRenderingCreateInfo.pColorAttachmentFormats = &colorFormat;
    } else {
        // Vulkan 1.0/1.1 fallback
        initInfo.UseDynamicRendering = false;
        initInfo.PipelineInfoMain.RenderPass = static_cast<VkRenderPass>(vk->getSwapChainRenderPass());
        initInfo.PipelineInfoMain.Subpass = 0;
    }

    if (!ImGui_ImplVulkan_Init(&initInfo)) {
        ImGui_ImplSDL3_Shutdown();
        ImGui::DestroyContext();
        throw std::runtime_error("Failed to initialize the ImGui Vulkan backend");
    }

    // Load Fonts. Dear ImGui falls back to its built-in font, which is what we
    // want here since the engine has to run on every platform.
    io.Fonts->AddFontDefault();
}

ImGuiVK::~ImGuiVK() {
    // The backend destroys buffers and textures that may still be referenced by
    // an in-flight submission.
    auto vk = app->getModuleVk();
    if (vk != nullptr && vk->getDevice() != nullptr) {
        vk->getRaiiDevice().waitIdle();
    }

    ImGui_ImplVulkan_Shutdown();
    ImGui_ImplSDL3_Shutdown();
    ImGui::DestroyContext();
}

void ImGuiVK::startFrame() {
    // imgui new frame
    ImGui_ImplVulkan_NewFrame();
    ImGui_ImplSDL3_NewFrame();

    ImGui::NewFrame();

    //todo: impl
    // MainMenuUI();

}

void ImGuiVK::record(const vk::CommandBuffer commandBuffer) {
    ImGui::Render();

    ImGui_ImplVulkan_RenderDrawData(ImGui::GetDrawData(), static_cast<VkCommandBuffer>(commandBuffer));
}
