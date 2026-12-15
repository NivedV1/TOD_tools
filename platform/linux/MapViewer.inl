#include "MapViewerHud.h"
// Included by Scene.cpp so the viewer can reuse the engine camera convention.
namespace
{
struct MapViewer
{
    Vector4f home{0, 0, 0, 1}, eye;
    float yaw = 0, pitch = .65f;
    bool ready = false;
    bool showHud = true, hHeld = false;

    // Load the parent block first, then place the eye above the selected geometry.
    void Load(Scene& scene, const char* name)
    {
        Node* area = nullptr;
        std::vector<Node*> folders{&scene};
        while (!folders.empty())
        {
            Node* n = folders.back();
            folders.pop_back();
            for (Node* child = n->m_FirstChild; child; child = child->m_NextSibling)
                folders.push_back(child);
            // Hide the base scene's menu and fade overlays before loading map sprites.
            if (EntityType::IsParentOf(tSprite, n) || EntityType::IsParentOf(tTextBox, n))
                n->m_Flags.Invisible = 1;
            if (EntityType::IsParentOf(tFolder, n) && n->GetName() && ((Folder_*)n)->GetBlockId())
            {
                if (!strcasecmp(n->GetName(), name))
                    area = n;
            }
        }
        Node* main = nullptr;
        if (area && EntityType::IsParentOf(tFolder, area) && area->m_Parent)
            for (Node* n = area->m_Parent->m_FirstChild; n; n = n->m_NextSibling)
                if (EntityType::IsParentOf(tFolder, n) && ((Folder_*)n)->GetBlockId() == 1)
                    main = n;
        if (!main || (area != main && ((Folder_*)area)->GetBlockId() != 2))
        {
            fprintf(stderr, "[viewer] Cannot find map folder %s\n", name);
            std::exit(2);
        }
        scene.LoadMap(0, main);
        if (main != area)
            scene.LoadMap(1, area);
        scene.UpdateLoadedBlocks_Impl(1, nullptr);
        std::vector<Vector4f> points;
        std::vector<Node*> stack{area};
        while (!stack.empty())
        {
            Node* n = stack.back();
            stack.pop_back();
            for (Node* child = n->m_FirstChild; child; child = child->m_NextSibling)
                stack.push_back(child);
            if (!EntityType::IsParentOf(tModel, n))
                continue;
            Vector4f p;
            n->GetWorldPos(p);
            if (std::isfinite(p.x) && std::isfinite(p.y) && std::isfinite(p.z))
                points.push_back(p);
        }
        // Outlying scenery and distant helper models can skew the mean.
        const int count = points.size();
        if (count)
            for (auto axis : {&Vector4f::x, &Vector4f::y, &Vector4f::z})
            {
                auto mid = points.begin() + count / 2;
                std::nth_element(points.begin(), mid, points.end(),
                    [axis](const Vector4f& a, const Vector4f& b) { return a.*axis < b.*axis; });
                home.*axis = (*mid).*axis;
            }
        home.y += 16;
        home.z -= 18;
        // Move the starting view clear of the jungle canopy and downtown roof.
        if (!strcasecmp(name, "SUBMAP01_Map09_Jungle"))
        {
            home.y -= 7;
            home.z += 10;
        }
        if (!strcasecmp(name, "SUBMAP02_Map02_LosToros_Downtown"))
            home.x -= 25;
        eye = home;
        fprintf(stderr, "[viewer] %s models=%d eye=%.1f %.1f %.1f\n", name, count, eye.x, eye.y, eye.z);
        ready = true;
    }

    // Fly through the static map without running the gameplay or movie threads.
    void Tick(Camera* camera, float dt)
    {
        const auto* k = SDL_GetKeyboardState(nullptr);
        int dx, dy;
        SDL_GetRelativeMouseState(&dx, &dy);
        if (SDL_GetKeyboardFocus() && !SDL_GetRelativeMouseMode())
            SDL_SetRelativeMouseMode(SDL_TRUE);
        yaw += dx * .003f + dt * 1.6f * (k[SDL_SCANCODE_RIGHT] - k[SDL_SCANCODE_LEFT]);
        pitch = std::clamp(pitch + dy * .003f + dt * 1.6f * (k[SDL_SCANCODE_DOWN] - k[SDL_SCANCODE_UP]), -1.55f, 1.55f);
        float step = dt * (k[SDL_SCANCODE_LSHIFT] ? 65 : k[SDL_SCANCODE_LCTRL] ? 3 : 15);
        float forward = step * (k[SDL_SCANCODE_W] - k[SDL_SCANCODE_S]);
        float side = step * (k[SDL_SCANCODE_D] - k[SDL_SCANCODE_A]);
        eye.x += forward * cosf(pitch) * sinf(yaw) + side * cosf(yaw);
        eye.z += forward * cosf(pitch) * cosf(yaw) - side * sinf(yaw);
        eye.y += step * (k[SDL_SCANCODE_E] - k[SDL_SCANCODE_Q]) - forward * sinf(pitch);
        if (k[SDL_SCANCODE_R])
        {
            eye = home;
            yaw = 0;
            pitch = .65f;
        }
        camera->SetPos(eye);
        AimFollowCamera(camera, yaw, pitch);
        Camera::StoreActiveCameraPosition();
        if (k[SDL_SCANCODE_H] && !hHeld)
            showHud = !showHud;
        hHeld = k[SDL_SCANCODE_H];
        MapViewerHud::visible = showHud;
        MapViewerHud::x = eye.x;
        MapViewerHud::y = eye.y;
        MapViewerHud::z = eye.z;
        MapViewerHud::yaw = yaw;
        MapViewerHud::pitch = pitch;
    }
};
}
