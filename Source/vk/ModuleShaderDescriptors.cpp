#include "ModuleShaderDescriptors.h"

#include <map>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "Application.h"
#include "vk/ModuleVulkan.h"


std::vector<vk::DescriptorPoolSize> ModuleShaderDescriptors::makePoolSizes(std::span<const DescriptorBinding> bindings, uint32_t maxSets) {
    // Descriptor types are enum class values, so use their numeric value as
    // the map key instead of relying on operator<.
    std::map<int, uint32_t> counts;
    for (const DescriptorBinding &binding: bindings) {
        counts[static_cast<int>(binding.type)] += binding.count;
    }

    std::vector<vk::DescriptorPoolSize> sizes;
    sizes.reserve(counts.size());
    for (const auto &[type, count]: counts) {
        sizes.push_back(vk::DescriptorPoolSize{
            .type = static_cast<vk::DescriptorType>(type),
            .descriptorCount = count * maxSets
        });
    }
    return sizes;
}


bool ModuleShaderDescriptors::init() {
    auto *vk = app->getModuleVk();
    if (vk == nullptr) {
        LOG_ERROR("VK", "ModuleVulkan is not available for ModuleShaderDescriptors");
        return false;
    }

    return true;
}

bool ModuleShaderDescriptors::cleanUp() {
    auto *vk = app->getModuleVk();
    if (vk != nullptr) {
        // Any in-flight command buffer may still reference these sets.
        vk->getRaiiDevice().waitIdle();
    }

    ownedSets.clear();
    layoutEntries.clear();

    return true;
}

const DescriptorLayout *ModuleShaderDescriptors::createLayout(std::span<const DescriptorBinding> bindings) {
    auto *vk = app->getModuleVk();
    if (vk == nullptr) {
        LOG_ERROR("VK", "ModuleVulkan is not available for ModuleShaderDescriptors");
        return nullptr;
    }

    if (bindings.empty()) {
        LOG_ERROR("VK", "createLayout called without any bindings");
        return nullptr;
    }

    for (LayoutEntry &entry: layoutEntries) {
        if (entry.layout->matches(bindings)) {
            return entry.layout.get();
        }
    }

    try {
        auto layout = std::make_unique<DescriptorLayout>(vk->getRaiiDevice(), bindings);
        if (!*layout) {
            LOG_ERROR("VK", "Failed to create the descriptor set layout");
            return nullptr;
        }

        layoutEntries.push_back(LayoutEntry{.layout = std::move(layout)});
        return layoutEntries.back().layout.get();
    } catch (const std::exception &e) {
        LOG_ERROR("VK", "Failed to create the descriptor set layout: " + std::string(e.what()));
        return nullptr;
    }
}

void ModuleShaderDescriptors::createPool(LayoutEntry &entry) {
    auto *vk = app->getModuleVk();
    if (vk == nullptr || entry.layout == nullptr) {
        return;
    }

    const std::vector<vk::DescriptorPoolSize> poolSizes =
        makePoolSizes(entry.layout->getBindings(), DEFAULT_SETS_PER_POOL);

    PoolEntry pool;
    pool.pool = vk::raii::DescriptorPool(vk->getRaiiDevice(), vk::DescriptorPoolCreateInfo{
        // The sets are owned (and freed) individually by this module's RAII
        // wrappers, so the pool must allow freeing descriptor sets.
        .flags = vk::DescriptorPoolCreateFlagBits::eFreeDescriptorSet,
        .maxSets = DEFAULT_SETS_PER_POOL,
        .poolSizeCount = static_cast<uint32_t>(poolSizes.size()),
        .pPoolSizes = poolSizes.data()
    });

    entry.pools.push_back(std::move(pool));
}

ModuleShaderDescriptors::LayoutEntry *ModuleShaderDescriptors::findLayout(
    const DescriptorLayout &layout) {
    for (LayoutEntry &entry: layoutEntries) {
        if (entry.layout.get() == &layout) {
            return &entry;
        }
    }
    return nullptr;
}

ShaderTable ModuleShaderDescriptors::allocTable(const DescriptorLayout &layout) {
    auto *vk = app->getModuleVk();
    if (vk == nullptr) {
        LOG_ERROR("VK", "ModuleVulkan is not available for ModuleShaderDescriptors");
        return {};
    }

    LayoutEntry *entry = findLayout(layout);
    if (entry == nullptr) {
        LOG_ERROR("VK", "allocTable called with a layout not owned by this module");
        return {};
    }

    PoolEntry *poolEntry = nullptr;
    for (PoolEntry &candidate: entry->pools) {
        if (candidate.allocatedSets < DEFAULT_SETS_PER_POOL) {
            poolEntry = &candidate;
            break;
        }
    }

    if (poolEntry == nullptr) {
        try {
            createPool(*entry);
        } catch (const std::exception &e) {
            LOG_ERROR("VK", "Failed to create a descriptor pool: " + std::string(e.what()));
            return {};
        }
        if (entry->pools.empty()) {
            LOG_ERROR("VK", "Descriptor pool creation produced no pool");
            return {};
        }
        poolEntry = &entry->pools.back();
    }

    const vk::DescriptorSetLayout setLayout = layout.get();
    const vk::DescriptorSetAllocateInfo allocInfo{
        .descriptorPool = *poolEntry->pool,
        .descriptorSetCount = 1,
        .pSetLayouts = &setLayout
    };

    try {
        // Keep the owning RAII wrapper alive in the module and hand out only the
        // raw handle through ShaderTable.
        std::vector<vk::raii::DescriptorSet> sets =
            vk->getRaiiDevice().allocateDescriptorSets(allocInfo);
        if (sets.empty()) {
            LOG_ERROR("VK", "vkAllocateDescriptorSets returned no sets");
            return {};
        }

        ownedSets.push_back(std::move(sets.front()));
        ++poolEntry->allocatedSets;
        return ShaderTable(vk->getRaiiDevice(), *ownedSets.back());
    } catch (const std::exception &e) {
        LOG_ERROR("VK", "Failed to allocate a descriptor set: " + std::string(e.what()));
        return {};
    }
}
