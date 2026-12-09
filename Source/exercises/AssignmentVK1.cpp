#include "AssignmentVK1.h"

#include <cstring>
#include <filesystem>
#include <stdexcept>
#include <vector>

#include "Application.h"
#include "core/ModuleCamera.h"
#include "input/Keyboard.h"
#include "vk/DescriptorLayout.h"
#include "vk/ModuleShaderDescriptors.h"
#include "vk/ModuleSampler.h"
#include "vk/ModuleVulkan.h"
#include "SDL3/SDL_filesystem.h"

namespace {

    // vkdd uses its own column-major math types (vkm), which match glm's memory
    // layout but are a distinct type.
    vkdd::mat4 GLMtoVkddMatrix(const glm::mat4 &m) {
        return vkdd::mat4(
            vkdd::vec4(m[0].x, m[0].y, m[0].z, m[0].w),
            vkdd::vec4(m[1].x, m[1].y, m[1].z, m[1].w),
            vkdd::vec4(m[2].x, m[2].y, m[2].z, m[2].w),
            vkdd::vec4(m[3].x, m[3].y, m[3].z, m[3].w));
    }

    // Ex4PS/Ex4VS binding contract (see the -fvk-bind-register flags in
    constexpr uint32_t Ex4UniformBinding = 0;
    constexpr uint32_t Ex4TextureBinding = 1;
    constexpr uint32_t Ex4SamplerBinding = 2;

    const DescriptorBinding asgiment_bindings[] = {
        {
            .binding = Ex4UniformBinding,
            .type = vk::DescriptorType::eUniformBuffer,
            .count = 1,
            .stages = vk::ShaderStageFlagBits::eVertex
        },
        {
            .binding = Ex4TextureBinding,
            .type = vk::DescriptorType::eSampledImage,
            .count = 1,
            .stages = vk::ShaderStageFlagBits::eFragment
        },
        {
            .binding = Ex4SamplerBinding,
            .type = vk::DescriptorType::eSampler,
            .count = 1,
            .stages = vk::ShaderStageFlagBits::eFragment
        },
    };
}

