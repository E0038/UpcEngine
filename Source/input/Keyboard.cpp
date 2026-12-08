//--------------------------------------------------------------------------------------
// File: Keyboard.cpp
//
// Copyright (c) Microsoft Corporation.
// Licensed under the MIT License.
//
// http://go.microsoft.com/fwlink/?LinkId=248929
// http://go.microsoft.com/fwlink/?LinkID=615561
//--------------------------------------------------------------------------------------

#include "Globals.h"
#include "input/Keyboard.h"

#include <stdexcept>

#ifndef USING_SDL
#include "PlatformHelpers.h"
using namespace DirectX;
#else
#include "SDL3/SDL_scancode.h"
#include "SDL3/SDL_keyboard.h"
#endif

static_assert(sizeof(Keyboard::State) == (256 / 8), "Size mismatch for State");

#ifdef __clang__
#pragma clang diagnostic ignored "-Wunused-function"
#endif

namespace
{
    inline void KeyDown(int key, Keyboard::State& state) noexcept
    {
        if (key < 0 || key > 0xfe)
            return;

        auto ptr = reinterpret_cast<uint32_t*>(&state);

        const unsigned int bf = 1u << (key & 0x1f);
        ptr[(key >> 5)] |= bf;
    }

    inline void KeyUp(int key, Keyboard::State& state) noexcept
    {
        if (key < 0 || key > 0xfe)
            return;

        auto ptr = reinterpret_cast<uint32_t*>(&state);

        const unsigned int bf = 1u << (key & 0x1f);
        ptr[(key >> 5)] &= ~bf;
    }

