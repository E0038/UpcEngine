#include "ShaderTable.h"

ShaderTable::ShaderTable(const vk::raii::Device &device, vk::DescriptorSet descriptorSet)
    : device(&device), descriptorSet(descriptorSet) {
}

void ShaderTable::createConstantBufferView(const ModuleResources::Buffer &buffer,
                                             uint32_t binding) const {
    if (device == nullptr || descriptorSet == nullptr || *buffer.buffer == nullptr) {
        return;
    }

    const vk::DescriptorBufferInfo bufferInfo{
        .buffer = *buffer.buffer,
        .offset = 0,
        .range = buffer.size
    };

    const vk::WriteDescriptorSet write{
        .dstSet = descriptorSet,
        .dstBinding = binding,
        .dstArrayElement = 0,
        .descriptorCount = 1,
        .descriptorType = vk::DescriptorType::eUniformBuffer,
        .pImageInfo = nullptr,
        .pBufferInfo = &bufferInfo
    };

    device->updateDescriptorSets(write, nullptr);
}

void ShaderTable::createTextureShaderResourceView(const ModuleResources::Texture &texture,
                                                    vk::Sampler sampler,
                                                    uint32_t imageBinding,
                                                    uint32_t samplerBinding) const {
    if (device == nullptr || descriptorSet == nullptr || !texture.isValid()) {
        return;
    }

    const vk::ImageLayout layout = texture.layout == vk::ImageLayout::eUndefined
                                       ? vk::ImageLayout::eShaderReadOnlyOptimal
                                       : texture.layout;

    const vk::DescriptorImageInfo imageInfo{
        .sampler = nullptr,
        .imageView = *texture.imageView,
        .imageLayout = layout
    };

    const vk::DescriptorImageInfo samplerInfo{
        .sampler = sampler,
        .imageView = nullptr,
        .imageLayout = vk::ImageLayout::eUndefined
    };

    const vk::WriteDescriptorSet writes[] = {
        {
            .dstSet = descriptorSet,
            .dstBinding = imageBinding,
            .dstArrayElement = 0,
            .descriptorCount = 1,
            .descriptorType = vk::DescriptorType::eSampledImage,
            .pImageInfo = &imageInfo
        },
        {
            .dstSet = descriptorSet,
            .dstBinding = samplerBinding,
            .dstArrayElement = 0,
            .descriptorCount = 1,
            .descriptorType = vk::DescriptorType::eSampler,
            .pImageInfo = &samplerInfo
        }
    };

    device->updateDescriptorSets(writes, nullptr);
}
