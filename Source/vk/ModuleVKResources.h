#pragma once
#include "Globals.h"
#include "Module.h"

//forward declared, I needed to use the module alot so it made sense to have quick pointer.
class ModuleVulkan;

class ModuleVKResources : public Module {
public:
    //todo: maybe move this a sperated header
    struct Buffer {
        // The memory must be declared before the buffer so the buffer is
        // destroyed (and move-assigned) before the memory it is bound to.
        vk::raii::DeviceMemory memory = nullptr;
        vk::raii::Buffer buffer = nullptr;
        vk::DeviceSize size = 0;
    };

    bool init() override;

    bool cleanUp() override;

    // Host visible/coherent buffer with the data already copied into it.
    Buffer createUploadBuffer(const void *data, size_t size, const char *name = nullptr,
                              vk::BufferUsageFlags usage = vk::BufferUsageFlagBits::eTransferSrc |
                                                          vk::BufferUsageFlagBits::eVertexBuffer) const;

    // Empty host visible/coherent buffer.
    Buffer createEmptyUploadBuffer(size_t size, const char *name = nullptr,
                                   vk::BufferUsageFlags usage = vk::BufferUsageFlagBits::eTransferSrc |
                                                               vk::BufferUsageFlagBits::eVertexBuffer) const;

    // Device local buffer filled through a staging (upload) buffer, like the DX12 counterpart.
    Buffer createDefaultBuffer(const void *data, size_t size, const char *name = nullptr,
                               vk::BufferUsageFlags usage = vk::BufferUsageFlagBits::eVertexBuffer);

    // Empty device local buffer.
    Buffer createEmptyDefaultBuffer(size_t size, const char *name = nullptr,
                                    vk::BufferUsageFlags usage = vk::BufferUsageFlagBits::eVertexBuffer) const;

private:
    Buffer createBuffer(size_t size, vk::BufferUsageFlags usage, vk::MemoryPropertyFlags properties,
                        const char *name) const;

    [[nodiscard]] uint32_t findMemoryType(uint32_t typeBits, vk::MemoryPropertyFlags properties) const;

    void copyBuffer(const Buffer &src, const Buffer &dst, vk::DeviceSize size);

    void setName(vk::ObjectType objectType, uint64_t handle, const char *name) const;

    ModuleVulkan *vk = nullptr;
    vk::raii::CommandPool commandPool = nullptr;
    vk::raii::CommandBuffers commandBuffers = nullptr;
};
