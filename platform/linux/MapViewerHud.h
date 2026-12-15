#pragma once

// The scene and GL presentation run on the same thread. Only the viewer
// publishes a pose, so the normal game and renderer tests leave this hidden.
namespace MapViewerHud
{
    inline bool visible = false;
    inline float x, y, z, yaw, pitch;
}
