#include "Ex1Vk.h"

#include "Application.h"
#include "vk/ModuleVulkan.h"

bool Ex1Vk::init() {
    if (app->getModuleVk() == nullptr) {
        LOG_ERROR("Ex1Vk", "ModuleVulkan is not available");
        return false;
    }
    return true;
}

void Ex1Vk::render() {
    auto *vk = app->getModuleVk();
    // preRender() acquires the image and opens the command buffer; if it failed
    // (e.g. the swap chain is out of date) there is nothing to record this frame.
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

    // Just red.
    const vk::RenderingAttachmentInfo colorAttachment{
        .imageView = *vk->getCurrentImageView(),
        .imageLayout = vk::ImageLayout::eColorAttachmentOptimal,
        .loadOp = vk::AttachmentLoadOp::eClear,
        .storeOp = vk::AttachmentStoreOp::eStore,
        .clearValue = vk::ClearColorValue(std::array<float, 4>{1.0f, 0.0f, 0.0f, 1.0f})
    };
    const vk::RenderingInfo renderingInfo{
        .renderArea = vk::Rect2D{.offset = {0, 0}, .extent = extent},
        .layerCount = 1,
        .colorAttachmentCount = 1,
        .pColorAttachments = &colorAttachment
    };
    commandBuffer.beginRendering(renderingInfo);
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
