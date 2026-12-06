#include "Globals.h"
#include <memory>
#include "imgui.h"
#include "backends/imgui_impl_sdl3.h"
#include "backends/imgui_impl_vulkan.h"
#define GLFW_INCLUDE_NONE
#define GLFW_INCLUDE_VULKAN

#include "vk/ModuleVulkan.h"
#ifdef IMGUI_IMPL_VULKAN_USE_VOLK
#define VOLK_IMPLEMENTATION
#include <volk.h>
#endif

#include "Application.h"
#include "util/crash_reporter.h"
Application *app = nullptr;


bool processEvents() {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        app->setSDLEvent(event);
        switch (event.type) {
            case SDL_EVENT_TERMINATING:
            case SDL_EVENT_WINDOW_DESTROYED:
            case SDL_EVENT_QUIT:
            case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
                LOG_INFO("App", "Quit event received - user closed window");
                return false;

            case SDL_EVENT_KEY_DOWN:
                //todo impl input
                break;

            case SDL_EVENT_WINDOW_RESIZED:
            case SDL_EVENT_WINDOW_MAXIMIZED:
                app->getModuleVk()->resize();
                break;

            case SDL_EVENT_WINDOW_MINIMIZED:
                app->setPaused(true);
                break;

            case SDL_EVENT_WINDOW_RESTORED:
                app->setPaused(false);
                break;
            default:
                break;
        }
    }
    return true;
}

int main(int argc, char *argv[]) {
    try {
        CrashReporter::GetInstance().Initialize("crashes", APP_NAME, APP_VERSION_STRING);
        app = new Application(argc, argv);
        if (!app->init()) {
            delete app;

            return EXIT_FAILURE;
        }

        bool processMsg = true;
        //todo process more inputs
        while (processMsg) {
            processMsg = processEvents();
            app->update();
        }

        CrashReporter::GetInstance().Cleanup();
        delete app;
    } catch (const std::exception &e) {
        CrashReporter::GetInstance().GenerateMinidump(e.what());
        CrashReporter::GetInstance().Cleanup();
        return EXIT_FAILURE;
    }


    return EXIT_SUCCESS;
}
