#pragma once

#include <vector>

#include "Globals.h"
#include "Module.h"

// Vulkan counterpart of the DX12 ModuleShaderDescriptors.
//
// In DX12 a "table" is a fixed group of 8 slots in a shader-visible descriptor
// heap. Vulkan has no such heap: one descriptor set is one table. This module
// owns the descriptor set layout and a pool, and hands out sets that match the
// bindings exposed by the shaders:
//
//   set 0, binding 0 -> uniform buffer (MVP, vertex stage)
//   set 0, binding 1 -> sampled image      (fragment stage)
//   set 0, binding 2 -> sampler            (fragment stage)
//
// Allocation is intentionally simple: sets are allocated on demand and kept
// alive by this module until cleanUp(). VKShaderTable is a non-owning handle, so
// it must not outlive this module.
class ModuleShaderDescriptors : public Module {
public:
    enum Binding : uint32_t {
        BINDING_UNIFORM_BUFFER = 0,
        BINDING_TEXTURE = 1,
        BINDING_SAMPLER = 2,
    };

    static constexpr uint32_t MAX_TABLES = 256;

    bool init() override;

    bool cleanUp() override;

    // Allocates one descriptor set with the layout above. The module keeps the
    // owning wrapper and returns the raw handle for rendering.
    [[nodiscard]] vk::DescriptorSet allocTable();

    [[nodiscard]] vk::DescriptorSetLayout getLayout() const { return *layout; }

private:
    vk::raii::DescriptorSetLayout layout = nullptr;
    vk::raii::DescriptorPool pool = nullptr;
    std::vector<vk::raii::DescriptorSet> ownedSets;
    uint32_t allocatedTables = 0;
};
