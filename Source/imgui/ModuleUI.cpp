#include "Globals.h"
#include "ModuleUI.h"
#include <dxgi1_6.h>
#include <string>
#include <vector>
#include "Application.h"
#include "dx12/ModuleD3D12.h"
#include "dx12/ModuleScene.h"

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
    static bool showHardwareInfo = false;
    static bool showAbout = false;
    static bool showSceneWindow = true;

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
        if (!ImGui::Begin("Hardware Info", &showHardwareInfo))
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
        ModuleScene* sceneModule = app->getSceneModule();
        if (!sceneModule || sceneModule->getSceneCount() == 0)
            return;

        const auto names = sceneModule->getSceneNames();
        if (names.empty())
            return;

        static int selected = 0;

        ImGui::SetNextWindowSize(ImVec2(960.0f, 540.0f), ImGuiCond_FirstUseEver);
        if (!ImGui::Begin("Scene", &showSceneWindow))
        {
            ImGui::End();
            return;
        }
        if (selected >= static_cast<int>(names.size()))
            selected = static_cast<int>(names.size()) - 1;

        if (ImGui::BeginCombo("Active Scene", names[selected].c_str()))
        {
            for (int i = 0; i < static_cast<int>(names.size()); ++i)
            {
                if (ImGui::Selectable(names[i].c_str(), i == selected))
                    selected = i;
            }
            ImGui::EndCombo();
        }

        const ImVec2 avail = ImGui::GetContentRegionAvail();
        if (avail.x >= 1.0f && avail.y >= 1.0f)
        {
            const uint32_t id = sceneModule->getSceneId(names[selected]);
            if (sceneModule->ensureSceneSize(id, static_cast<UINT>(avail.x), static_cast<UINT>(avail.y)))
            {
                if (const SceneRenderTarget* scene = sceneModule->getScene(id))
                {
                    if (scene->getTextureID() != 0)
                        ImGui::Image(scene->getTextureID(), avail);
                }
            }
        }

        ImGui::End();
    }

    void MainMenuUI()
    {
        if (ImGui::BeginMainMenuBar())
        {
            if (ImGui::BeginMenu("Widgets"))
            {
                ImGui::MenuItem("Scene", nullptr, &showSceneWindow);
                ImGui::MenuItem("Hardware Info", nullptr, &showHardwareInfo);
                ImGui::EndMenu();
            }
            if (ImGui::BeginMenu("Help"))
            {
                ImGui::MenuItem("About", nullptr, &showAbout);
                ImGui::EndMenu();
            }
            ImGui::EndMainMenuBar();
        }

        // Submit windows here, outside the menu and once per frame,
        // to avoid problems with the Begin()/End() pairs.
        if (showHardwareInfo)
            hardwareInfoWindow();
        if (showAbout)
        {
            ImGui::Begin("About", &showAbout);
            ImGui::TextWrapped("About this Engine:");
            ImGui::Indent();
            ImGui::Text("* EngineDX");
            ImGui::Text("* engine to learn dx12");
            ImGui::Text("* Made by: Sergi AN");
            ImGui::Unindent();
            ImGui::End();
        }
    }

}
bool ModuleUI::init()
{
    updateHardwareInfo();
    return true;
}


void ModuleUI::startUIComponents()
{
    MainMenuUI();

    if (showSceneWindow)
        SceneUI();
}
