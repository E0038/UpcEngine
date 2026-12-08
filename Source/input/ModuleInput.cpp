#include "Globals.h"
#include "input/ModuleInput.h"

#include "Keyboard.h"
#include "input/Mouse.h"
#include "GamePad.h"

#if defined(USING_SDL)

ModuleInput::ModuleInput(SDL_Window *window)
{
    keyboard = std::make_unique<Keyboard>();
    mouse = std::make_unique<Mouse>();
    gamePad = std::make_unique<GamePad>();

    mouse->SetWindow(window);
}

bool ModuleInput::cleanUp() {
    keyboard.release();
    mouse.release();
    gamePad.release();
    return true;
}

#else

ModuleInput::ModuleInput(HWND hWnd)
{
    keyboard = std::make_unique<Keyboard>();
    mouse = std::make_unique<Mouse>();
    gamePad = std::make_unique<GamePad>();

    mouse->SetWindow(hWnd);
}

#endif


