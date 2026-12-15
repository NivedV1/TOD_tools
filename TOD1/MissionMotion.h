#pragma once

#include "FollowCollision.h"

class Node;

// State for the Linux mission controller, shared only with the player's
// animation child. NPCs keep their independent pose and movement history.
struct MissionMotion
{
    using Point = FollowCollision::Point;
    const Node* player = nullptr;
    bool jumpHeld = false;
    bool airborne = false;
    bool crouched = false;
    bool walking = false;
    float velocity = 0.f;
    float lastGround = 0.f;
    static constexpr float CrouchHeight = 1.35f;

    // Query headroom from above the feet, excluding the supporting floor.
    static float Headroom(const FollowCollision& level, Point feet)
    {
        feet.y += .1f;
        return .1f + level.VerticalDistance(feet, 1, 4.f);
    }

    // Integrate the player's feet in short intervals so long frames do
    // not skip a landing, a low ceiling or the edge of a platform.
    Point Advance(const FollowCollision& level, Point pos, float dx, float dz,
                  float seconds, bool jump, bool crouch)
    {
        const bool pressed = jump && !jumpHeld;
        jumpHeld = jump;
        if (seconds <= 0)
            return pos;

        constexpr float height = FollowCollision::StandingHeight;
        constexpr float gravity = 12.f;
        const float room = Headroom(level, pos);
        crouched = !airborne && (crouch || (crouched && room < height));
        if (!airborne)
        {
            level.Ground(pos);
            lastGround = pos.y;
            if (pressed && !crouched && room > height + .08f &&
                level.VerticalDistance({pos.x, pos.y + .05f, pos.z}, -1, .1f) < .1f)
            {
                velocity = 4.8f;
                airborne = true;
            }
        }

        const int steps = std::max(1, int(std::ceil(seconds * 60.f)));
        const float dt = seconds / steps;
        for (int i = 0; i < steps; ++i)
        {
            const float bodyHeight = crouched ? CrouchHeight : height;
            const auto next = dx || dz ? level.Move(pos, dx / steps, dz / steps, bodyHeight, !airborne) : pos;
            float clearance = Headroom(level, next);
            if (clearance >= bodyHeight - .001f)
                pos = next;
            else
                clearance = Headroom(level, pos);

            // A missing render surface is not evidence of a bottomless pit.
            // Keep the last supported height until a lower floor is visible.
            const float drop = level.VerticalDistance({pos.x, pos.y + .05f, pos.z}, -1, 4.f);
            const float floor = drop < 4.f ? pos.y + .05f - drop : lastGround;
            if (!airborne && pos.y - floor > FollowCollision::Step)
                airborne = true;
            if (!airborne)
            {
                lastGround = pos.y;
                if (!dx && !dz)
                    break;
                continue;
            }
            const float rise = velocity * dt - .5f * gravity * dt * dt;
            velocity -= gravity * dt;
            if (rise > 0 && rise + height > clearance)
            {
                pos.y += std::max(0.f, clearance - height);
                velocity = 0;
            }
            else
                pos.y += rise;
            if (velocity <= 0 && pos.y <= floor)
            {
                lastGround = pos.y = floor;
                velocity = 0;
                airborne = false;
            }
        }
        return pos;
    }
};

inline MissionMotion missionMotion;
