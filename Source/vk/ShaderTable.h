#pragma once

#include "Globals.h"
#include "vk/ModuleResources.h"
#include "vk/ModuleShaderDescriptors.h"

// Vulkan counterpart of the DX12 ShaderTable. It wraps one vk::DescriptorSet and
// writes the resources that the Ex4 shaders read.
//
// The set itself is owned by ModuleVKShaderDescriptors' pool, so this class is a
// non-owning handle: it is valid as long as that module (and its pool) is alive.
class ShaderTable {
public:
    ShaderTable() = default;

    ShaderTable(const vk::raii::Device &device, vk::DescriptorSet descriptorSet);

    explicit operator bool() const { return descriptorSet != nullptr; }

    // DX12 CBV equivalent.
    void createConstantBufferView(
        const ModuleResources::Buffer &buffer,
        uint32_t binding = ModuleShaderDescriptors::BINDING_UNIFORM_BUFFER) const;

    // DX12 SRV equivalent. Writes both the sampled image and its sampler, which
    // are separate bindings in the SPIR-V generated from the HLSL.
    void createTextureShaderResourceView(
        const ModuleResources::Texture &texture,
        vk::Sampler sampler,
        uint32_t imageBinding = ModuleShaderDescriptors::BINDING_TEXTURE,
        uint32_t samplerBinding = ModuleShaderDescriptors::BINDING_SAMPLER) const;

    // Replaces the DX12 getGPUHandle(): Vulkan binds the descriptor set directly.
    [[nodiscard]] vk::DescriptorSet getDescriptorSet() const { return descriptorSet; }

private:
    const vk::raii::Device *device = nullptr;
    vk::DescriptorSet descriptorSet = nullptr;
};
