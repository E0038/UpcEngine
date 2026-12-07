#include "Globals.h"
#include "SDL3/SDL.h"
#include "SDL3/SDL_video.h"
#include "SDL3/SDL_vulkan.h"
#include "imgui.h"
#include "backends/imgui_impl_sdl3.h"
#include "backends/imgui_impl_vulkan.h"
#include "input/Keyboard.h"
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
            case SDL_EVENT_WINDOW_MAXIMIZED:
            case SDL_EVENT_WINDOW_ENTER_FULLSCREEN:
            case SDL_EVENT_WINDOW_DISPLAY_CHANGED:
            case SDL_EVENT_WINDOW_DISPLAY_SCALE_CHANGED:
                app->getModuleVk()->resize();
                break;

            case SDL_EVENT_WINDOW_MINIMIZED:
                app->setPaused(true);
                break;

            case SDL_EVENT_WINDOW_RESTORED:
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
        CrashReporter::GetInstance().Initialize("crashes", APP_NAME, APP_VERSION_STRING);
        app = new Application(argc, argv);
        if (!app->init()) {
            delete app;

            return EXIT_FAILURE;
        }

        bool processMsg = true;
        // SDL input singletons live for the duration of the main loop.
        Keyboard keyboard;
        Mouse mouse;
        //todo: maybe move singletons to ModuleInput
        mouse.SetWindow(app->getModuleVk()->getWindow());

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
