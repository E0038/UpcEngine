#include "AssignmentVK1.h"

#include "Application.h"
#include "input/Keyboard.h"
#include "SDL3/SDL_filesystem.h"
#include "vk/ModuleVulkan.h"
#include "vkdd/vkdd.h"

void AssignmentVK1::createGraphicPipeline(const vk::ShaderModule &vertexShader, const vk::ShaderModule &pixelShader) {
    //this is so versorse, I wonder if there is a better ways to implemented ...
    auto vk3D = app->getModuleVk();
    pipelineLayout = vk::raii::PipelineLayout(vk3D->getRaiiDevice(), vk::PipelineLayoutCreateInfo{});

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
    const vk::VertexInputAttributeDescription vertexColorAttribute{
        .location = 1,
        .binding = 0,
        .format = vk::Format::eR32G32B32Sfloat,
        .offset = 12 // 3 floats of position (vec3) come first, then 3 floats of color
    };
    const vk::VertexInputAttributeDescription vertexAttributes[] = {
        vertexAttribute,
        vertexColorAttribute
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

void AssignmentVK1::createShadersAndBuffers(ModuleVulkan *vk3D, ModuleVKResources *resources,
                                            vk::ShaderModule &vertexShader, vk::ShaderModule &pixelShader) {
    const char *basePath = SDL_GetBasePath();
    const std::string shaderDir = basePath != nullptr ? std::string(basePath) + "shaders/" : "shaders/";

    const std::vector<char> vertexCode = ModuleVulkan::readFile(shaderDir + "Ex4VS.spv");
    const std::vector<char> pixelCode = ModuleVulkan::readFile(shaderDir + "Ex4PS.spv");

    vertexShader = vk3D->createShaderModule(vertexCode);
    pixelShader = vk3D->createShaderModule(pixelCode);

    Vertex vertexData[6] =
    {
        {.position = Vector3(-1.0f, -1.0f, 0.0f), .uv = Vector2(-0.2f, 1.2f)},
        {.position = Vector3(-1.0f, 1.0f, 0.0f), .uv = Vector2(-0.2f, -0.2f)},
        {.position = Vector3(1.0f, 1.0f, 0.0f), .uv = Vector2(1.2f, -0.2f)},
        {.position = Vector3(-1.0f, -1.0f, 0.0f), .uv = Vector2(-0.2f, 1.2f)},
        {.position = Vector3(1.0f, 1.0f, 0.0f), .uv = Vector2(1.2f, -0.2f)},
        {.position = Vector3(1.0f, -1.0f, 0.0f), .uv = Vector2(1.2f, 1.2f)}
    };
    vertexBuffer = resources->createDefaultBuffer(vertexData, sizeof(vertexData), "Ass1VertexBuffer");
}

bool AssignmentVK1::init() {
    auto *vk3D = app->getModuleVk();
    auto *resources = app->getVKResource();
    if (vk3D == nullptr || resources == nullptr) {
        LOG_ERROR("Ex2Vk", "ModuleVulkan or ModuleVKResources is not available");
        return false;
    }

    try {
        // Resolve the shaders relative to the executable.
        vk::ShaderModule vertexShader;
        vk::ShaderModule pixelShader;
        createShadersAndBuffers(vk3D, resources, vertexShader, pixelShader);

        createGraphicPipeline(vertexShader, pixelShader);
        //debug drawer equivalent
        vkdd::InitInfo info;
        info.physicalDevice = vk3D->getPhysicalDevice();
        info.device = vk3D->getDevice();

        info.colorFormat = static_cast<VkFormat>(vk3D->getSwapChainSurfaceFormat().format);
        // your dynamic-rendering color format
        info.depthFormat = static_cast<VkFormat>(vk3D->getSwapChainSurfaceFormat().format);
        // or VK_FORMAT_UNDEFINED for no depth
        info.framesInFlight = FRAMES_IN_FLIGHT; // match your in-flight count
        return dd.init(info);
    } catch (const std::exception &e) {
        LOG_ERROR("AssignmentVK1", "Failed to initialize the exercise: " + std::string(e.what()));
        return false;
    }
}

void AssignmentVK1::render() {
    auto *vk = app->getModuleVk();

    if (vk == nullptr || !vk->isFrameActive()) {
        return;
    }

    vk::raii::CommandBuffer &commandBuffer = vk->getCommandBuffer();
    const vk::Image image = vk->getCurrentImage();
    const vk::Extent2D extent = vk->getSwapChainExtent();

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
    commandBuffer.draw(6, 1, 0, 0);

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
    bool f_pressed = Keyboard::Get().GetState().F;

    if (f_pressed) {
        LOG_DEBUG("AS1", "F Press but i did not finish the camera miration yet ;(");
        // auto camera = app->getCamera();
        // camera->moveAt(Vector3(0, 5.0f, 5.0f));
    }
}

bool AssignmentVK1::cleanUp() {
    //fixme: custom buffer struc for VK are not ref counted So I have release them manually.
    vertexBuffer.buffer.release();
    vertexBuffer.memory.release();
    return true;
}
