#include "ModuleShaderDescriptors.h"

#include <iterator>
#include <stdexcept>
#include <utility>
#include <vector>

#include "Application.h"
#include "vk/ModuleVulkan.h"

bool ModuleShaderDescriptors::init() {
    auto *vk = app->getModuleVk();
    if (vk == nullptr) {
        LOG_ERROR("VK", "ModuleVulkan is not available");
        return false;
    }

    try {
        const vk::DescriptorSetLayoutBinding bindings[] = {
            {
                .binding = Binding::BINDING_UNIFORM_BUFFER,
                .descriptorType = vk::DescriptorType::eUniformBuffer,
                .descriptorCount = 1,
                .stageFlags = vk::ShaderStageFlagBits::eVertex
            },
            {
                .binding = Binding::BINDING_TEXTURE,
                .descriptorType = vk::DescriptorType::eSampledImage,
                .descriptorCount = 1,
                .stageFlags = vk::ShaderStageFlagBits::eFragment
            },
            {
                .binding = Binding::BINDING_SAMPLER,
                .descriptorType = vk::DescriptorType::eSampler,
                .descriptorCount = 1,
                .stageFlags = vk::ShaderStageFlagBits::eFragment
            },
        };

        layout = vk::raii::DescriptorSetLayout(vk->getRaiiDevice(), vk::DescriptorSetLayoutCreateInfo{
            .bindingCount = static_cast<uint32_t>(std::size(bindings)),
            .pBindings = bindings
        });

        const vk::DescriptorPoolSize poolSizes[] = {
            {vk::DescriptorType::eUniformBuffer, MAX_TABLES},
            {vk::DescriptorType::eSampledImage, MAX_TABLES},
            {vk::DescriptorType::eSampler, MAX_TABLES},
        };

        pool = vk::raii::DescriptorPool(vk->getRaiiDevice(), vk::DescriptorPoolCreateInfo{
            // The sets are owned (and freed) individually by this module's RAII
            // wrappers, so the pool must allow freeing descriptor sets.
            .flags = vk::DescriptorPoolCreateFlagBits::eFreeDescriptorSet,
            .maxSets = MAX_TABLES,
            .poolSizeCount = static_cast<uint32_t>(std::size(poolSizes)),
            .pPoolSizes = poolSizes
        });

        ownedSets.reserve(MAX_TABLES);
        allocatedTables = 0;
        return true;
    } catch (const std::exception &e) {
        LOG_ERROR("VK", "Failed to create shader descriptors: " + std::string(e.what()));
        return false;
    }
}

bool ModuleShaderDescriptors::cleanUp() {
    auto *vk = app->getModuleVk();
    if (vk != nullptr) {
        // Any in-flight command buffer may still reference these sets.
        vk->getRaiiDevice().waitIdle();
    }

    // Destroy the sets first (the pool must still be alive) and then the pool.
    for (auto &set: ownedSets) {
        set.clear();
    }
    ownedSets.clear();
    pool.clear();
    layout.clear();
    allocatedTables = 0;

    return true;
}

vk::DescriptorSet ModuleShaderDescriptors::allocTable() {
    auto *vk = app->getModuleVk();
    if (vk == nullptr || *pool == nullptr || *layout == nullptr) {
        LOG_ERROR("VK", "ModuleVKShaderDescriptors was not initialized");
        return nullptr;
    }

    if (allocatedTables >= MAX_TABLES) {
        LOG_ERROR("VK", "Out of descriptor tables");
        return nullptr;
    }

    const vk::DescriptorSetAllocateInfo allocInfo{
        .descriptorPool = *pool,
        .descriptorSetCount = 1,
        .pSetLayouts = &*layout
    };

    // Keep the owning RAII wrapper alive in the module and hand out only the raw
    // handle. Letting the temporary wrappers die would free the set immediately.
    std::vector<vk::raii::DescriptorSet> sets = vk->getRaiiDevice().allocateDescriptorSets(allocInfo);
    if (sets.empty()) {
        LOG_ERROR("VK", "vkAllocateDescriptorSets returned no sets");
        return nullptr;
    }

    ownedSets.push_back(std::move(sets.front()));
    ++allocatedTables;
    return *ownedSets.back();
}
