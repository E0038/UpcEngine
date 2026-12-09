#include "DescriptorLayout.h"

#include <vector>

DescriptorLayout::DescriptorLayout(const vk::raii::Device &device,std::span<const DescriptorBinding> bindings): bindings(bindings.begin(), bindings.end()) {
    if (this->bindings.empty()) {
        return;
    }

    std::vector<vk::DescriptorSetLayoutBinding> layoutBindings;
    layoutBindings.reserve(this->bindings.size());
    for (const DescriptorBinding &binding: this->bindings) {
        layoutBindings.push_back(vk::DescriptorSetLayoutBinding{
            .binding = binding.binding,
            .descriptorType = binding.type,
            .descriptorCount = binding.count,
            .stageFlags = binding.stages,
            .pImmutableSamplers = nullptr
        });
    }

    layout = vk::raii::DescriptorSetLayout(device, vk::DescriptorSetLayoutCreateInfo{
        .bindingCount = static_cast<uint32_t>(layoutBindings.size()),
        .pBindings = layoutBindings.data()
    });
}

bool DescriptorLayout::matches(std::span<const DescriptorBinding> other) const {
    if (bindings.size() != other.size()) {
        return false;
    }

    for (size_t i = 0; i < bindings.size(); ++i) {
        const DescriptorBinding &a = bindings[i];
        const DescriptorBinding &b = other[i];
        if (a.binding != b.binding || a.type != b.type || a.count != b.count ||
            a.stages != b.stages) {
            return false;
        }
    }

    return true;
}
