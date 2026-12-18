#include "../platform/linux/Platform_Linux.h"
// SDL2 implementation of the DirectInput keyboard wrapper.
#include "InputKeyboard.h"
#include <SDL2/SDL.h>
#include <cstring>

Input::Keyboard* g_InputKeyboard = nullptr;

namespace
{
    struct KeyMapping
    {
        Uint8 directInput;
        SDL_Scancode sdl;
    };

    // DirectInput scan codes and SDL scancodes are different namespaces.
    // Translate the standard keyboard set into the engine's DIK_* slots.
    constexpr KeyMapping kKeyMappings[] = {
        {0x01, SDL_SCANCODE_ESCAPE}, {0x02, SDL_SCANCODE_1}, {0x03, SDL_SCANCODE_2},
        {0x04, SDL_SCANCODE_3}, {0x05, SDL_SCANCODE_4}, {0x06, SDL_SCANCODE_5},
        {0x07, SDL_SCANCODE_6}, {0x08, SDL_SCANCODE_7}, {0x09, SDL_SCANCODE_8},
        {0x0a, SDL_SCANCODE_9}, {0x0b, SDL_SCANCODE_0}, {0x0c, SDL_SCANCODE_MINUS},
        {0x0d, SDL_SCANCODE_EQUALS}, {0x0e, SDL_SCANCODE_BACKSPACE}, {0x0f, SDL_SCANCODE_TAB},
        {0x10, SDL_SCANCODE_Q}, {0x11, SDL_SCANCODE_W}, {0x12, SDL_SCANCODE_E},
        {0x13, SDL_SCANCODE_R}, {0x14, SDL_SCANCODE_T}, {0x15, SDL_SCANCODE_Y},
        {0x16, SDL_SCANCODE_U}, {0x17, SDL_SCANCODE_I}, {0x18, SDL_SCANCODE_O},
        {0x19, SDL_SCANCODE_P}, {0x1a, SDL_SCANCODE_LEFTBRACKET}, {0x1b, SDL_SCANCODE_RIGHTBRACKET},
        {0x1c, SDL_SCANCODE_RETURN}, {0x1d, SDL_SCANCODE_LCTRL}, {0x1e, SDL_SCANCODE_A},
        {0x1f, SDL_SCANCODE_S}, {0x20, SDL_SCANCODE_D}, {0x21, SDL_SCANCODE_F},
        {0x22, SDL_SCANCODE_G}, {0x23, SDL_SCANCODE_H}, {0x24, SDL_SCANCODE_J},
        {0x25, SDL_SCANCODE_K}, {0x26, SDL_SCANCODE_L}, {0x27, SDL_SCANCODE_SEMICOLON},
        {0x28, SDL_SCANCODE_APOSTROPHE}, {0x29, SDL_SCANCODE_GRAVE}, {0x2a, SDL_SCANCODE_LSHIFT},
        {0x2b, SDL_SCANCODE_BACKSLASH}, {0x2c, SDL_SCANCODE_Z}, {0x2d, SDL_SCANCODE_X},
        {0x2e, SDL_SCANCODE_C}, {0x2f, SDL_SCANCODE_V}, {0x30, SDL_SCANCODE_B},
        {0x31, SDL_SCANCODE_N}, {0x32, SDL_SCANCODE_M}, {0x33, SDL_SCANCODE_COMMA},
        {0x34, SDL_SCANCODE_PERIOD}, {0x35, SDL_SCANCODE_SLASH}, {0x36, SDL_SCANCODE_RSHIFT},
        {0x37, SDL_SCANCODE_KP_MULTIPLY}, {0x38, SDL_SCANCODE_LALT}, {0x39, SDL_SCANCODE_SPACE},
        {0x3a, SDL_SCANCODE_CAPSLOCK}, {0x3b, SDL_SCANCODE_F1}, {0x3c, SDL_SCANCODE_F2},
        {0x3d, SDL_SCANCODE_F3}, {0x3e, SDL_SCANCODE_F4}, {0x3f, SDL_SCANCODE_F5},
        {0x40, SDL_SCANCODE_F6}, {0x41, SDL_SCANCODE_F7}, {0x42, SDL_SCANCODE_F8},
        {0x43, SDL_SCANCODE_F9}, {0x44, SDL_SCANCODE_F10}, {0x45, SDL_SCANCODE_NUMLOCKCLEAR},
        {0x46, SDL_SCANCODE_SCROLLLOCK}, {0x47, SDL_SCANCODE_KP_7}, {0x48, SDL_SCANCODE_KP_8},
        {0x49, SDL_SCANCODE_KP_9}, {0x4a, SDL_SCANCODE_KP_MINUS}, {0x4b, SDL_SCANCODE_KP_4},
        {0x4c, SDL_SCANCODE_KP_5}, {0x4d, SDL_SCANCODE_KP_6}, {0x4e, SDL_SCANCODE_KP_PLUS},
        {0x4f, SDL_SCANCODE_KP_1}, {0x50, SDL_SCANCODE_KP_2}, {0x51, SDL_SCANCODE_KP_3},
        {0x52, SDL_SCANCODE_KP_0}, {0x53, SDL_SCANCODE_KP_PERIOD}, {0x57, SDL_SCANCODE_F11},
        {0x58, SDL_SCANCODE_F12}, {0x9c, SDL_SCANCODE_KP_ENTER}, {0x9d, SDL_SCANCODE_RCTRL},
        {0xb5, SDL_SCANCODE_KP_DIVIDE}, {0xb7, SDL_SCANCODE_PRINTSCREEN}, {0xb8, SDL_SCANCODE_RALT},
        {0xc7, SDL_SCANCODE_HOME}, {0xc8, SDL_SCANCODE_UP}, {0xc9, SDL_SCANCODE_PAGEUP},
        {0xcb, SDL_SCANCODE_LEFT}, {0xcd, SDL_SCANCODE_RIGHT}, {0xcf, SDL_SCANCODE_END},
        {0xd0, SDL_SCANCODE_DOWN}, {0xd1, SDL_SCANCODE_PAGEDOWN}, {0xd2, SDL_SCANCODE_INSERT},
        {0xd3, SDL_SCANCODE_DELETE}, {0xdb, SDL_SCANCODE_LGUI}, {0xdc, SDL_SCANCODE_RGUI},
        {0xdd, SDL_SCANCODE_APPLICATION},
    };
}