    // Translate an SDL scancode into the DirectX-style key code used by Keyboard::State.
    inline Keyboard::Keys SDLScancodeToKey(SDL_Scancode scancode) noexcept
    {
        const int sc = static_cast<int>(scancode);

        // Letters A-Z: SDL_SCANCODE_A (4) .. SDL_SCANCODE_Z (29) -> VK A (0x41) .. VK Z (0x5A)
        if (scancode >= SDL_SCANCODE_A && scancode <= SDL_SCANCODE_Z)
        {
            return static_cast<Keyboard::Keys>(sc + 61);
        }

        // Digits: SDL_SCANCODE_1 (30) .. SDL_SCANCODE_9 (38) -> D1..D9, SDL_SCANCODE_0 (39) -> D0
        if (scancode >= SDL_SCANCODE_1 && scancode <= SDL_SCANCODE_9)
        {
            return static_cast<Keyboard::Keys>(0x30 + (sc - static_cast<int>(SDL_SCANCODE_1) + 1));
        }
        if (scancode == SDL_SCANCODE_0)
        {
            return Keyboard::Keys::D0;
        }

        // Keypad digits: SDL_SCANCODE_KP_1 (89) .. SDL_SCANCODE_KP_9 (97) -> VK_NUMPAD1..9
        if (scancode >= SDL_SCANCODE_KP_1 && scancode <= SDL_SCANCODE_KP_9)
        {
            return static_cast<Keyboard::Keys>(0x60 + (sc - static_cast<int>(SDL_SCANCODE_KP_1) + 1));
        }

        switch (scancode)
        {
            case SDL_SCANCODE_BACKSPACE: return Keyboard::Keys::Back;
            case SDL_SCANCODE_TAB: return Keyboard::Keys::Tab;
            case SDL_SCANCODE_RETURN:
            case SDL_SCANCODE_KP_ENTER:
            case SDL_SCANCODE_RETURN2: return Keyboard::Keys::Enter;
            case SDL_SCANCODE_ESCAPE: return Keyboard::Keys::Escape;
            case SDL_SCANCODE_SPACE: return Keyboard::Keys::Space;
            case SDL_SCANCODE_CAPSLOCK: return Keyboard::Keys::CapsLock;
            case SDL_SCANCODE_SCROLLLOCK: return Keyboard::Keys::Scroll;
            case SDL_SCANCODE_NUMLOCKCLEAR: return Keyboard::Keys::NumLock;
            case SDL_SCANCODE_PAUSE: return Keyboard::Keys::Pause;
            case SDL_SCANCODE_PRINTSCREEN:
            case SDL_SCANCODE_SYSREQ: return Keyboard::Keys::PrintScreen;
            case SDL_SCANCODE_INSERT: return Keyboard::Keys::Insert;
            case SDL_SCANCODE_DELETE: return Keyboard::Keys::Delete;
            case SDL_SCANCODE_HOME: return Keyboard::Keys::Home;
            case SDL_SCANCODE_END: return Keyboard::Keys::End;
            case SDL_SCANCODE_PAGEUP:
            case SDL_SCANCODE_PRIOR: return Keyboard::Keys::PageUp;
            case SDL_SCANCODE_PAGEDOWN: return Keyboard::Keys::PageDown;
            case SDL_SCANCODE_UP: return Keyboard::Keys::Up;
            case SDL_SCANCODE_DOWN: return Keyboard::Keys::Down;
            case SDL_SCANCODE_LEFT: return Keyboard::Keys::Left;
            case SDL_SCANCODE_RIGHT: return Keyboard::Keys::Right;
            case SDL_SCANCODE_SELECT: return Keyboard::Keys::Select;
            case SDL_SCANCODE_EXECUTE: return Keyboard::Keys::Execute;
            case SDL_SCANCODE_HELP: return Keyboard::Keys::Help;

            // Punctuation
            case SDL_SCANCODE_MINUS: return Keyboard::Keys::OemMinus;
            case SDL_SCANCODE_EQUALS: return Keyboard::Keys::OemPlus;
            case SDL_SCANCODE_LEFTBRACKET: return Keyboard::Keys::OemOpenBrackets;
            case SDL_SCANCODE_RIGHTBRACKET: return Keyboard::Keys::OemCloseBrackets;
            case SDL_SCANCODE_BACKSLASH: return Keyboard::Keys::OemPipe;
            case SDL_SCANCODE_NONUSBACKSLASH: return Keyboard::Keys::OemBackslash;
            case SDL_SCANCODE_SEMICOLON: return Keyboard::Keys::OemSemicolon;
            case SDL_SCANCODE_APOSTROPHE: return Keyboard::Keys::OemQuotes;
            case SDL_SCANCODE_GRAVE: return Keyboard::Keys::OemTilde;
            case SDL_SCANCODE_COMMA: return Keyboard::Keys::OemComma;
            case SDL_SCANCODE_PERIOD: return Keyboard::Keys::OemPeriod;
            case SDL_SCANCODE_SLASH: return Keyboard::Keys::OemQuestion;

            // Keypad
            case SDL_SCANCODE_KP_0: return Keyboard::Keys::NumPad0;
            case SDL_SCANCODE_KP_DIVIDE: return Keyboard::Keys::Divide;
            case SDL_SCANCODE_KP_MULTIPLY: return Keyboard::Keys::Multiply;
            case SDL_SCANCODE_KP_MINUS: return Keyboard::Keys::Subtract;
            case SDL_SCANCODE_KP_PLUS: return Keyboard::Keys::Add;
            case SDL_SCANCODE_KP_PERIOD:
            case SDL_SCANCODE_KP_DECIMAL: return Keyboard::Keys::Decimal;
            case SDL_SCANCODE_SEPARATOR: return Keyboard::Keys::Separator;

            // Modifiers
            case SDL_SCANCODE_LSHIFT: return Keyboard::Keys::LeftShift;
            case SDL_SCANCODE_RSHIFT: return Keyboard::Keys::RightShift;
            case SDL_SCANCODE_LCTRL: return Keyboard::Keys::LeftControl;
            case SDL_SCANCODE_RCTRL: return Keyboard::Keys::RightControl;
            case SDL_SCANCODE_LALT: return Keyboard::Keys::LeftAlt;
            case SDL_SCANCODE_RALT: return Keyboard::Keys::RightAlt;
            case SDL_SCANCODE_LGUI: return Keyboard::Keys::LeftWindows;
            case SDL_SCANCODE_RGUI: return Keyboard::Keys::RightWindows;
            case SDL_SCANCODE_APPLICATION:
            case SDL_SCANCODE_MENU: return Keyboard::Keys::Apps;

            // Media / browser keys
            case SDL_SCANCODE_MUTE: return Keyboard::Keys::VolumeMute;
            case SDL_SCANCODE_VOLUMEDOWN: return Keyboard::Keys::VolumeDown;
            case SDL_SCANCODE_VOLUMEUP: return Keyboard::Keys::VolumeUp;
            case SDL_SCANCODE_MEDIA_NEXT_TRACK: return Keyboard::Keys::MediaNextTrack;
            case SDL_SCANCODE_MEDIA_PREVIOUS_TRACK: return Keyboard::Keys::MediaPreviousTrack;
            case SDL_SCANCODE_MEDIA_STOP: return Keyboard::Keys::MediaStop;
            case SDL_SCANCODE_MEDIA_PLAY_PAUSE:
            case SDL_SCANCODE_MEDIA_PLAY: return Keyboard::Keys::MediaPlayPause;
            case SDL_SCANCODE_MEDIA_SELECT: return Keyboard::Keys::SelectMedia;
            case SDL_SCANCODE_AC_BACK: return Keyboard::Keys::BrowserBack;
            case SDL_SCANCODE_AC_FORWARD: return Keyboard::Keys::BrowserForward;
            case SDL_SCANCODE_AC_REFRESH: return Keyboard::Keys::BrowserRefresh;
            case SDL_SCANCODE_AC_STOP: return Keyboard::Keys::BrowserStop;
            case SDL_SCANCODE_AC_SEARCH: return Keyboard::Keys::BrowserSearch;
            case SDL_SCANCODE_AC_BOOKMARKS: return Keyboard::Keys::BrowserFavorites;
            case SDL_SCANCODE_AC_HOME: return Keyboard::Keys::BrowserHome;
            case SDL_SCANCODE_SLEEP: return Keyboard::Keys::Sleep;
            case SDL_SCANCODE_F1:  return Keyboard::Keys::F1;
            case SDL_SCANCODE_F2: return Keyboard::Keys::F2;
            case SDL_SCANCODE_F3: return Keyboard::Keys::F3;
            case SDL_SCANCODE_F4: return Keyboard::Keys::F4;
            case SDL_SCANCODE_F5: return Keyboard::Keys::F5;
            case SDL_SCANCODE_F6: return Keyboard::Keys::F6;
            case SDL_SCANCODE_F7: return Keyboard::Keys::F7;
            case SDL_SCANCODE_F8: return Keyboard::Keys::F8;
            case SDL_SCANCODE_F9: return Keyboard::Keys::F9;
            case SDL_SCANCODE_F10: return Keyboard::Keys::F10;
            case SDL_SCANCODE_F11: return Keyboard::Keys::F11;
            case SDL_SCANCODE_F12: return Keyboard::Keys::F12;

            default: return Keyboard::Keys::None;
        }
    }
}