void AssignmentVK1::createGraphicPipeline(const vk::ShaderModule &vertexShader,
                                          const vk::ShaderModule &pixelShader,
                                          const DescriptorLayout &descriptorLayout) {
    auto *vk3D = app->getModuleVk();
    if (vk3D == nullptr) {
        throw std::runtime_error("ModuleVulkan is not available");
    }

    const vk::DescriptorSetLayout setLayouts[] = {descriptorLayout.get()};
    pipelineLayout = vk::raii::PipelineLayout(vk3D->getRaiiDevice(), vk::PipelineLayoutCreateInfo{
        .setLayoutCount = 1,
        .pSetLayouts = setLayouts
    });

    const vk::PipelineShaderStageCreateInfo shaderStages[] = {
        {
            .stage = vk::ShaderStageFlagBits::eVertex,
            .module = vertexShader,
            .pName = "main"
        },
        {
            .stage = vk::ShaderStageFlagBits::eFragment,
            .module = pixelShader,
            .pName = "main"
        }
    };

    const vk::VertexInputBindingDescription vertexBinding{
        .binding = 0,
        .stride = sizeof(Vertex),
        .inputRate = vk::VertexInputRate::eVertex
    };
    const vk::VertexInputAttributeDescription vertexAttribute{
        .location = 0,
        .binding = 0,
        .format = vk::Format::eR32G32B32Sfloat,
        .offset = 0
    };
    // Ex4VS reads TEXCOORD as a float2, not as a float3.
    const vk::VertexInputAttributeDescription vertexTexCoordAttribute{
        .location = 1,
        .binding = 0,
        .format = vk::Format::eR32G32Sfloat,
        .offset = 12 // 3 floats of position (vec3) come first, then 2 floats of uv
    };
    const vk::VertexInputAttributeDescription vertexAttributes[] = {
        vertexAttribute,
        vertexTexCoordAttribute
    };
    const vk::PipelineVertexInputStateCreateInfo vertexInput{
        .vertexBindingDescriptionCount = 1,
        .pVertexBindingDescriptions = &vertexBinding,
        .vertexAttributeDescriptionCount = 2,
        .pVertexAttributeDescriptions = vertexAttributes
    };

    const vk::PipelineInputAssemblyStateCreateInfo inputAssembly{
        .topology = vk::PrimitiveTopology::eTriangleList
    };

    // Viewport and scissor are dynamic so window resizes need no pipeline rebuild.
    const vk::PipelineViewportStateCreateInfo viewportState{
        .viewportCount = 1,
        .scissorCount = 1
    };
    const vk::DynamicState dynamicStates[] = {
        vk::DynamicState::eViewport,
        vk::DynamicState::eScissor
    };
    const vk::PipelineDynamicStateCreateInfo dynamicState{
        .dynamicStateCount = 2,
        .pDynamicStates = dynamicStates
    };

    const vk::PipelineRasterizationStateCreateInfo rasterizer{
        .depthClampEnable = vk::False,
        .rasterizerDiscardEnable = vk::False,
        .polygonMode = vk::PolygonMode::eFill,
        .cullMode = vk::CullModeFlagBits::eNone,
        .frontFace = vk::FrontFace::eCounterClockwise,
        .depthBiasEnable = vk::False,
        .lineWidth = 1.0f
    };
    const vk::PipelineMultisampleStateCreateInfo multisampling{
        .rasterizationSamples = vk::SampleCountFlagBits::e1,
        .sampleShadingEnable = vk::False,
    };
    const vk::PipelineColorBlendAttachmentState colorBlendAttachment{
        .blendEnable = vk::False,
        .colorWriteMask = vk::ColorComponentFlagBits::eR | vk::ColorComponentFlagBits::eG |
                          vk::ColorComponentFlagBits::eB | vk::ColorComponentFlagBits::eA
    };
    const vk::PipelineColorBlendStateCreateInfo colorBlending{
        .attachmentCount = 1,
        .pAttachments = &colorBlendAttachment
    };

    const vk::Format colorFormat = vk3D->getSwapChainSurfaceFormat().format;
    const vk::PipelineRenderingCreateInfo renderingInfo{
        .colorAttachmentCount = 1,
        .pColorAttachmentFormats = &colorFormat
    };

    const vk::GraphicsPipelineCreateInfo pipelineInfo{
        .pNext = &renderingInfo,
        .stageCount = 2,
        .pStages = shaderStages,
        .pVertexInputState = &vertexInput,
        .pInputAssemblyState = &inputAssembly,
        .pViewportState = &viewportState,
        .pRasterizationState = &rasterizer,
        .pMultisampleState = &multisampling,
        .pColorBlendState = &colorBlending,
        .pDynamicState = &dynamicState,
        .layout = *pipelineLayout
    };

    graphicsPipeline = vk::raii::Pipeline(vk3D->getRaiiDevice(), nullptr, pipelineInfo);
}