const char* Input::Keyboard::KeyboardButtons[] = {
    "-none-", "ESCAPE", "1", "2", "3",
    "4", "5", "6", "7", "8",
    "9", "0", "-", "=", "BACKSPACE",
    "TAB", "Q", "W", "E", "R",
    "T", "Y", "U", "I", "O",
    "P", "[", "]", "RETURN", "LCONTROL",
    "A", "S", "D", "F", "G",
    "H", "J", "K", "L", ";",
    "'", "r", "LSHIFT", "\\", "Z",
    "X", "C", "V", "B", "N",
    "M", ",", ".", "/", "RSHIFT",
    "NUMPAD*", "LALT", "SPACE", "CAPSLOCK", "F1",
    "F2", "F3", "F4", "F5", "F6",
    "F7", "F8", "F9", "F10", "NUMLOCK",
    "SCROLLOCK", "NUMPAD7", "NUMPAD8", "NUMPAD9", "NUMPAD-",
    "NUMPAD4", "NUMPAD5", "NUMPAD6", "NUMPAD+", "NUMPAD1",
    "NUMPAD2", "NUMPAD3", "NUMPAD0", "NUMPAD.", nullptr, nullptr, "EM102",
    "F11", "F12"
};

Input::Keyboard::Keyboard()
    : m_Acquired(false), m_DirectInputDeviceInterface(nullptr),
      m_DirectInputDevice(nullptr), m_DataBuffer(nullptr), m_DataBufferSize(0)
{
    std::memset(m_ButtonStates, 0, sizeof(m_ButtonStates));
    std::memset(m_ButtonStates_1, 0, sizeof(m_ButtonStates_1));
    g_InputKeyboard = this;
}

Input::Keyboard::~Keyboard()
{
    if (g_InputKeyboard == this)
        g_InputKeyboard = nullptr;
}

void Input::Keyboard::Process()
{
    int keyCount = 0;
    const Uint8* keys = SDL_GetKeyboardState(&keyCount);
    if (!keys)
        return;

    //  Mirror the DirectInput semantics consumers expect (Control::* and
    //  the iskey* builtins): m_ButtonStates_1 holds the held level (0x80),
    //  m_ButtonStates holds pressed(1)/released(2) edge bits for this
    //  frame, derived from the level transition since the last Process().
    m_Acquired = true;
    for (const KeyMapping& mapping : kKeyMappings)
    {
        const int scancode = static_cast<int>(mapping.sdl);
        if (scancode < 0 || scancode >= keyCount)
            continue;

        const bool down = keys[scancode] != 0;
        const bool wasDown = (m_ButtonStates_1[mapping.directInput] & 0x80) != 0;
        unsigned char edges = 0;
        if ((down && !wasDown) || Platform_Linux::KeyWentDown(mapping.sdl))
            edges |= 1;
        if (!down && wasDown)
            edges |= 2;
        m_ButtonStates[mapping.directInput] = edges;
        m_ButtonStates_1[mapping.directInput] = down ? 0x80 : 0;
    }
}

void Input::Keyboard::Reset()
{
    //  Native @43A740 clears only the edge bits; the held level in
    //  m_ButtonStates_1 must survive so the next Process() can diff it.
    std::memset(m_ButtonStates, 0, sizeof(m_ButtonStates));
}

void Input::Keyboard::ResetKeyboardButtons()
{
    std::memset(m_ButtonStates, 0, sizeof(m_ButtonStates));
    std::memset(m_ButtonStates_1, 0, sizeof(m_ButtonStates_1));
}

void Input::Keyboard::UnacquireAndResetKeyboard()
{
    m_Acquired = false;
    ResetKeyboardButtons();
}

const char* Input::Keyboard::KeyboardButtonToStr(int keyCode)
{
    if (keyCode >= 0 && keyCode < int(sizeof(KeyboardButtons) / sizeof(*KeyboardButtons)))
        return KeyboardButtons[keyCode];
    switch (keyCode)
    {
    case 0x9c: return "NUMPADENTER";
    case 0x9d: return "RCONTROL";
    case 0xb5: return "NUMPAD/";
    case 0xb8: return "RALT";
    case 0xc7: return "HOME";
    case 0xc8: return "UP";
    case 0xc9: return "PAGEUP";
    case 0xcb: return "LEFT";
    case 0xcd: return "RIGHT";
    case 0xcf: return "END";
    case 0xd0: return "DOWN";
    case 0xd1: return "PAGEDOWN";
    case 0xd2: return "INSERT";
    case 0xd3: return "DELETE";
    default: return nullptr;
    }
}