#pragma region Implementations
#if defined(USING_SDL)

//======================================================================================
// SDL3 keyboard implementation
//======================================================================================

class Keyboard::Impl
{
public:
    explicit Impl(Keyboard* owner) :
        mOwner(owner)
    {
        if (s_keyboard)
        {
            throw std::logic_error("Keyboard is a singleton");
        }

        s_keyboard = this;
    }

    Impl(Impl&&) = default;
    Impl& operator= (Impl&&) = default;

    Impl(Impl const&) = delete;
    Impl& operator= (Impl const&) = delete;

    ~Impl()
    {
        s_keyboard = nullptr;
    }

    void GetState(State& state) const
    {
        state = {};

        int numkeys = 0;
        const bool* keyStates = SDL_GetKeyboardState(&numkeys);
        if (keyStates == nullptr)
            return;

        for (int sc = 0; sc < numkeys; ++sc)
        {
            if (!keyStates[sc])
                continue;

            const Keys key = SDLScancodeToKey(static_cast<SDL_Scancode>(sc));
            if (key != Keys::None)
            {
                KeyDown(static_cast<int>(key), state);
            }
        }
    }

    void Reset() noexcept
    {
        SDL_ResetKeyboard();
    }

    bool IsConnected() const
    {
        return SDL_HasKeyboard();
    }

