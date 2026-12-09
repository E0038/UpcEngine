#pragma once

#include <memory>
#include <span>
#include <vector>

#include "Globals.h"
#include "Module.h"
#include "vk/DescriptorLayout.h"
#include "vk/ShaderTable.h"

// Vulkan counterpart of the DX12 ModuleShaderDescriptors.
//
// In DX12 a "table" is a fixed group of slots in a shader-visible descriptor
// heap whose size is known up front. Vulkan has no such heap: one descriptor set
// is one table, and the set layout is defined by the shader(s) that use it.
//
// This module is therefore a generic allocator:
//   * createLayout() creates and caches a layout from a binding description,
//   * allocTable() creates a pool sized from that layout and allocates one set.
class ModuleShaderDescriptors : public Module {
public:
    // Number of sets a single pool is created for. If a layout needs more, the
    // module adds another pool.
    static constexpr uint32_t DEFAULT_SETS_PER_POOL = 64;

    std::vector<vk::DescriptorPoolSize> makePoolSizes(std::span<const DescriptorBinding> bindings, uint32_t maxSets);

    bool init() override;

    bool cleanUp() override;

    // Creates or reuses a layout owned by this module. The returned pointer is
    // valid until cleanUp().
    [[nodiscard]] const DescriptorLayout *createLayout(std::span<const DescriptorBinding> bindings);

    // Allocates one descriptor set matching the given layout. The module keeps
    // the owning wrapper and returns a non-owning table handle for rendering.
    [[nodiscard]] ShaderTable allocTable(const DescriptorLayout &layout);

private:
    struct PoolEntry {
        vk::raii::DescriptorPool pool = nullptr;
        uint32_t allocatedSets = 0;
    };

    struct LayoutEntry {
        std::unique_ptr<DescriptorLayout> layout;
        std::vector<PoolEntry> pools;
    };

    [[nodiscard]] LayoutEntry *findLayout(const DescriptorLayout &layout);
    void createPool(LayoutEntry &entry);

    std::vector<LayoutEntry> layoutEntries;
    std::vector<vk::raii::DescriptorSet> ownedSets;
};
