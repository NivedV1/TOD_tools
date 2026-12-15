#pragma once

#include <SDL2/SDL.h>

// SDL2 input presented in the engine's button order, with Guide last.
class InputGamepad_Linux
{
public:
    InputGamepad_Linux();
    ~InputGamepad_Linux();

    bool Open(int index);
    void Close();
    void Process();

    bool IsOpen() const { return m_Controller != nullptr; }
    bool IsButtonDown(int button) const;
    float Axis(int axis) const;
    const char* Name() const;

    static int ConnectedCount();

private:
    SDL_GameController* m_Controller;
    bool     m_Buttons[17];
    float    m_Axes[6];
};