    Keyboard*   mOwner;

    static Keyboard::Impl* s_keyboard;
};

Keyboard::Impl* Keyboard::Impl::s_keyboard = nullptr;

#elif defined(USING_GAMEINPUT)

#include <GameInput.h>

//======================================================================================
// GameInput
//======================================================================================

class Keyboard::Impl
{
public:
    Impl(Keyboard* owner) :
        mOwner(owner),
        mConnected(0),
        mDeviceToken(0),
        mKeyState{}
    {
        if (s_keyboard)
        {
            throw std::logic_error("Keyboard is a singleton");
        }

        s_keyboard = this;

        HRESULT hr = GameInputCreate(mGameInput.GetAddressOf());
        if (SUCCEEDED(hr))
        {
            ThrowIfFailed(mGameInput->RegisterDeviceCallback(
                nullptr,
                GameInputKindKeyboard,
                GameInputDeviceConnected,
                GameInputBlockingEnumeration,
                this,
                OnGameInputDevice,
                &mDeviceToken));
        }
        else
        {
            DebugTrace("ERROR: GameInputCreate [keyboard] failed with %08X\n", static_cast<unsigned int>(hr));
        #ifdef _GAMING_XBOX
            ThrowIfFailed(hr);
        #elif defined(_DEBUG)
            DebugTrace(
                "\t**** Check that the 'GameInput Service' is running on this system.     ****\n"
                "\t**** NOTE: No keys will be returned and IsConnected will return false. ****\n"
            );
        #endif
        }
    }

    Impl(Impl&&) = default;
    Impl& operator= (Impl&&) = default;

    Impl(Impl const&) = delete;
    Impl& operator= (Impl const&) = delete;

    ~Impl()
    {
        if (mDeviceToken)
        {
            if (mGameInput)
            {
                if (!mGameInput->UnregisterCallback(mDeviceToken, UINT64_MAX))
                {
                    DebugTrace("ERROR: GameInput::UnregisterCallback [keyboard] failed");
                }
            }

            mDeviceToken = 0;
        }

        s_keyboard = nullptr;
    }

    void GetState(State& state) const
    {
        state = {};

        if (!mGameInput)
            return;

        ComPtr<IGameInputReading> reading;
        if (SUCCEEDED(mGameInput->GetCurrentReading(GameInputKindKeyboard, nullptr, reading.GetAddressOf())))
        {
            uint32_t readCount = reading->GetKeyState(c_MaxSimultaneousKeys, mKeyState);
            for (size_t j = 0; j < readCount; ++j)
            {
                int vk = static_cast<int>(mKeyState[j].virtualKey);

                // Workaround for known issues with VK_RSHIFT and VK_NUMLOCK
                if (vk == 0)
                {
                    switch (mKeyState[j].scanCode)
                    {
                    case 0xe036: vk = VK_RSHIFT; break;
                    case 0xe045: vk = VK_NUMLOCK; break;
                    default: break;
                    }
                }

                KeyDown(vk, state);
            }
        }
    }

    void Reset() noexcept
    {
    }

    bool IsConnected() const
    {
        return mConnected > 0;
    }

    Keyboard*       mOwner;
    uint32_t        mConnected;

    static Keyboard::Impl* s_keyboard;

private:
    static constexpr size_t     c_MaxSimultaneousKeys = 16;

    ComPtr<IGameInput>          mGameInput;
    GameInputCallbackToken      mDeviceToken;

    mutable GameInputKeyState   mKeyState[c_MaxSimultaneousKeys];

    static void CALLBACK OnGameInputDevice(
        _In_ GameInputCallbackToken,
        _In_ void * context,
        _In_ IGameInputDevice *,
        _In_ uint64_t,
        _In_ GameInputDeviceStatus currentStatus,
        _In_ GameInputDeviceStatus) noexcept
    {
        auto impl = reinterpret_cast<Keyboard::Impl*>(context);

        if (currentStatus & GameInputDeviceConnected)
        {
            ++impl->mConnected;
        }
        else if (impl->mConnected > 0)
        {
            --impl->mConnected;
        }
    }
};


