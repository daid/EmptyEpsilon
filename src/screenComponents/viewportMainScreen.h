#pragma once

#include "viewport3d.h"

class GuiViewportMainScreen : public GuiViewport3D
{
public:
    enum class SyncState
    {
        Synchronized,
        NotSynchronized
    };

    enum class CameraFacing
    {
        Front,
        Back,
        Left,
        Right,
        Target
    };

    GuiViewportMainScreen(GuiContainer* owner, string id, SyncState sync_state = SyncState::Synchronized);

    virtual void onDraw(sp::RenderTarget& target) override;

    // Local-only camera facing control. Only takes effect when this viewport
    // is NotSynchronized; a Synchronized viewport follows the ship's
    // replicated main screen setting instead.
    void setCameraFacing(CameraFacing facing);
    CameraFacing getCameraFacing() const { return camera_facing; }
    SyncState getSyncState() const { return sync_state; }

    bool first_person = false;

    constexpr static uint8_t flag_callsigns = 0x04;
    constexpr static uint8_t flag_headings  = 0x02;
    constexpr static uint8_t flag_spacedust = 0x01;

private:
    SyncState sync_state;
    CameraFacing camera_facing = CameraFacing::Front;

    glm::vec2 tot_coordinates{0.0f, 0.0f};
    const float linger_period = 3.0f;
    float linger_timer = 0.0f;
    float previous_draw = 0.0f;
};
