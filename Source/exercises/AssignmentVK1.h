#pragma once

#include "Globals.h"
#include "Module.h"
#include "vk/ModuleVKResources.h"
#include "vkdd/vkdd.h"

struct Vertex
{
    glm::vec3 position;
    glm::vec2 uv;
};

class AssignmentVK1 : public Module {
public:
    void createGraphicPipeline(const vk::ShaderModule &vertexShader, const vk::ShaderModule &pixelShader);

    void createShadersAndBuffers(ModuleVulkan *vk3D, ModuleVKResources *resources,
                                 vk::ShaderModule &vertexShader, vk::ShaderModule &pixelShader);

    bool init() override;

    void render() override;

    void update() override;
    bool cleanUp() override;

private:
    ModuleVKResources::Buffer vertexBuffer;
    vk::raii::PipelineLayout pipelineLayout = nullptr;
    vk::raii::Pipeline graphicsPipeline = nullptr;
    vkdd::DebugDraw dd;

};
