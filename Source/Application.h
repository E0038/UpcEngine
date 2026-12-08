#pragma once

#include "Globals.h"

#include <array>
#include <vector>

#include "vk/ModuleVulkan.h"

class ModuleSampler;
class ModuleResources;
class ModuleCamera;
class ModuleShaderDescriptors;
class ModuleD3D12;
class Module;
class ModuleVulkan;
class ModuleVKResources;
class ModuleResources;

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
    [[nodiscard]] ModuleD3D12* getDX12Module() const { return d3d12;}
    [[nodiscard]] ModuleResources* getResources() const { return  resources;}
    [[nodiscard]] ModuleCamera* getCamera() const { return camera; }
    [[nodiscard]] ModuleShaderDescriptors*    getShaderDescriptors() const { return shaderDescriptors;  }
    [[nodiscard]] ModuleSampler* getSamplers(){ return  samplers;}
#ifdef DRIVER_3D_VK
    [[nodiscard]] uint32_t getWindowWidth() const { return  vk->getWindowWidth();}
    [[nodiscard]] uint32_t getWindowHeight() const { return  vk->getWindowHeight();}
#elif DRIVER_3D_DX12
    [[nodiscard]] uint32_t getWindowWidth() const { return  d3d12->getWindowWidth();}
    [[nodiscard]] uint32_t getWindowHeight() const { return  d3d12->getWindowHeight();}
#endif

    [[nodiscard]] ModuleVKResources* getVKResource() const { return vk_resources;}
    [[nodiscard]] ModuleVulkan* getModuleVk() const { return  vk;}

    [[nodiscard]] bool isPaused() const { return paused; }

    bool setPaused(const bool p)
    {
        paused = p;
        return paused;
    }


private:
    enum { MAX_FPS_TICKS = 30 };

    typedef std::array<uint64_t, MAX_FPS_TICKS> TickList;

    std::vector<Module*> modules;
    ModuleD3D12* d3d12=nullptr;
    ModuleResources* resources=nullptr;
    ModuleShaderDescriptors* shaderDescriptors=nullptr;
    ModuleCamera* camera=nullptr;
    ModuleSampler* samplers=nullptr;
    ModuleVulkan* vk=nullptr;
    ModuleVKResources* vk_resources=nullptr;
    uint64_t lastMilis = 0;
    TickList tickList;
    uint64_t tickIndex;
    uint64_t tickSum = 0;
    uint64_t elapsedMilis = 0;
    bool paused = false;
};

extern Application* app;
