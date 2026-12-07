#pragma once
#include "Globals.h"
#include "Module.h"
#include "vk/ModuleVKResources.h"

class Ex2Vk : public Module {
public:
    void createGraphicPipeline(const vk::ShaderModule &vertexShader,
                               const vk::ShaderModule &pixelShader);

    void createVertexData(ModuleVulkan *vk3D, ModuleVKResources *resources, vk::ShaderModule &vertexShader,
                          vk::ShaderModule &pixelShader);

    bool init() override;

    void render() override;
    bool cleanUp() override;

private:
    struct Vertex {
        float x, y, z;
        float r, g, b;   // per-vertex color
    };

    ModuleVKResources::Buffer vertexBuffer;
    vk::raii::PipelineLayout pipelineLayout = nullptr;
    vk::raii::Pipeline graphicsPipeline = nullptr;
};
