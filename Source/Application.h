#pragma once

#include "Globals.h"

#include <array>
#include <vector>
#include <chrono>
#include <unordered_map>

#include "dx12/ModuleResources.h"

class ModuleD3D12;
class Module;

class Application
{
public:
    Application(int argc, wchar_t** argv, void* hWnd);
    ~Application();

    bool init();
    void update();
    bool cleanUp();

    [[nodiscard]] float getFPS() const { return 1000.0f * float(MAX_FPS_TICKS) / tickSum; }
    [[nodiscard]] float getAvgElapsedMs() const { return tickSum / float(MAX_FPS_TICKS); }
    [[nodiscard]] uint64_t getElapsedMilis() const { return elapsedMilis; }
    [[nodiscard]] ModuleD3D12* getModuleD3() const { return d3d12;}
    [[nodiscard]] ModuleResources* getResources() const { return  resources;};

    [[nodiscard]] bool isPaused() const { return paused; }

    bool setPaused(bool p)
    {
        paused = p;
        return paused;
    }

private:
    enum { MAX_FPS_TICKS = 30 };

    typedef std::array<uint64_t, MAX_FPS_TICKS> TickList;

    std::vector<Module*> modules;
    ModuleD3D12* d3d12;
    ModuleResources* resources;
    uint64_t lastMilis = 0;
    TickList tickList;
    uint64_t tickIndex;
    uint64_t tickSum = 0;
    uint64_t elapsedMilis = 0;
    bool paused = false;
};

extern Application* app;
