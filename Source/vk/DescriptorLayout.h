#pragma once

#include <span>
#include <vector>

#include "Globals.h"

// Description of one binding in a descriptor set layout. This is the Vulkan
// counterpart of a single slot/range in the DX12 descriptor heap.
struct DescriptorBinding {
    uint32_t binding = 0;
    vk::DescriptorType type = vk::DescriptorType::eUniformBuffer;
    uint32_t count = 1;
    vk::ShaderStageFlags stages;
};

// Owns a vk::DescriptorSetLayout together with its binding descriptions.
//
// Keeping the descriptions around lets the descriptor allocator compute the
// pool sizes it needs instead of assuming one UBO + one texture + one sampler.
class DescriptorLayout {
public:
    DescriptorLayout() = default;

    DescriptorLayout(const vk::raii::Device &device,
                     std::span<const DescriptorBinding> bindings);

    ~DescriptorLayout() = default;

    DescriptorLayout(const DescriptorLayout &) = delete;
    DescriptorLayout &operator=(const DescriptorLayout &) = delete;
    DescriptorLayout(DescriptorLayout &&) noexcept = default;
    DescriptorLayout &operator=(DescriptorLayout &&) noexcept = default;

    [[nodiscard]] explicit operator bool() const { return *layout != nullptr; }

    [[nodiscard]] vk::DescriptorSetLayout get() const { return *layout; }

    [[nodiscard]] const std::vector<DescriptorBinding> &getBindings() const { return bindings; }

    [[nodiscard]] bool matches(std::span<const DescriptorBinding> other) const;

private:
    vk::raii::DescriptorSetLayout layout = nullptr;
    std::vector<DescriptorBinding> bindings;
};
