#pragma once

#include "Module.h"

// TODO finish this class, is not needed for now

#if defined(USING_SDL)
#include "SDL3/SDL_video.h"
#include "GamePad.h"
#include "Mouse.h"
#include "Keyboard.h"
class ModuleInput : public Module
{
public:

    ModuleInput(SDL_Window *window);
    bool cleanUp() override;

private:
    std::unique_ptr<Keyboard> keyboard;
    std::unique_ptr<Mouse> mouse;
    std::unique_ptr<GamePad> gamePad;
};

#else
namespace DirectX { class Keyboard; class Mouse; class GamePad;  }

class ModuleInput : public Module
{
public:

    ModuleInput(HWND hWnd);

private:
    std::unique_ptr<Keyboard> keyboard;
    std::unique_ptr<Mouse> mouse;
    std::unique_ptr<GamePad> gamePad;
};
#endif
