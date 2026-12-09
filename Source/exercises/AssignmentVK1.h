#pragma once

#include <array>

#include "Globals.h"
#include "Module.h"
#include "vk/ModuleResources.h"
#include "vk/ShaderTable.h"
#include "vkdd/vkdd.h"

class DescriptorLayout;

struct Vertex
{
    glm::vec3 position;
    glm::vec2 uv;
};

class AssignmentVK1 : public Module {
public:
    void createGraphicPipeline(const vk::ShaderModule &vertexShader, const vk::ShaderModule &pixelShader,
                               const DescriptorLayout &descriptorLayout);

    void createShadersAndBuffers(ModuleVulkan *vk3D, ModuleResources *resources,
                                 vk::raii::ShaderModule &vertexShader, vk::raii::ShaderModule &pixelShader);

    bool init() override;

    void render() override;

    void update() override;
    bool cleanUp() override;

private:
    void ImguiOptions();

    ModuleResources::Buffer vertexBuffer;
    ModuleResources::Texture dogTexture;
    ModuleResources::Texture otherTexture;

    // One UBO and one descriptor table per frame in flight, so updating the MVP
    // never touches memory the GPU may still be reading.
    std::array<ModuleResources::Buffer, FRAMES_IN_FLIGHT> mvpBuffers;
    std::array<ShaderTable, FRAMES_IN_FLIGHT> shaderTables;

    vk::raii::PipelineLayout pipelineLayout = nullptr;
    vk::raii::Pipeline graphicsPipeline = nullptr;
    const DescriptorLayout *descriptorLayout = nullptr;
    vkdd::DebugDraw dd;

    bool showAxis = true;
    bool showGrid = true;
    int samplerType = 0;
    int selectedTexture = 0;
};
