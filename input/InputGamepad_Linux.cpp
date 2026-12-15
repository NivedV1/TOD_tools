#include "InputGamepad_Linux.h"

#include <cstring>

InputGamepad_Linux::InputGamepad_Linux()
    : m_Controller(nullptr), m_Buttons{}, m_Axes{}
{
}

InputGamepad_Linux::~InputGamepad_Linux()
{
    Close();
}

bool InputGamepad_Linux::Open(int index)
{
    Close();
    // The engine window initializes video and audio before input devices.
    if (!SDL_WasInit(SDL_INIT_GAMECONTROLLER) && SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER) != 0)
        return false;
    if (index < 0 || index >= SDL_NumJoysticks())
        return false;
    if (!SDL_IsGameController(index))
        return false;
    m_Controller = SDL_GameControllerOpen(index);
    return m_Controller != nullptr;
}

void InputGamepad_Linux::Close()
{
    if (m_Controller)
    {
        SDL_GameControllerClose(m_Controller);
        m_Controller = nullptr;
    }
    std::memset(m_Buttons, 0, sizeof(m_Buttons));
    std::memset(m_Axes, 0, sizeof(m_Axes));
}

void InputGamepad_Linux::Process()
{
    if (!m_Controller)
        return;

    SDL_GameControllerUpdate();
    // SDL's enum order differs from the serialized control IDs. L2/R2
    // occupy slots 8 and 9 and come from analog axes below.
    static constexpr SDL_GameControllerButton buttons[] = {
        SDL_CONTROLLER_BUTTON_BACK, SDL_CONTROLLER_BUTTON_LEFTSTICK,
        SDL_CONTROLLER_BUTTON_RIGHTSTICK, SDL_CONTROLLER_BUTTON_START,
        SDL_CONTROLLER_BUTTON_DPAD_UP, SDL_CONTROLLER_BUTTON_DPAD_RIGHT,
        SDL_CONTROLLER_BUTTON_DPAD_DOWN, SDL_CONTROLLER_BUTTON_DPAD_LEFT,
        SDL_CONTROLLER_BUTTON_INVALID, SDL_CONTROLLER_BUTTON_INVALID,
        SDL_CONTROLLER_BUTTON_LEFTSHOULDER, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER,
        SDL_CONTROLLER_BUTTON_Y, SDL_CONTROLLER_BUTTON_B,
        SDL_CONTROLLER_BUTTON_A, SDL_CONTROLLER_BUTTON_X, SDL_CONTROLLER_BUTTON_GUIDE,
    };
    static_assert(SDL_arraysize(buttons) == SDL_arraysize(m_Buttons));
    for (unsigned i = 0; i < SDL_arraysize(buttons); ++i)
        if (buttons[i] != SDL_CONTROLLER_BUTTON_INVALID)
            m_Buttons[i] = SDL_GameControllerGetButton(m_Controller, buttons[i]) != 0;
    const SDL_GameControllerAxis axes[] = {
        SDL_CONTROLLER_AXIS_LEFTX, SDL_CONTROLLER_AXIS_LEFTY,
        SDL_CONTROLLER_AXIS_RIGHTX, SDL_CONTROLLER_AXIS_RIGHTY,
        SDL_CONTROLLER_AXIS_TRIGGERLEFT, SDL_CONTROLLER_AXIS_TRIGGERRIGHT,
    };
    for (unsigned i = 0; i < SDL_arraysize(axes); ++i)
    {
        const Sint16 value = SDL_GameControllerGetAxis(m_Controller, axes[i]);
        m_Axes[i] = value < 0 ? static_cast<float>(value) / 32768.0f
                              : static_cast<float>(value) / 32767.0f;
    }
    m_Buttons[8] = m_Axes[4] > .3f;
    m_Buttons[9] = m_Axes[5] > .3f;
}

bool InputGamepad_Linux::IsButtonDown(int button) const
{
    return button >= 0 && button < int(SDL_arraysize(m_Buttons)) && m_Buttons[button];
}

float InputGamepad_Linux::Axis(int axis) const
{
    return axis >= 0 && axis < int(SDL_arraysize(m_Axes)) ? m_Axes[axis] : 0.0f;
}

const char* InputGamepad_Linux::Name() const
{
    return m_Controller ? SDL_GameControllerName(m_Controller) : nullptr;
}

int InputGamepad_Linux::ConnectedCount()
{
    return SDL_NumJoysticks();
}
