// SDL2 implementation of the DirectInput mouse wrapper.
#include "InputMouse.h"
#include <SDL2/SDL.h>
#include <atomic>
#include <cstring>

Input::Mouse* g_InputMouse = nullptr;
const char* g_MouseButtons[] = {
    "LEFT", "RIGHT", "MIDDLE", "X1", "X2", "MOUSE_5", "MOUSE_6", "MOUSE_7",
    "WHEEL_UP", "WHEEL_DOWN"
};

namespace
{
    std::atomic<int> wheelDeltaThisFrame{0};

    int SDLCALL CaptureMouseWheel(void* userdata, SDL_Event* event)
    {
        if (userdata != g_InputMouse || !event || event->type != SDL_MOUSEWHEEL)
            return 1;
        const int delta = event->wheel.direction == SDL_MOUSEWHEEL_FLIPPED
                              ? -event->wheel.y
                              : event->wheel.y;
        wheelDeltaThisFrame.fetch_add(delta, std::memory_order_relaxed);
        return 1;
    }
}

Input::Mouse::Mouse()
    : m_Position_Z(0), m_FullscreenMousePosition{0, 0}, m_WindowedMousePosition{0, 0},
      m_Position_X(0), m_Position_Y(0), m_WindowsCaptured(0), m_ShouldBeProcessed(false),
      m_DirectInputInterface(nullptr), m_DirectInputDevice(nullptr),
      m_Acquired(false), m_Buffer(nullptr), m_BufferSize(0)
{
    std::memset(m_MouseButtons, 0, sizeof(m_MouseButtons));
    g_InputMouse = this;
    SDL_AddEventWatch(CaptureMouseWheel, this);
}

Input::Mouse::~Mouse()
{
    SDL_DelEventWatch(CaptureMouseWheel, this);
    if (g_InputMouse == this)
        g_InputMouse = nullptr;
}

void Input::Mouse::_Acquire() { m_Acquired = true; }

void Input::Mouse::UnacquireAndReset()
{
    m_Acquired = false;
    ResetButtonsState();
}

void Input::Mouse::SetWindowCapture(HWND window)
{
    m_WindowsCaptured = window ? 1 : 0;
}

void Input::Mouse::ReleaseWindowCapture()
{
    m_WindowsCaptured = 0;
}

void Input::Mouse::ResetButtonsState()
{
    std::memset(m_MouseButtons, 0, sizeof(m_MouseButtons));
    m_Position_Z = 0;
}

void Input::Mouse::Process()
{
    int x = 0, y = 0;
    Uint32 buttons = SDL_GetMouseState(&x, &y);
    m_Position_X = x;
    m_Position_Y = y;
    m_WindowedMousePosition = { x, y };
    m_FullscreenMousePosition = { x, y };

    //  Mirror the DirectInput buffered-event semantics consumers expect
    //  (Control MOUSE_BUTTON: &1 pressure, &2 pressed, &4 released):
    //  press frame -> 3, held -> 1, release frame -> 4. Previous levels
    //  are tracked separately because ResetButtonsState() clears
    //  m_MouseButtons every frame (native @43A790-area behaviour).
    m_ShouldBeProcessed = true;
    m_Acquired = true;
    static bool prevButtonDown[5] = {};
    const Uint32 masks[5] = { SDL_BUTTON(SDL_BUTTON_LEFT), SDL_BUTTON(SDL_BUTTON_RIGHT),
                              SDL_BUTTON(SDL_BUTTON_MIDDLE), SDL_BUTTON(SDL_BUTTON_X1), SDL_BUTTON(SDL_BUTTON_X2) };
    for (int i = 0; i < 5; ++i)
    {
        const bool down = (buttons & masks[i]) != 0;
        unsigned int bits = 0;
        if (down && !prevButtonDown[i])
            bits = 3;
        else if (down)
            bits = 1;
        else if (prevButtonDown[i])
            bits = 4;
        m_MouseButtons[i] = bits;
        prevButtonDown[i] = down;
    }

    const int wheelDelta = wheelDeltaThisFrame.exchange(0, std::memory_order_relaxed);
    m_Position_Z = wheelDelta;
    m_MouseButtons[8] = wheelDelta > 0 ? 6 : 0;
    m_MouseButtons[9] = wheelDelta < 0 ? 6 : 0;
}

const char* Input::Mouse::MouseButtonToStr(unsigned int button)
{
    if (button < 10)
        return g_MouseButtons[button];
    return "MOUSE_UNKNOWN";
}

const char* Input::Mouse::MousePositionTostr(unsigned int axis)
{
    if (axis == 0) return "MOUSE_POSITION_X";
    if (axis == 1) return "MOUSE_POSITION_Y";
    if (axis == 2) return "Z";
    return "AXIS_UNKNOWN";
}
