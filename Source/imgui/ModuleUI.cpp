#include "Globals.h"
#include "ModuleUI.h"
#include <dxgi1_6.h>
#include "Application.h"
#include "dx12/ModuleD3D12.h"

namespace
{
    struct HardwareInfo
    {
        WCHAR gpuName[128] = L"";
        SIZE_T dedicatedVideoMemory = 0;
        unsigned int processorCount = 0;
        ULONGLONG totalPhysicalMemory = 0;
    };

    static HardwareInfo gHardwareInfo;
    static bool gShowHardwareInfo = false;
    static bool gShowAbout = false;

    void updateHardwareInfo()
    {

        IDXGIAdapter4* dxgiAdapter = app->getDX12Module()->getAdapter();
        DXGI_ADAPTER_DESC1 adapterDesc = {};
        dxgiAdapter->GetDesc1(&adapterDesc);

        wcsncpy(gHardwareInfo.gpuName, adapterDesc.Description, 127);
        gHardwareInfo.gpuName[127] = L'\0';
        gHardwareInfo.dedicatedVideoMemory = adapterDesc.DedicatedVideoMemory;

        SYSTEM_INFO systemInfo = {};
        GetSystemInfo(&systemInfo);
        gHardwareInfo.processorCount = systemInfo.dwNumberOfProcessors;

        MEMORYSTATUSEX memoryStatusEx = {};
        memoryStatusEx.dwLength = sizeof(memoryStatusEx);
        if (GlobalMemoryStatusEx(&memoryStatusEx))
        {
            gHardwareInfo.totalPhysicalMemory = memoryStatusEx.ullTotalPhys;
        }

    }
    void hardwareInfoWindow()
    {
        // The window is submitted every frame while gShowHardwareInfo is true,
        // and never from inside a menu (see MainMenuUI).
        if (!ImGui::Begin("Hardware Info", &gShowHardwareInfo))
        {
            ImGui::End();
            return;
        }

        // GPU
        char gpuName[256];
        WideCharToMultiByte(CP_UTF8, 0, gHardwareInfo.gpuName, -1, gpuName, (int)sizeof(gpuName), nullptr, FALSE);
        ImGui::Text("GPU: %s", gpuName);

        int gpuMemoryMB = gHardwareInfo.dedicatedVideoMemory >> 20;
        ImGui::Text("VRAM: %d MB", gpuMemoryMB);

        // CPU
        int processorCount = static_cast<int>(gHardwareInfo.processorCount);
        ImGui::Text("CPU: %d logical processors", processorCount);

        // RAM
        int ramMB = gHardwareInfo.totalPhysicalMemory >> 20;
        ImGui::Text("RAM: %d MB", ramMB);

        ImGui::End();
    }


    void SceneUI()
    {

    }

    void MainMenuUI()
    {
        if (ImGui::BeginMainMenuBar())
        {
            if (ImGui::BeginMenu("Widgets"))
            {
                ImGui::MenuItem("Hardware Info", nullptr, &gShowHardwareInfo);
                ImGui::EndMenu();
            }
            if (ImGui::BeginMenu("Help"))
            {
                ImGui::MenuItem("About", nullptr, &gShowAbout);
                ImGui::EndMenu();
            }
            ImGui::EndMainMenuBar();
        }

        // Submit windows here, outside of the menu and once per frame,
        // so they stay open and Begin()/End() pairs are balanced.
        if (gShowHardwareInfo)
            hardwareInfoWindow();

        if (gShowAbout)
        {
            ImGui::Begin("About", &gShowAbout);
            ImGui::TextWrapped("About this Engine:");
            ImGui::Indent();
            ImGui::Text("○ TestEngine");
            ImGui::Text("○ engine to learn dx12");
            ImGui::Text("○ Made by: Sergi AN");
            ImGui::Unindent();
            ImGui::End();
        }
    }

}
bool ModuleUI::init()
{
    updateHardwareInfo();
    return Module::init();
}

void ModuleUI::preRender()
{
    Module::preRender();
}

void ModuleUI::startUIComponents()
{
    MainMenuUI();
}
