#include "ModuleVKResources.h"

#include <cstring>
#include <stdexcept>

#include "Application.h"
#include "ModuleVulkan.h"

bool ModuleVKResources::init() {
    vk = app->getModuleVk();
    if (vk == nullptr) {
        LOG_ERROR("VK", "ModuleVulkan is not available");
        return false;
    }

    try {
        commandPool = vk::raii::CommandPool(vk->getRaiiDevice(), vk::CommandPoolCreateInfo{
            .flags = vk::CommandPoolCreateFlagBits::eResetCommandBuffer,
            .queueFamilyIndex = vk->getQueueIndex()
        });
        commandBuffers = vk::raii::CommandBuffers(vk->getRaiiDevice(), vk::CommandBufferAllocateInfo{
            .commandPool = *commandPool,
            .level = vk::CommandBufferLevel::ePrimary,
            .commandBufferCount = 1
        });
        return true;
    } catch (const std::exception &e) {
        LOG_ERROR("VK", "Failed to initialize Vulkan resources: " + std::string(e.what()));
        return false;
    }
}

bool ModuleVKResources::cleanUp() {
    // The command buffers must not be freed while the GPU is still using them.
    if (vk != nullptr && *vk->getRaiiDevice() != nullptr) {
        vk->getRaiiQueue().waitIdle();
        commandBuffers.clear();
        commandPool.clear();
    }
    return true;
}

ModuleVKResources::Buffer ModuleVKResources::createUploadBuffer(const void *data, size_t size,
                                                                const char *name,
                                                                vk::BufferUsageFlags usage) const {
    if (data == nullptr || size == 0) {
        LOG_ERROR("VK", "createUploadBuffer called with no data");
        return {};
    }

    Buffer buffer = createEmptyUploadBuffer(size, name, usage);

    void *mapped = buffer.memory.mapMemory(0, size);
    std::memcpy(mapped, data, size);
    buffer.memory.unmapMemory();

    return buffer;
}

ModuleVKResources::Buffer ModuleVKResources::createEmptyUploadBuffer(size_t size, const char *name,
                                                                    vk::BufferUsageFlags usage) const {
    return createBuffer(size, usage, vk::MemoryPropertyFlagBits::eHostVisible |
                                    vk::MemoryPropertyFlagBits::eHostCoherent, name);
}

ModuleVKResources::Buffer ModuleVKResources::createDefaultBuffer(const void *data, size_t size,
                                                                 const char *name,
                                                                 vk::BufferUsageFlags usage) {
    if (data == nullptr || size == 0) {
        LOG_ERROR("VK", "createDefaultBuffer called with no data");
        return {};
    }

    Buffer defaultBuffer = createEmptyDefaultBuffer(size, name, usage);

    // Staging buffer
    Buffer stagingBuffer = createUploadBuffer(data, size, "tmp_upload_buffer",vk::BufferUsageFlagBits::eTransferSrc);

    copyBuffer(stagingBuffer, defaultBuffer, size);

    return defaultBuffer;
}

ModuleVKResources::Buffer ModuleVKResources::createEmptyDefaultBuffer(size_t size, const char *name,
                                                                      vk::BufferUsageFlags usage) const {
    return createBuffer(size, usage | vk::BufferUsageFlagBits::eTransferDst,
                        vk::MemoryPropertyFlagBits::eDeviceLocal, name);
}

ModuleVKResources::Buffer ModuleVKResources::createBuffer(size_t size, vk::BufferUsageFlags usage,
                                                          vk::MemoryPropertyFlags properties,
                                                          const char *name) const {
    if (size == 0) {
        LOG_ERROR("VK", "createBuffer called with size 0");
        return {};
    }

    vk::raii::Buffer buffer(vk->getRaiiDevice(), vk::BufferCreateInfo{
        .size = size,
        .usage = usage,
        .sharingMode = vk::SharingMode::eExclusive
    });

    const vk::MemoryRequirements requirements = buffer.getMemoryRequirements();
    vk::raii::DeviceMemory memory(vk->getRaiiDevice(), vk::MemoryAllocateInfo{
        .allocationSize = requirements.size,
        .memoryTypeIndex = findMemoryType(requirements.memoryTypeBits, properties)
    });
    buffer.bindMemory(*memory, 0);

    Buffer result{
        .memory = std::move(memory),
        .buffer = std::move(buffer),
        .size = static_cast<vk::DeviceSize>(size)
    };

    setName(vk::ObjectType::eBuffer,
            reinterpret_cast<uint64_t>(static_cast<VkBuffer>(*result.buffer)), name);

    return result;
}

uint32_t ModuleVKResources::findMemoryType(uint32_t typeBits, vk::MemoryPropertyFlags properties) const {
    const vk::PhysicalDeviceMemoryProperties memoryProperties = vk->getRaiiPhysicalDevice().getMemoryProperties();

    for (uint32_t i = 0; i < memoryProperties.memoryTypeCount; ++i) {
        if ((typeBits & (1u << i)) &&
            (memoryProperties.memoryTypes[i].propertyFlags & properties) == properties) {
            return i;
        }
    }

    throw std::runtime_error("failed to find a suitable memory type");
}

void ModuleVKResources::copyBuffer(const Buffer &src, const Buffer &dst, vk::DeviceSize size) {
    vk::raii::CommandBuffer &commandBuffer = commandBuffers.front();
    commandBuffer.reset();
    commandBuffer.begin(vk::CommandBufferBeginInfo{
        .flags = vk::CommandBufferUsageFlagBits::eOneTimeSubmit
    });

    commandBuffer.copyBuffer(*src.buffer, *dst.buffer, vk::BufferCopy{
        .srcOffset = 0,
        .dstOffset = 0,
        .size = size
    });

    // Make the transfer writes visible to whatever reads the buffer next.
    const vk::BufferMemoryBarrier barrier{
        .srcAccessMask = vk::AccessFlagBits::eTransferWrite,
        .dstAccessMask = vk::AccessFlagBits::eMemoryRead,
        .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .buffer = *dst.buffer,
        .offset = 0,
        .size = VK_WHOLE_SIZE
    };
    commandBuffer.pipelineBarrier(vk::PipelineStageFlagBits::eTransfer,
                                  vk::PipelineStageFlagBits::eAllCommands,
                                  {}, {}, barrier, {});

    commandBuffer.end();

    vk->getRaiiQueue().submit(vk::SubmitInfo{
        .commandBufferCount = 1,
        .pCommandBuffers = &*commandBuffer
    });
    vk->getRaiiQueue().waitIdle();
}

void ModuleVKResources::setName(vk::ObjectType objectType, uint64_t handle, const char *name) const {
    if (name == nullptr || !vk->isDebugUtilsEnabled()) {
        return;
    }

    try {
        vk->getRaiiDevice().setDebugUtilsObjectNameEXT(vk::DebugUtilsObjectNameInfoEXT{
            .objectType = objectType,
            .objectHandle = handle,
            .pObjectName = name
        });
    } catch (const vk::SystemError &e) {
        // ignore errors if debug information fails to write, is no critical
        LOG_WARNING("VK", "Failed to name Vulkan object: " + std::string(e.what()));
    }
}
