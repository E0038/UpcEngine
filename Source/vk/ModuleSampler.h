#pragma once

#include <vector>

#include "Globals.h"
#include "Module.h"

// Vulkan counterpart of the DX12 ModuleSampler. Vulkan has no sampler descriptor
// heap, so this module simply owns one vk::Sampler per SampleTypes entry and
// hands the raw handles to whoever is writing a descriptor set.
class ModuleSampler : public Module {
public:
    enum SampleTypes {
        LINEAR_WRAP,
        POINT_WRAP,
        LINEAR_CLAMP,
        POINT_CLAMP,
        MAX_SAMPLERS
    };

    static vk::SamplerCreateInfo makeSamplerInfo(vk::Filter filter, vk::SamplerMipmapMode mipmapMode, vk::SamplerAddressMode addressMode);

    bool init() override;

    bool cleanUp() override;

    [[nodiscard]] vk::Sampler getSampler(int index) const;
    [[nodiscard]] const vk::raii::Sampler &getRaiiSampler(int index) const;

private:
    std::vector<vk::raii::Sampler> samplers;
};
