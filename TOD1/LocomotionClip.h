#pragma once

#include <directxmath/include/DirectXMath.h>
#include <vector>
#include <cstdint>
#include <cstddef>

// Owned samples survive relocation of compiled animation blocks. Only the
// standard biped tracks are used by the Linux movement controller.
struct LocomotionClip
{
    struct Frame
    {
        DirectX::XMFLOAT4 rotation[49]{};
        float hipHeight = 0.f;
    };
    std::vector<Frame> frames;
    float fps = 0.f;

    // Read packed joint samples from a bounded compiled animation record.
    bool Decode(const uint8_t* base, size_t extent);

    // Select the shared in-place clips populated during animation loading.
    enum Action { Idle, Walk, Run, Crouch, Jump, RunningJump, Count };
    static LocomotionClip& Get(Action action);
};
