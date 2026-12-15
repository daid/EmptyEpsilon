#include "viewportMainScreen.h"
#include "gameGlobalInfo.h"
#include "playerInfo.h"
#include "preferenceManager.h"
#include "components/collision.h"
#include "components/target.h"
#include "main.h"

GuiViewportMainScreen::GuiViewportMainScreen(GuiContainer* owner, string id, SyncState sync_state)
: GuiViewport3D(owner, id), sync_state(sync_state)
{
    uint8_t flags = PreferencesManager::get("main_screen_flags", "7").toInt();

    if (flags & flag_callsigns) showCallsigns();
    if (flags & flag_headings) showHeadings();
    if (flags & flag_spacedust) showSpacedust();

    first_person = PreferencesManager::get("first_person") == "1";
}

void GuiViewportMainScreen::setCameraFacing(CameraFacing facing)
{
    if (sync_state == SyncState::NotSynchronized)
        camera_facing = facing;
}

void GuiViewportMainScreen::onDraw(sp::RenderTarget& renderer)
{
    float delta = engine->getElapsedTime() - previous_draw;
    previous_draw = engine->getElapsedTime();

    if (my_spaceship)
    {
        auto transform = my_spaceship.getComponent<sp::Transform>();
        if (!transform) return;

        float target_camera_yaw = transform->getRotation();

        if (sync_state == SyncState::Synchronized)
        {
            auto pc = my_spaceship.getComponent<PlayerControl>();
            switch (pc ? pc->main_screen_setting : MainScreenSetting::Front)
            {
            case MainScreenSetting::Front:  camera_facing = CameraFacing::Front; break;
            case MainScreenSetting::Back:   camera_facing = CameraFacing::Back; break;
            case MainScreenSetting::Left:   camera_facing = CameraFacing::Left; break;
            case MainScreenSetting::Right:  camera_facing = CameraFacing::Right; break;
            case MainScreenSetting::Target: camera_facing = CameraFacing::Target; break;
            default: break;
            }
        }

        switch (camera_facing)
        {
        case CameraFacing::Back:  target_camera_yaw += 180.0f; break;
        case CameraFacing::Left:  target_camera_yaw -= 90.0f; break;
        case CameraFacing::Right: target_camera_yaw += 90.0f; break;
        case CameraFacing::Target:
        {
            auto target_ship = my_spaceship.getComponent<Target>();
            if ((target_ship && target_ship->entity) || linger_timer > 0.0f)
            {
                // Update ToT coordinates and reset linger period.
                if (target_ship && target_ship->entity)
                {
                    if (auto tt = target_ship->entity.getComponent<sp::Transform>())
                    {
                        linger_timer = linger_period;
                        tot_coordinates = tt->getPosition();
                    }
                    else linger_timer -= delta;
                }
                else linger_timer -= delta;

                // Point camera over ship's shoulder toward ToT or its last
                // recorded coordinates.
                target_camera_yaw = vec2ToAngle(transform->getPosition() - tot_coordinates) + 180.0f;
            }
            // Reset ToT coordinates
            else tot_coordinates = {0.0f, 0.0f};
            break;
        }
        default: break;
        }
        camera_pitch = 30.0f;

        float camera_ship_distance = 420.0f;
        float camera_ship_height = 420.0f;

        if (first_person)
        {
            float radius = 300.0f;
            auto physics = my_spaceship.getComponent<sp::Physics>();
            if (physics) radius = physics->getSize().x;
            camera_ship_distance = -radius;
            camera_ship_height = radius * 0.1f;
            camera_pitch = 0.0f;
        }

        auto cameraPosition2D = transform->getPosition() + vec2FromAngle(target_camera_yaw) * -camera_ship_distance;
        glm::vec3 targetCameraPosition(cameraPosition2D.x, cameraPosition2D.y, camera_ship_height);

        if (first_person)
        {
            camera_position = targetCameraPosition;
            camera_yaw = target_camera_yaw;
        }
        else
        {
            camera_position = camera_position * 0.9f + targetCameraPosition * 0.1f;
            camera_yaw += angleDifference(camera_yaw, target_camera_yaw) * 0.1f;
        }
    }

    GuiViewport3D::onDraw(renderer);
}