Keyboard::Impl* Keyboard::Impl::s_keyboard = nullptr;


void Keyboard::ProcessMessage(UINT, WPARAM, LPARAM)
{
    // GameInput for Keyboard doesn't require Win32 messages, but this simplifies integration.
}


#elif defined(USING_COREWINDOW)

//======================================================================================
// Windows Store or Universal Windows Platform (UWP) app implementation
//======================================================================================

//
// For a Windows Store app or Universal Windows Platform (UWP) app, add the following:
//
// void App::SetWindow(CoreWindow^ window )
// {
//     m_keyboard->SetWindow(window);
// }
//

#include <Windows.Devices.Input.h>

class Keyboard::Impl
{
public:
    Impl(Keyboard* owner) :
        mState{},
        mOwner(owner),
        mAcceleratorKeyToken{},
        mActivatedToken{}
    {
        if (s_keyboard)
        {
            throw std::logic_error("Keyboard is a singleton");
        }

        s_keyboard = this;
    }

    ~Impl()
    {
        s_keyboard = nullptr;

        RemoveHandlers();
    }

    void GetState(State& state) const
    {
        memcpy(&state, &mState, sizeof(State));
    }

    void Reset() noexcept
    {
        memset(&mState, 0, sizeof(State));
    }

    bool IsConnected() const
    {
        using namespace Microsoft::WRL;
        using namespace Microsoft::WRL::Wrappers;
        using namespace ABI::Windows::Devices::Input;
        using namespace ABI::Windows::Foundation;

        ComPtr<IKeyboardCapabilities> caps;
        HRESULT hr = RoActivateInstance(HStringReference(RuntimeClass_Windows_Devices_Input_KeyboardCapabilities).Get(), &caps);
        ThrowIfFailed(hr);

        INT32 value;
        if (SUCCEEDED(caps->get_KeyboardPresent(&value)))
        {
            return value != 0;
        }

        return false;
    }

    void SetWindow(ABI::Windows::UI::Core::ICoreWindow* window)
    {
        using namespace Microsoft::WRL;
        using namespace Microsoft::WRL::Wrappers;
        using namespace ABI::Windows::UI::Core;

        if (mWindow.Get() == window)
            return;

        RemoveHandlers();

        mWindow = window;

        if (!window)
            return;

        typedef __FITypedEventHandler_2_Windows__CUI__CCore__CCoreWindow_Windows__CUI__CCore__CWindowActivatedEventArgs ActivatedHandler;
        HRESULT hr = window->add_Activated(Callback<ActivatedHandler>(Activated).Get(), &mActivatedToken);
        ThrowIfFailed(hr);

        ComPtr<ICoreDispatcher> dispatcher;
        hr = window->get_Dispatcher(dispatcher.GetAddressOf());
        ThrowIfFailed(hr);

        ComPtr<ICoreAcceleratorKeys> keys;
        hr = dispatcher.As(&keys);
        ThrowIfFailed(hr);

        typedef __FITypedEventHandler_2_Windows__CUI__CCore__CCoreDispatcher_Windows__CUI__CCore__CAcceleratorKeyEventArgs AcceleratorKeyHandler;
        hr = keys->add_AcceleratorKeyActivated(Callback<AcceleratorKeyHandler>(AcceleratorKeyEvent).Get(), &mAcceleratorKeyToken);
        ThrowIfFailed(hr);
    }

    State       mState;
    Keyboard*   mOwner;

    static Keyboard::Impl* s_keyboard;

private:
    ComPtr<ABI::Windows::UI::Core::ICoreWindow> mWindow;

    EventRegistrationToken mAcceleratorKeyToken;
    EventRegistrationToken mActivatedToken;

    void RemoveHandlers()
    {
        if (mWindow)
        {
            using namespace ABI::Windows::UI::Core;

            ComPtr<ICoreDispatcher> dispatcher;
            HRESULT hr = mWindow->get_Dispatcher(dispatcher.GetAddressOf());
            ThrowIfFailed(hr);

            std::ignore = mWindow->remove_Activated(mActivatedToken);
            mActivatedToken.value = 0;

            ComPtr<ICoreAcceleratorKeys> keys;
            hr = dispatcher.As(&keys);
            ThrowIfFailed(hr);

            std::ignore = keys->remove_AcceleratorKeyActivated(mAcceleratorKeyToken);
            mAcceleratorKeyToken.value = 0;
        }
    }

