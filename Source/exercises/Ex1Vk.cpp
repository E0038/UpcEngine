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

    vk->beginColorPass(commandBuffer,
                       vk::ClearColorValue(std::array<float, 4>{1.0f, 0.0f, 0.0f, 1.0f}));
    vk->endColorPass(commandBuffer);
}
