#include "Globals.h"
#include "Application.h"
#include <ranges>
#include "util/debug_system.h"
#include "core/ModuleCamera.h"

#ifdef DRIVER_3D_VK
#include "vk/ModuleVulkan.h"
#include "vk/ModuleResources.h"
#include "vk/ModuleSampler.h"
#include "vk/ModuleShaderDescriptors.h"
#include "exercises/AssignmentVK1.h"
#include "input/ModuleInput.h"

Application::Application([[maybe_unused]] int argc, [[maybe_unused]] char **argv) : tickList(), tickIndex(0) {
    modules.push_back(vk = new ModuleVulkan());
    modules.push_back(resources = new ModuleResources());
    modules.push_back(shaderDescriptors = new ModuleShaderDescriptors());
    modules.push_back(samplers = new ModuleSampler());
    modules.push_back(new ModuleInput(vk->getWindow()));//no need to store a pointer this module is only to hold the singletons
    modules.push_back(camera = new ModuleCamera());
    // modules.push_back(new Ex2Vk());
    modules.push_back(new AssignmentVK1());
}

#elifdef DRIVER_3D_DX12
#include "input/ModuleInput.h" // todo rewrite abstractions
#include "dx12/ModuleCamera.h"
#include "dx12/ModuleD3D12.h"
#include "dx12/ModuleResources.h"
#include "dx12/ModuleScene.h"
#include "dx12/ModuleShaderDescriptors.h"
#include "exercises/Assignment1.h"
#include "imgui/ModuleUI.h"
#include "input/ModuleInput.h"

Application::Application(int argc, wchar_t **argv, void *hWnd) : tickList(), tickIndex(0) {
    modules.push_back(new ModuleInput(static_cast<HWND>(hWnd)));
    modules.push_back(d3d12 = new ModuleD3D12(static_cast<HWND>(hWnd)));
    modules.push_back(resources = new ModuleResources());
    modules.push_back(shaderDescriptors = new ModuleShaderDescriptors());
    modules.push_back(camera = new ModuleCamera());
    modules.push_back(samplers = new ModuleSampler());
    modules.push_back(sceneModule = new ModuleScene());
    modules.push_back(ui = new ModuleUI());
    modules.push_back(new Assignment1());

}
#endif


Application::~Application() {
    cleanUp();

    for (auto & module : std::views::reverse(modules)) {
        delete module;
    }
}

bool Application::init() {
    bool ret = true;

    for (auto it = modules.begin(); it != modules.end() && ret; ++it)
        ret = (*it)->init();

    lastMilis = std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::system_clock::now().time_since_epoch())
            .count();

    return ret;
}

void Application::update() {
    using namespace std::chrono_literals;

    // Update milis
    uint64_t currentMilis = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();

    elapsedMilis = currentMilis - lastMilis;
    lastMilis = currentMilis;
    tickSum -= tickList[tickIndex];
    tickSum += elapsedMilis;
    tickList[tickIndex] = elapsedMilis;
    tickIndex = (tickIndex + 1) % MAX_FPS_TICKS;

    if (!paused) {
        for (auto &module: modules)
            module->update();

        for (auto &module: modules)
            module->preRender();

        for (auto &module: modules)
            module->render();

        for (auto &module: modules)
            module->postRender();
    }
}

bool Application::cleanUp() {
    bool ret = true;

    for (auto it = modules.rbegin(); it != modules.rend() && ret; ++it)
        ret = (*it)->cleanUp();

    return ret;
}