    static HRESULT Activated(IInspectable*, ABI::Windows::UI::Core::IWindowActivatedEventArgs*)
    {
        auto pImpl = Impl::s_keyboard;

        if (!pImpl)
            return S_OK;

        pImpl->Reset();

        return S_OK;
    }

    static HRESULT AcceleratorKeyEvent(IInspectable*, ABI::Windows::UI::Core::IAcceleratorKeyEventArgs* args)
    {
        using namespace ABI::Windows::System;
        using namespace ABI::Windows::UI::Core;

        auto pImpl = Impl::s_keyboard;

        if (!pImpl)
            return S_OK;

        CoreAcceleratorKeyEventType evtType;
        HRESULT hr = args->get_EventType(&evtType);
        ThrowIfFailed(hr);

        bool down = false;

        switch (evtType)
        {
        case CoreAcceleratorKeyEventType_KeyDown:
        case CoreAcceleratorKeyEventType_SystemKeyDown:
            down = true;
            break;

        case CoreAcceleratorKeyEventType_KeyUp:
        case CoreAcceleratorKeyEventType_SystemKeyUp:
            break;

        default:
            return S_OK;
        }

        CorePhysicalKeyStatus status;
        hr = args->get_KeyStatus(&status);
        ThrowIfFailed(hr);

        VirtualKey virtualKey;
        hr = args->get_VirtualKey(&virtualKey);
        ThrowIfFailed(hr);

        int vk = static_cast<int>(virtualKey);

        switch (vk)
        {
        case VK_SHIFT:
            vk = (status.ScanCode == 0x36) ? VK_RSHIFT : VK_LSHIFT;
            if (!down)
            {
                // Workaround to ensure left vs. right shift get cleared when both were pressed at same time
                KeyUp(VK_LSHIFT, pImpl->mState);
                KeyUp(VK_RSHIFT, pImpl->mState);
            }
            break;

        case VK_CONTROL:
            vk = (status.IsExtendedKey) ? VK_RCONTROL : VK_LCONTROL;
            break;

        case VK_MENU:
            vk = (status.IsExtendedKey) ? VK_RMENU : VK_LMENU;
            break;
        }

        if (down)
        {
            KeyDown(vk, pImpl->mState);
        }
        else
        {
            KeyUp(vk, pImpl->mState);
        }

        return S_OK;
    }
};


Keyboard::Impl* Keyboard::Impl::s_keyboard = nullptr;


void Keyboard::SetWindow(ABI::Windows::UI::Core::ICoreWindow* window)
{
    pImpl->SetWindow(window);
}


#else

//======================================================================================
// Win32 desktop implementation
//======================================================================================

//
// For a Win32 desktop application, call this function from your Window Message Procedure
//
// LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
// {
//     switch (message)
//     {
//
//     case WM_ACTIVATE:
//     case WM_ACTIVATEAPP:
//         Keyboard::ProcessMessage(message, wParam, lParam);
//         break;
//
//     case WM_KEYDOWN:
//     case WM_SYSKEYDOWN:
//     case WM_KEYUP:
//     case WM_SYSKEYUP:
//         Keyboard::ProcessMessage(message, wParam, lParam);
//         break;
//
//     }
// }
//

class Keyboard::Impl
{
public:
    Impl(Keyboard* owner) :
        mState{},
        mOwner(owner)
    {
        if (s_keyboard)
        {
            throw std::logic_error("Keyboard is a singleton");
        }

        s_keyboard = this;
    }

    Impl(Impl&&) = default;
    Impl& operator= (Impl&&) = default;

    Impl(Impl const&) = delete;
    Impl& operator= (Impl const&) = delete;

    ~Impl()
    {
        s_keyboard = nullptr;
    }

    void GetState(State& state) const
    {
        memcpy(&state, &mState, sizeof(State));
    }

