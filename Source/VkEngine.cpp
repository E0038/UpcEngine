#include "Globals.h"
#include "SDL3/SDL.h"
#include "SDL3/SDL_main.h"
#include "SDL3/SDL_system.h"
#include "SDL3/SDL_video.h"
#include "SDL3/SDL_vulkan.h"
#include "imgui.h"
#include "backends/imgui_impl_sdl3.h"
#include "backends/imgui_impl_vulkan.h"
#include "input/Mouse.h"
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
        // Forward the event to ImGui so its receives mouse/keyboard input.
        ImGui_ImplSDL3_ProcessEvent(&event);

        switch (event.type) {
            case SDL_EVENT_TERMINATING:
            case SDL_EVENT_WINDOW_DESTROYED:
            case SDL_EVENT_QUIT:
            case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
                LOG_INFO("App", "Quit event received - user closed window");
                return false;
            case SDL_EVENT_MOUSE_WHEEL:
            case SDL_EVENT_MOUSE_MOTION:
            case SDL_EVENT_MOUSE_ADDED:
            case SDL_EVENT_MOUSE_REMOVED:
            case SDL_EVENT_MOUSE_BUTTON_UP:
            case SDL_EVENT_MOUSE_BUTTON_DOWN:
                Mouse::Get().processMouseEvent(event);
                break;
            case SDL_EVENT_WINDOW_RESIZED:
            case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
            case SDL_EVENT_WINDOW_MAXIMIZED:
            case SDL_EVENT_WINDOW_ENTER_FULLSCREEN:
            case SDL_EVENT_WINDOW_DISPLAY_CHANGED:
            case SDL_EVENT_WINDOW_DISPLAY_SCALE_CHANGED:
                app->getModuleVk()->resize();
                break;

            case SDL_EVENT_WINDOW_MINIMIZED:
            case SDL_EVENT_WILL_ENTER_BACKGROUND:
                app->setPaused(true);
                break;

            case SDL_EVENT_WINDOW_RESTORED:
            case SDL_EVENT_DID_ENTER_FOREGROUND:
                app->setPaused(false);
                app->getModuleVk()->resize();
                break;
            default:
                break;
        }
    }
    return true;
}

int main(int argc, char *argv[]) {
    try {
#ifdef PLATFORM_ANDROID
        const char *internalStorage = SDL_GetAndroidInternalStoragePath();
        const std::string crashDir = internalStorage != nullptr
                                         ? std::string(internalStorage) + "/crashes"
                                         : "crashes";
#else
        const std::string crashDir = "crashes";
#endif
        CrashReporter::GetInstance().Initialize(crashDir, APP_NAME, APP_VERSION_STRING);
        app = new Application(argc, argv);
        if (!app->init()) {
            delete app;

            return EXIT_FAILURE;
        }

        bool processMsg = true;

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