void AssignmentVK1::createShadersAndBuffers(ModuleVulkan *vk3D, ModuleResources *resources,
                                            vk::raii::ShaderModule &vertexShader,
                                            vk::raii::ShaderModule &pixelShader) {
#ifdef PLATFORM_ANDROID
    const std::string shaderDir = "shaders/";
#else
    const char *basePath = SDL_GetBasePath();
    const std::string shaderDir = basePath != nullptr ? std::string(basePath) + "shaders/" : "shaders/";
#endif

    const std::vector<char> vertexCode = ModuleVulkan::readFile(shaderDir + "Ex4VS.spv");
    const std::vector<char> pixelCode = ModuleVulkan::readFile(shaderDir + "Ex4PS.spv");

    // Adopt the raw handles returned by createShaderModule so they are destroyed
    // when init() returns (the pipeline no longer needs them after creation).
    vertexShader = vk::raii::ShaderModule(vk3D->getRaiiDevice(), vk3D->createShaderModule(vertexCode));
    pixelShader = vk::raii::ShaderModule(vk3D->getRaiiDevice(), vk3D->createShaderModule(pixelCode));

    Vertex vertexData[6] =
    {
        {.position = glm::vec3(-1.0f, -1.0f, 0.0f), .uv = glm::vec2(-0.2f, 1.2f)},
        {.position = glm::vec3(-1.0f, 1.0f, 0.0f), .uv = glm::vec2(-0.2f, -0.2f)},
        {.position = glm::vec3(1.0f, 1.0f, 0.0f), .uv = glm::vec2(1.2f, -0.2f)},
        {.position = glm::vec3(-1.0f, -1.0f, 0.0f), .uv = glm::vec2(-0.2f, 1.2f)},
        {.position = glm::vec3(1.0f, 1.0f, 0.0f), .uv = glm::vec2(1.2f, -0.2f)},
        {.position = glm::vec3(1.0f, -1.0f, 0.0f), .uv = glm::vec2(1.2f, 1.2f)}
    };
    vertexBuffer = resources->createDefaultBuffer(vertexData, sizeof(vertexData), "Ass1VertexBuffer");
}

bool AssignmentVK1::init() {
    auto *vk3D = app->getModuleVk();
    auto *resources = app->getResource();
    auto *samplers = app->getSamplers();
    auto *descriptors = app->getShaderDescriptors();

    if (vk3D == nullptr || resources == nullptr || samplers == nullptr || descriptors == nullptr) {
        LOG_ERROR("AssignmentVK1", "A required Vulkan module is not available");
        return false;
    }

    try {
        vk::raii::ShaderModule vertexShader = nullptr;
        vk::raii::ShaderModule pixelShader = nullptr;
        createShadersAndBuffers(vk3D, resources, vertexShader, pixelShader);

        descriptorLayout = descriptors->createLayout(asgiment_bindings);
        if (descriptorLayout == nullptr) {
            LOG_ERROR("AssignmentVK1", "Failed to create the descriptor layout");
            return false;
        }

        createGraphicPipeline(*vertexShader, *pixelShader, *descriptorLayout);

        dogTexture = resources->loadTexture(ModuleResources::findAssetPath("Assets/textures/dog.dds"), "dogTexture");
        otherTexture = resources->loadTexture(ModuleResources::findAssetPath("Assets/textures/wood_nomaps.jpg"), "woodTexture");
        if (!dogTexture || !otherTexture) {
            LOG_ERROR("AssignmentVK1", "Failed to load the textures");
            return false;
        }

        for (uint32_t frame = 0; frame < FRAMES_IN_FLIGHT; ++frame) {
            mvpBuffers[frame] = resources->createEmptyUploadBuffer(
                sizeof(glm::mat4), "AssignmentVK1_MVP", vk::BufferUsageFlagBits::eUniformBuffer);
            if (*mvpBuffers[frame].buffer == nullptr) {
                LOG_ERROR("AssignmentVK1", "Failed to create the MVP uniform buffer");
                return false;
            }

            shaderTables[frame] = descriptors->allocTable(*descriptorLayout);
            if (!shaderTables[frame]) {
                LOG_ERROR("AssignmentVK1", "Failed to allocate a descriptor table");
                return false;
            }

            shaderTables[frame].writeUniformBuffer(Ex4UniformBinding, mvpBuffers[frame]);
            shaderTables[frame].writeTextureWithSampler(
                Ex4TextureBinding, Ex4SamplerBinding, dogTexture,
                samplers->getSampler(samplerType));
        }

        // debug drawer equivalent
        vkdd::InitInfo info;
        info.physicalDevice = vk3D->getPhysicalDevice();
        info.device = vk3D->getDevice();
        info.colorFormat = static_cast<VkFormat>(vk3D->getSwapChainSurfaceFormat().format);
        // There is no depth attachment yet, so vkdd must not expect one.
        info.depthFormat = VK_FORMAT_UNDEFINED;
        info.framesInFlight = FRAMES_IN_FLIGHT;
        return dd.init(info);
    } catch (const std::exception &e) {
        LOG_ERROR("AssignmentVK1", "Failed to initialize the exercise: " + std::string(e.what()));
        return false;
    }
}