    void Reset() noexcept
    {
        memset(&mState, 0, sizeof(State));
    }

    bool IsConnected() const
    {
        return true;
    }

    State           mState;
    Keyboard*       mOwner;

    static Keyboard::Impl* s_keyboard;
};


Keyboard::Impl* Keyboard::Impl::s_keyboard = nullptr;


void Keyboard::ProcessMessage(UINT message, WPARAM wParam, LPARAM lParam)
{
    auto pImpl = Impl::s_keyboard;

    if (!pImpl)
        return;

    bool down = false;

    switch (message)
    {
    case WM_ACTIVATE:
    case WM_ACTIVATEAPP:
        pImpl->Reset();
        return;

    case WM_KEYDOWN:
    case WM_SYSKEYDOWN:
        down = true;
        break;

    case WM_KEYUP:
    case WM_SYSKEYUP:
        break;

    default:
        return;
    }

    int vk = LOWORD(wParam);
    // We want to distinguish left and right shift/ctrl/alt keys
    switch (vk)
    {
    case VK_SHIFT:
    case VK_CONTROL:
    case VK_MENU:
        {
            if (vk == VK_SHIFT && !down)
            {
                // Workaround to ensure left vs. right shift get cleared when both were pressed at same time
                KeyUp(VK_LSHIFT, pImpl->mState);
                KeyUp(VK_RSHIFT, pImpl->mState);
            }

            bool isExtendedKey = (HIWORD(lParam) & KF_EXTENDED) == KF_EXTENDED;
            int scanCode = LOBYTE(HIWORD(lParam)) | (isExtendedKey ? 0xe000 : 0);
            vk = LOWORD(MapVirtualKeyW(static_cast<UINT>(scanCode), MAPVK_VSC_TO_VK_EX));
        }
        break;
    }

    if (down)
    {
        KeyDown(vk, pImpl->mState);
    }
    else
    {
        KeyUp(vk, pImpl->mState);
    }
}

#endif
#pragma endregion

#pragma warning( disable : 4355 )

// Public constructor.
Keyboard::Keyboard() noexcept(false)
    : pImpl(std::make_unique<Impl>(this))
{
}


// Move constructor.
Keyboard::Keyboard(Keyboard&& moveFrom) noexcept
    : pImpl(std::move(moveFrom.pImpl))
{
    pImpl->mOwner = this;
}


// Move assignment.
Keyboard& Keyboard::operator= (Keyboard&& moveFrom) noexcept
{
    pImpl = std::move(moveFrom.pImpl);
    pImpl->mOwner = this;
    return *this;
}


// Public destructor.
Keyboard::~Keyboard() = default;


Keyboard::State Keyboard::GetState() const
{
    State state;
    pImpl->GetState(state);
    return state;
}


void Keyboard::Reset() noexcept
{
    pImpl->Reset();
}


bool Keyboard::IsConnected() const
{
    return pImpl->IsConnected();
}

Keyboard& Keyboard::Get()
{
    if (!Impl::s_keyboard || !Impl::s_keyboard->mOwner)
        throw std::logic_error("Keyboard singleton not created");

    return *Impl::s_keyboard->mOwner;
}



//======================================================================================
// KeyboardStateTracker
//======================================================================================

void Keyboard::KeyboardStateTracker::Update(const State& state) noexcept
{
    auto currPtr = reinterpret_cast<const uint32_t*>(&state);
    auto prevPtr = reinterpret_cast<const uint32_t*>(&lastState);
    auto releasedPtr = reinterpret_cast<uint32_t*>(&released);
    auto pressedPtr = reinterpret_cast<uint32_t*>(&pressed);
    for (size_t j = 0; j < (256 / 32); ++j)
    {
        *pressedPtr = *currPtr & ~(*prevPtr);
        *releasedPtr = ~(*currPtr) & *prevPtr;

        ++currPtr;
        ++prevPtr;
        ++releasedPtr;
        ++pressedPtr;
    }

    lastState = state;
}

void Keyboard::KeyboardStateTracker::Reset() noexcept
{
    memset(this, 0, sizeof(KeyboardStateTracker));
}
