#pragma once

#include "Globals.h"

#include <array>
#include <vector>

//keep all modules except core vk/dx12 should be forward declared in this class
#ifdef DRIVER_3D_VK
#include "vk/ModuleVulkan.h"
#endif
class ModuleD3D12;
class ModuleSampler;
class ModuleResources;
class ModuleCamera;
class ModuleShaderDescriptors;
class ModuleUI;
class Module;
class ModuleScene;

class Application
{
public:
#ifdef DRIVER_3D_DX12
    Application(int argc, wchar_t** argv, void* hWnd);
#else
    Application(int argc, char** argv);
#endif
    ~Application();

    bool init();
    void update();
    bool cleanUp();

    [[nodiscard]] float getFPS() const { return 1000.0f * float(MAX_FPS_TICKS) / tickSum; }
    [[nodiscard]] float getAvgElapsedMs() const { return tickSum / float(MAX_FPS_TICKS); }
    [[nodiscard]] uint64_t getElapsedMilis() const { return elapsedMilis; }
    [[nodiscard]] ModuleCamera* getCamera() const { return camera; }

#ifdef DRIVER_3D_VK
    [[nodiscard]] ModuleVulkan* getModuleVk() const { return  vk;}
    [[nodiscard]] uint32_t getWindowWidth() const { return  vk->getWindowWidth();}
    [[nodiscard]] uint32_t getWindowHeight() const { return  vk->getWindowHeight();}
#elif DRIVER_3D_DX12
    [[nodiscard]] ModuleD3D12* getDX12Module() const { return d3d12;}
    [[nodiscard]] uint32_t getWindowWidth() const { return  d3d12->getWindowWidth();}
    [[nodiscard]] uint32_t getWindowHeight() const { return  d3d12->getWindowHeight();}
    [[nodiscard]] ModuleShaderDescriptors*    getShaderDescriptors() const { return shaderDescriptors;  }
    [[nodiscard]] ModuleSampler* getSamplers(){ return  samplers;}
    [[nodiscard]] ModuleUI* getUI() const { return ui;}
    [[nodiscard]] ModuleScene* getSceneModule() const { return sceneModule;}
#endif

    [[nodiscard]] ModuleResources* getResource() const { return resources;}
    [[nodiscard]] ModuleShaderDescriptors*  getShaderDescriptors() const { return shaderDescriptors;  }
    [[nodiscard]] ModuleSampler* getSamplers(){ return  samplers;}
    [[nodiscard]] bool isPaused() const { return paused; }

    bool setPaused(const bool p)
    {
        paused = p;
        return paused;
    }


private:
    enum { MAX_FPS_TICKS = 140 };

    typedef std::array<uint64_t, MAX_FPS_TICKS> TickList;

    std::vector<Module*> modules;
    ModuleResources* resources=nullptr;
    ModuleCamera* camera=nullptr;
    ModuleSampler* samplers=nullptr;
    ModuleVulkan* vk=nullptr;
    ModuleD3D12* d3d12=nullptr;
    ModuleShaderDescriptors* shaderDescriptors=nullptr;
    ModuleUI* ui = nullptr;
    ModuleScene* sceneModule = nullptr;
    uint64_t lastMilis = 0;
    TickList tickList;
    uint64_t tickIndex;
    uint64_t tickSum = 0;
    uint64_t elapsedMilis = 0;
    bool paused = false;
};

extern Application* app;
