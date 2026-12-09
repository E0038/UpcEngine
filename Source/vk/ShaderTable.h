#pragma once

#include "Globals.h"
#include "vk/ModuleResources.h"

// Vulkan counterpart of the DX12 ShaderTable. It wraps one vk::DescriptorSet and
// writes the resources the shaders read.
//
// The set itself is owned by ModuleShaderDescriptors' pool, so this class is a
// non-owning handle: it is valid as long as that module (and its pool) is alive.
class ShaderTable {
public:
    ShaderTable() = default;

    ShaderTable(const vk::raii::Device &device, vk::DescriptorSet descriptorSet);

    explicit operator bool() const { return descriptorSet != nullptr; }

    // Generic descriptor writes. The caller chooses the binding, so the same
    // table type works for any shader layout.
    void writeUniformBuffer(uint32_t binding, const ModuleResources::Buffer &buffer,
                            uint32_t arrayElement = 0) const;

    void writeSampledImage(uint32_t binding, const ModuleResources::Texture &texture,
                           uint32_t arrayElement = 0) const;

    void writeSampler(uint32_t binding, vk::Sampler sampler,
                      uint32_t arrayElement = 0) const;

    void writeCombinedImageSampler(uint32_t binding, const ModuleResources::Texture &texture,
                                   vk::Sampler sampler, uint32_t arrayElement = 0) const;

    // Convenience for the separate image + sampler bindings emitted by DXC from
    // HLSL's Texture2D + SamplerState pair. Both descriptors are updated in one
    // vkUpdateDescriptorSets call.
    void writeTextureWithSampler(uint32_t imageBinding, uint32_t samplerBinding,
                                 const ModuleResources::Texture &texture,
                                 vk::Sampler sampler) const;

    // DX12-compatible convenience wrappers.
    void createConstantBufferView(const ModuleResources::Buffer &buffer,
                                  uint32_t binding) const;

    void createTextureShaderResourceView(const ModuleResources::Texture &texture,
                                         vk::Sampler sampler,
                                         uint32_t imageBinding,
                                         uint32_t samplerBinding) const;

    // Replaces the DX12 getGPUHandle(): Vulkan binds the descriptor set directly.
    [[nodiscard]] vk::DescriptorSet getDescriptorSet() const { return descriptorSet; }

private:
    const vk::raii::Device *device = nullptr;
    vk::DescriptorSet descriptorSet = nullptr;
};