void AssignmentVK1::ImguiOptions() {
    ImGui::SetNextWindowSize(ImVec2(250, 150), ImGuiCond_FirstUseEver);
    ImGui::Begin("Texture Options");
    ImGui::Checkbox("Show grid", &showGrid);
    ImGui::Checkbox("Show axis", &showAxis);
    ImGui::Combo("Sampler", &samplerType, "Linear/Wrap\0Point/Wrap\0Linear/Clamp\0Point/Clamp\0",
                 ModuleSampler::SampleTypes::MAX_SAMPLERS);
    ImGui::Combo("Texture", &selectedTexture, "Dog\0Wood(no mipmaps)\0", 2);
    ImGui::End();
}

void AssignmentVK1::render() {
    auto *vk = app->getModuleVk();
    if (vk == nullptr || !vk->isFrameActive()) {
        return;
    }

    auto *camera = app->getCamera();
    auto *samplers = app->getSamplers();
    if (camera == nullptr || samplers == nullptr) {
        return;
    }

    ImguiOptions();

    const uint32_t frame = vk->getCurrentFrameIndex();

    const glm::mat4 model = glm::mat4(1.0f);
    const glm::mat4 view = camera->getViewMatrix();
    const glm::mat4 proj = camera->getPerspectiveProjection();
    // GLM's explicit is column-major and the SPIR-V does mvp * position.
    const glm::mat4 mvp = proj * view * model;

    if (samplerType < 0 || samplerType >= ModuleSampler::SampleTypes::MAX_SAMPLERS) {
        samplerType = ModuleSampler::SampleTypes::LINEAR_WRAP;
    }

    const ModuleResources::Texture &texture = selectedTexture == 0 ? dogTexture : otherTexture;

    // The fence for this frame-in-flight has been waited on, so it is safe to
    // rewrite this table and this UBO.
    shaderTables[frame].writeTextureWithSampler(Ex4TextureBinding, Ex4SamplerBinding,
                                                texture, samplers->getSampler(samplerType));

    void *mapped = mvpBuffers[frame].memory.mapMemory(0, sizeof(glm::mat4));
    std::memcpy(mapped, &mvp, sizeof(glm::mat4));
    mvpBuffers[frame].memory.unmapMemory();

    vk::raii::CommandBuffer &commandBuffer = vk->getCommandBuffer();
    const vk::Image image = vk->getCurrentImage();
    const vk::Extent2D extent = vk->getSwapChainExtent();

    const glm::mat4 viewProj = proj * view;
    dd.reset();
    if (showGrid) {
        dd.grid(-10.0f, 10.0f, 0.0f, 1.0f, vkdd::GRAY);
    }
    if (showAxis) {
        auto axisTransform = glm::mat4(1.0f);
        axisTransform[3] = glm::vec4(-1.0f, -1.0f, 0.0f, 1.0f);
        dd.axisTriad(GLMtoVkddMatrix(axisTransform), 0.1f);
    }
    dd.update(static_cast<VkCommandBuffer>(*commandBuffer));

    const vk::ImageSubresourceRange subresourceRange{vk::ImageAspectFlagBits::eColor, 0, 1, 0, 1};

    // Swap chain image -> color attachment, same as the DX12 PRESENT -> RENDER_TARGET barrier.
    vk::ImageMemoryBarrier barrier{
        .srcAccessMask = {},
        .dstAccessMask = vk::AccessFlagBits::eColorAttachmentWrite,
        .oldLayout = vk::ImageLayout::eUndefined,
        .newLayout = vk::ImageLayout::eColorAttachmentOptimal,
        .image = image,
        .subresourceRange = subresourceRange
    };
    commandBuffer.pipelineBarrier(vk::PipelineStageFlagBits::eTopOfPipe,
                                  vk::PipelineStageFlagBits::eColorAttachmentOutput,
                                  {}, {}, {}, barrier);

    const vk::RenderingAttachmentInfo colorAttachment{
        .imageView = *vk->getCurrentImageView(),
        .imageLayout = vk::ImageLayout::eColorAttachmentOptimal,
        .loadOp = vk::AttachmentLoadOp::eClear,
        .storeOp = vk::AttachmentStoreOp::eStore,
        .clearValue = vk::ClearColorValue(std::array<float, 4>{0.2f, 0.2f, 0.2f, 1.0f})
    };
    const vk::RenderingInfo renderingInfo{
        .renderArea = vk::Rect2D{.offset = {0, 0}, .extent = extent},
        .layerCount = 1,
        .colorAttachmentCount = 1,
        .pColorAttachments = &colorAttachment
    };
    commandBuffer.beginRendering(renderingInfo);

    commandBuffer.bindPipeline(vk::PipelineBindPoint::eGraphics, *graphicsPipeline);

    const vk::Viewport viewport{
        .x = 0.0f,
        .y = static_cast<float>(extent.height),
        .width = static_cast<float>(extent.width),
        .height = -static_cast<float>(extent.height),
        .minDepth = 0.0f,
        .maxDepth = 1.0f
    };
    commandBuffer.setViewport(0, viewport);

    const vk::Rect2D scissor{
        .offset = {0, 0},
        .extent = extent
    };
    commandBuffer.setScissor(0, scissor);

    const vk::Buffer vertexBuffers[] = {*vertexBuffer.buffer};
    constexpr vk::DeviceSize offsets[] = {0};
    commandBuffer.bindVertexBuffers(0, vertexBuffers, offsets);

    const vk::DescriptorSet descriptorSets[] = {shaderTables[frame].getDescriptorSet()};
    commandBuffer.bindDescriptorSets(vk::PipelineBindPoint::eGraphics, *pipelineLayout, 0,
                                     descriptorSets, nullptr);

    commandBuffer.draw(6, 1, 0, 0);

    // debug draw
    dd.draw(GLMtoVkddMatrix(viewProj), static_cast<VkCommandBuffer>(*commandBuffer),
            VkExtent2D{extent.width, extent.height});

    // imgui
    vk->getImgui()->record(*commandBuffer);

    commandBuffer.endRendering();

    // Color attachment -> present, same as the DX12 RENDER_TARGET -> PRESENT barrier.
    barrier.srcAccessMask = vk::AccessFlagBits::eColorAttachmentWrite;
    barrier.dstAccessMask = {};
    barrier.oldLayout = vk::ImageLayout::eColorAttachmentOptimal;
    barrier.newLayout = vk::ImageLayout::ePresentSrcKHR;
    commandBuffer.pipelineBarrier(vk::PipelineStageFlagBits::eColorAttachmentOutput,
                                  vk::PipelineStageFlagBits::eBottomOfPipe,
                                  {}, {}, {}, barrier);
}

void AssignmentVK1::update() {
    if (Keyboard::Get().GetState().F) {
        if (auto *camera = app->getCamera()) {
            camera->moveAt(glm::vec3(0.0f, 5.0f, 5.0f));
        }
    }
}

bool AssignmentVK1::cleanUp() {
    auto *vk = app->getModuleVk();
    vk->getRaiiDevice().waitIdle();

    dd.shutdown();

    // Destroy the pipeline first: it references the descriptor set layout owned
    // by ModuleShaderDescriptors, which is cleaned up after this module.
    graphicsPipeline.clear();
    pipelineLayout.clear();
    descriptorLayout = nullptr;

    for (auto &buffer: mvpBuffers) {
        buffer.buffer.clear();
        buffer.memory.clear();
    }

    vertexBuffer.buffer.clear();
    vertexBuffer.memory.clear();

    dogTexture.imageView.clear();
    dogTexture.image.clear();
    dogTexture.memory.clear();

    otherTexture.imageView.clear();
    otherTexture.image.clear();
    otherTexture.memory.clear();

    return true;
}
