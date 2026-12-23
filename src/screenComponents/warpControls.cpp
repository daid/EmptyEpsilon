#include <i18n.h>
#include "warpControls.h"
#include "playerInfo.h"
#include "powerDamageIndicator.h"

#include "gui/gui2_slider.h"
#include "gui/gui2_keyvaluedisplay.h"

#include "components/docking.h"
#include "components/warpdrive.h"

GuiWarpControls::GuiWarpControls(GuiContainer* owner, string id)
: GuiElement(owner, id)
{
    // Build warp request slider.
    slider = new GuiSlider(this, id + "_SLIDER", 1.0f, 0.0f, 0.0f,
        [this](float value)
        {
            // Round the slider value to an int.
            int warp_level = value;

            // Send a warp request command to our ship.
            if (my_spaceship) my_player_info->commandWarp(warp_level);

            // Set the slider value to the warp level.
            slider->setValue(warp_level);
        }
    );
    slider
        ->addSnapValue(0.0f, 0.5f)
        ->addSnapValue(1.0f, 0.5f)
        ->setSize(50.0f, GuiElement::GuiSizeMax);

    if (my_spaceship)
    {
        auto warp = my_spaceship.getComponent<WarpDrive>();
        // Set the slider's value to the current warp request.
        if (warp) slider->setValue(static_cast<float>(warp->getRequest()));
    }

    // Label the warp slider.
    label = new GuiKeyValueDisplay(this, id + "_LABEL", 0.5f, tr("slider", "Warp"), "0.0");
    label
        ->setTextSize(30.0f)
        ->setPosition(50.0f, 0.0f, sp::Alignment::TopLeft)
        ->setSize(40.0f, GuiElement::GuiSizeMax);

    // Prep the alert overlay.
    (new GuiPowerDamageIndicator(this, id + "_DPI", ShipSystem::Type::Warp, sp::Alignment::TopCenter))
        ->setSize(50.0f, GuiElement::GuiSizeMax);
}

void GuiWarpControls::onDraw(sp::RenderTarget& target)
{
    if (!my_spaceship) return;

    auto warp = my_spaceship.getComponent<WarpDrive>();
    if (!warp) return;

    // Update the label with the current warp factor.
    label->setValue(string(warp->getCurrent(), 1));

    // Update slider range if max warp has changed. When max warp is zero the
    // slider is disabled, but keep a valid non-zero range to avoid dividing by
    // zero while drawing it.
    const int max_warp = warp->getMaxLevel();
    const float range_max = max_warp > 0 ? static_cast<float>(max_warp) : 1.0f;
    if (slider->getRangeMin() != range_max)
    {
        slider
            ->clearSnapValues()
            ->setRange(range_max, 0.0f);
        for (int n = 0; n <= std::max(1, max_warp); n++)
            slider->addSnapValue(static_cast<float>(n), 0.5f);
    }
    if (max_warp <= 0)
        slider->setValue(0.0f);
    else
        slider->setValue(static_cast<float>(warp->getRequest()));
}

void GuiWarpControls::onUpdate()
{
    // Handle hotkey input. Warp is a HELMS-category shortcut.
    if (!my_spaceship) return;

    auto warp = my_spaceship.getComponent<WarpDrive>();
    setVisible(warp != nullptr);
    if (!isVisible()) return;

    auto docking_port = my_spaceship.getComponent<DockingPort>();
    slider->setEnable(warp->getMaxLevel() > 0 && (!docking_port || docking_port->state == DockingPort::State::NotDocking));
    if (!slider->isEnabled()) return;

    // Read current state of the warp drive and controls.
    const int current_request_value = warp->getRequest();
    int command_value = current_request_value;

    // Change warp request by keybind.
    if (keys.helms_increase_warp.getDown())
    {
        if (current_request_value < warp->getMaxLevel())
            command_value = current_request_value + 1;
    }
    else if (keys.helms_decrease_warp.getDown())
    {
        if (current_request_value > 0)
            command_value = current_request_value - 1;
    }
    // Direct keybinds only for warp 0-4.
    if (keys.helms_warp0.getDown()) command_value = 0;
    if (keys.helms_warp1.getDown()) command_value = 1;
    if (keys.helms_warp2.getDown()) command_value = 2;
    if (keys.helms_warp3.getDown()) command_value = 3;
    if (keys.helms_warp4.getDown()) command_value = 4;

    // The max warp keybind is redundant on default warp ships, but warp drives
    // can be set to have factors beyond 4, and there aren't keybinds for them.
    if (keys.helms_warp_max.getDown()) command_value = warp->getMaxLevel();

    // Set warp request by axis.
    // Get joystick axis map value (-1.0 to 1.0).
    float axis_value = keys.helms_set_warp.getValue();
    // The warp slider's min/max range values are inverted because the
    // gui2_slider is coded for max to be on the bottom.
    // getRangeMin returns the warp range's max value, and vice versa.
    const float slider_range = slider->getRangeMin() - slider->getRangeMax();

    // Translate the axis to a value in the slider's min/max range, with
    // rounding to simulate detents. Center and negative axis positions map to
    // zero warp.
    if (axis_value != 0.0f || set_active)
    {
        if (slider_range > 0.0f)
            command_value = static_cast<int>(
                std::round(
                    std::clamp(axis_value, 0.0f, 1.0f) * slider_range + slider->getRangeMax()
                )
            );
        else
            command_value = 0;
        // Ensure the next update is sent, even if it's back to zero.
        set_active = axis_value != 0.0f;
    }

    // If the control request has diverged from the warp drive, send the warp
    // drive command.
    if (command_value != current_request_value)
        my_player_info->commandWarp(command_value);

    // Always update the slider to the request value, since the warp request
    // could be changed by means other than the controls.
    slider->setValue(std::clamp(static_cast<float>(command_value), slider->getRangeMax(), slider->getRangeMin()));
}
