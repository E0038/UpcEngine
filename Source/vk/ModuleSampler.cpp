#include "ModuleSampler.h"
#include <string>

#include "Application.h"
#include "vk/ModuleVulkan.h"


vk::SamplerCreateInfo ModuleSampler::makeSamplerInfo(vk::Filter filter, vk::SamplerMipmapMode mipmapMode,
                                          vk::SamplerAddressMode addressMode) {
        return vk::SamplerCreateInfo{
            .magFilter = filter,
            .minFilter = filter,
            .mipmapMode = mipmapMode,
            .addressModeU = addressMode,
            .addressModeV = addressMode,
            .addressModeW = addressMode,
            .mipLodBias = 0.0f,
            // The device does not enable the samplerAnisotropy feature, and the
            // DX12 samplers use MIN_MAG_MIP filters anyway.
            .anisotropyEnable = vk::False,
            .maxAnisotropy = 1.0f,
            .compareEnable = vk::False,
            .compareOp = vk::CompareOp::eNever,
            .minLod = 0.0f,
            .maxLod = vk::LodClampNone,
            .borderColor = vk::BorderColor::eFloatOpaqueBlack,
            .unnormalizedCoordinates = vk::False
        };
    }


bool ModuleSampler::init() {
    auto *vk = app->getModuleVk();
    if (vk == nullptr) {
        LOG_ERROR("VK", "ModuleVulkan is not available for ModuleSampler");
        return false;
    }

    try {
        const vk::SamplerCreateInfo samplerInfos[ModuleSampler::SampleTypes::MAX_SAMPLERS] = {
            makeSamplerInfo(vk::Filter::eLinear, vk::SamplerMipmapMode::eLinear,
                            vk::SamplerAddressMode::eRepeat),
            makeSamplerInfo(vk::Filter::eNearest, vk::SamplerMipmapMode::eNearest,
                            vk::SamplerAddressMode::eRepeat),
            makeSamplerInfo(vk::Filter::eLinear, vk::SamplerMipmapMode::eLinear,
                            vk::SamplerAddressMode::eClampToEdge),
            makeSamplerInfo(vk::Filter::eNearest, vk::SamplerMipmapMode::eNearest,
                            vk::SamplerAddressMode::eClampToEdge),
        };

        for (int i = 0; i < SampleTypes::MAX_SAMPLERS; ++i) {
            samplers.emplace_back(vk->getRaiiDevice(), samplerInfos[i]);
        }

        return true;
    } catch (const std::exception &e) {
        LOG_ERROR("VK", "Failed to create the default samplers: " + std::string(e.what()));
        return false;
    }
}

bool ModuleSampler::cleanUp() {
    auto *vk = app->getModuleVk();
    if (vk != nullptr) {
        // Makes sure no submitted frame is still sampling with these objects.
        vk->getRaiiDevice().waitIdle();
    }

    for (auto &sampler: samplers) {
        sampler.clear();
    }
    samplers.clear();

    return true;
}

vk::Sampler ModuleSampler::getSampler(int index) const {
    if (index < 0 || index >= static_cast<int>(samplers.size())) {
        index = SampleTypes::LINEAR_WRAP;
    }
    return *samplers[index];
}

const vk::raii::Sampler &ModuleSampler::getRaiiSampler(int index) const {
    if (index < 0 || index >= static_cast<int>(samplers.size())) {
        index = SampleTypes::LINEAR_WRAP;
    }
    return samplers[index];
}
