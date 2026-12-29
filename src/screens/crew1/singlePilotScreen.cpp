#include "singlePilotScreen.h"
#include "main.h"
#include <i18n.h>
#include "featureDefs.h"
#include "playerInfo.h"
#include "gameGlobalInfo.h"
#include "preferenceManager.h"

#include "components/reactor.h"
#include "components/warpdrive.h"
#include "components/jumpdrive.h"
#include "components/collision.h"
#include "components/maneuveringthrusters.h"
#include "components/beamweapon.h"
#include "components/missiletubes.h"
#include "components/shields.h"
#include "components/target.h"
#include "components/radar.h"

#include "screenComponents/aimLock.h"
#include "screenComponents/alertOverlay.h"
#include "screenComponents/beamFrequencySelector.h"
#include "screenComponents/beamTargetSelector.h"
#include "screenComponents/combatManeuver.h"
#include "screenComponents/commsOverlay.h"
#include "screenComponents/customShipFunctions.h"
#include "screenComponents/dockingButton.h"
#include "screenComponents/impulseControls.h"
#include "screenComponents/infoDisplay.h"
#include "screenComponents/jumpControls.h"
#include "screenComponents/missileTubeControls.h"
#include "screenComponents/openCommsButton.h"
#include "screenComponents/powerDamageIndicator.h"
#include "screenComponents/radarView.h"
#include "screenComponents/shieldsEnableButton.h"
#include "screenComponents/viewport3d.h"
#include "screenComponents/warpControls.h"

#include "gui/theme.h"
#include "gui/gui2_image.h"
#include "gui/gui2_keyvaluedisplay.h"
#include "gui/gui2_label.h"
#include "gui/gui2_togglebutton.h"

SinglePilotScreen::SinglePilotScreen(GuiContainer* owner)
: GuiOverlay(owner, "SINGLEPILOT_SCREEN", GuiTheme::getColor("background"))
{
    // setColor(GuiTheme::getColor("background"));
    // Render the radar shadow and background decorations.
    (new GuiImage(this, "BACKGROUND_GRADIENT", ""))->setTextureThemed("background.gradient_single")->setPosition(glm::vec2(0, 0), sp::Alignment::Center)->setSize(1200, 900);

    background_crosses = new GuiOverlay(this, "BACKGROUND_CROSSES", glm::u8vec4{255,255,255,255});
    background_crosses->setTextureTiledThemed("background.crosses");

    // Render the alert level color overlay.
    (new AlertLevelOverlay(this));

    // 5U tactical radar with piloting features.
    radar = new GuiRadarView(this, "TACTICAL_RADAR", &targets);
    radar
        ->setRangeIndicatorStepSize(1000.0f)
        ->shortRange()
        ->enableGhostDots()
        ->enableWaypoints()
        ->enableCallsigns()
        ->enableHeadingIndicators()
        ->setStyle(GuiRadarView::Circular)
        ->setCallbacks(
            // Control targeting and piloting with radar interactions.
            // Mouse down
            [this](sp::io::Pointer::Button button, glm::vec2 position)
            {
                auto last_target = targets.get();
                targets.setToClosestTo(position, 250.0f, TargetsContainer::Targetable);

                // On a single tap near a targetable entity, select it.
                if (my_spaceship && targets.get() && (targets.get() != last_target))
                {
                    my_player_info->commandSetTarget(targets.get());
                    drag_rotate = false;
                }
                // If there's no target to select, then rotate us if we exist/aren't
                // internally docked.
                else if (auto transform = my_spaceship.getComponent<sp::Transform>())
                {
                    my_player_info->commandTargetRotation(vec2ToAngle(position - transform->getPosition()));
                    drag_rotate = true;
                }
            },
            // Mouse drag
            [this](glm::vec2 position)
            {
                // If we're dragging, rotate us toward the drag point.
                if (drag_rotate)
                {
                    if (auto transform = my_spaceship.getComponent<sp::Transform>())
                        my_player_info->commandTargetRotation(vec2ToAngle(position - transform->getPosition()));
                }
            },
            // Mouse up
            [this](glm::vec2 position)
            {
                drag_rotate = false;
            },
            // Mouse wheel
            nullptr
        )
        ->setAutoRotating(PreferencesManager::get("single_pilot_radar_lock", "0") == "1")
        ->setPosition(0.0f, 0.0f, sp::Alignment::Center)
        ->setSize(GuiElement::GuiSizeMatchHeight, 650.0f);

    // Ship stats and combat maneuver at bottom right corner of left panel.
    combat_maneuver = new GuiCombatManeuver(this, "COMBAT_MANEUVER");
    combat_maneuver->setPosition(-20, -180, sp::Alignment::BottomRight)->setSize(200, 150)->setVisible(my_spaceship && my_spaceship.hasComponent<CombatManeuveringThrusters>());

    auto stats = new GuiElement(this, "STATS");
    stats->setPosition(-20, -20, sp::Alignment::BottomRight)->setSize(240, 160)->setAttribute("layout", "vertical");
    auto energy_display = new EnergyInfoDisplay(stats, "ENERGY_DISPLAY", 0.45);
    energy_display->setIcon("gui/icons/energy")->setTextSize(20)->setSize(240, 40);
    auto heading_display = new HeadingInfoDisplay(stats, "HEADING_DISPLAY", 0.45);
    heading_display->setSize(240, 40);
    auto velocity_display = new VelocityInfoDisplay(stats, "VELOCITY_DISPLAY", 0.45);
    velocity_display->setSize(240, 40);
    auto shields_display = new ShieldsInfoDisplay(stats, "SHIELDS_DISPLAY", 0.45);
    shields_display->setSize(240, 40);

    // Unlocked missile aim dial and lock controls.
    missile_aim = new AimLock(this, "MISSILE_AIM", radar, -90, 360 - 90, 0, [this](float value){
        tube_controls->setMissileTargetAngle(value);
    });
    missile_aim->setPosition(0, 0, sp::Alignment::Center)->setSize(GuiElement::GuiSizeMatchHeight, 700);

    // Weapon tube controls.
    tube_controls = new GuiMissileTubeControls(this, "MISSILE_TUBES");
    tube_controls->setPosition(20, -20, sp::Alignment::BottomLeft);
    radar->enableTargetProjections(tube_controls);

    beam_info_box = new GuiElement(this, "BEAM_INFO_BOX");
    beam_info_box
        ->setPosition(0.0f, -20.0f, sp::Alignment::BottomCenter)
        ->setSize(500.0f, 50.0f)
        ->hide();

    // Beam controls beneath the radar.
    if (gameGlobalInfo->use_beam_shield_frequencies || gameGlobalInfo->use_system_damage)
    {
        beam_info_box->show();
        (new GuiLabel(beam_info_box, "BEAM_INFO_LABEL", tr("Beams"), 30))->addBackground()->setPosition(0, 0, sp::Alignment::BottomLeft)->setSize(80, 50);
        (new GuiBeamFrequencySelector(beam_info_box, "BEAM_FREQUENCY_SELECTOR"))->setPosition(80, 0, sp::Alignment::BottomLeft)->setSize(132, 50);
        (new GuiPowerDamageIndicator(beam_info_box, "", ShipSystem::Type::BeamWeapons, sp::Alignment::CenterLeft))->setPosition(0, 0, sp::Alignment::BottomLeft)->setSize(212, 50);
        (new GuiBeamTargetSelector(beam_info_box, "BEAM_TARGET_SELECTOR"))->setPosition(0, 0, sp::Alignment::BottomRight)->setSize(288, 50);
    }

    // Engine layout in top left corner of left panel.
    auto engine_layout = new GuiElement(this, "ENGINE_LAYOUT");
    engine_layout->setPosition(20, 110, sp::Alignment::TopLeft)->setSize(GuiElement::GuiSizeMax, 250)->setAttribute("layout", "horizontal");
    (new GuiImpulseControls(engine_layout, "IMPULSE"))->setSize(100, GuiElement::GuiSizeMax);
    warp_controls = (new GuiWarpControls(engine_layout, "WARP"))->setSize(100, GuiElement::GuiSizeMax);
    jump_controls = (new GuiJumpControls(engine_layout, "JUMP"))->setSize(100, GuiElement::GuiSizeMax);

    // Docking, comms, and shields buttons across top.
    (new GuiDockingButton(this, "DOCKING"))->setPosition(20, 20, sp::Alignment::TopLeft)->setSize(250, 50);
    (new GuiOpenCommsButton(this, "OPEN_COMMS_BUTTON", tr("Open comms"), &targets))->setPosition(270, 20, sp::Alignment::TopLeft)->setSize(250, 50);
    (new GuiCommsOverlay(this))->setSize(GuiElement::GuiSizeMax, GuiElement::GuiSizeMax);
    (new GuiShieldsEnableButton(this, "SHIELDS_ENABLE"))->setPosition(520, 20, sp::Alignment::TopLeft)->setSize(250, 50);

    // Button to clear the currently selected target.
    clear_target = new GuiToggleButton(this, "CLEAR_TARGET", tr("clear-target", "Clear"),
        [](bool value)
        {
            my_player_info->commandSetTarget(sp::ecs::Entity());
        }
    );
    clear_target
        ->setIcon("gui/icons/lock")
        ->setPosition(250.0f, 20.0f, sp::Alignment::TopCenter)
        ->setSize(110.0f, 50.0f);

    // Missile lock button near top right of left panel.
    lock_aim = new AimLockButton(this, "LOCK_AIM", tube_controls, missile_aim);
    lock_aim
        ->setPosition(250.0f, 70.0f, sp::Alignment::TopCenter)
        ->setSize(110.0f, 50.0f);

    (new GuiCustomShipFunctions(this, CrewPosition::singlePilot, ""))->setPosition(-20, 120, sp::Alignment::TopRight)->setSize(250, GuiElement::GuiSizeMax);
}

void SinglePilotScreen::onDraw(sp::RenderTarget& renderer)
{
    if (my_spaceship)
    {
        warp_controls->setVisible(my_spaceship.hasComponent<WarpDrive>());
        jump_controls->setVisible(my_spaceship.hasComponent<JumpDrive>());
        beam_info_box->setVisible(my_spaceship.hasComponent<BeamWeaponSys>() && (gameGlobalInfo->use_beam_shield_frequencies || gameGlobalInfo->use_system_damage));

        const bool has_tubes = my_spaceship.hasComponent<MissileTubes>();
        lock_aim->setVisible(has_tubes);
        missile_aim->setVisible(has_tubes && tube_controls->getManualAim());

        auto target = my_spaceship.getComponent<Target>();
        targets.set(target ? target->entity : sp::ecs::Entity{});
    }
    GuiOverlay::onDraw(renderer);
}

void SinglePilotScreen::onUpdate()
{
    if (!my_spaceship || !isVisible()) return;

    // Copied and pasted from Helms screen.
    auto angle = (keys.helms_turn_right.getValue() - keys.helms_turn_left.getValue()) * 5.0f;
    if (angle != 0.0f)
    {
        if (auto transform = my_spaceship.getComponent<sp::Transform>())
            my_player_info->commandTargetRotation(transform->getRotation() + angle);
    }

    // Copied and pasted from Weapons screen.
    // Target selection cycle keybinds.
    // Select hostile targets.
    if (keys.weapons_enemy_next_target.getDown())
    {
        if (auto transform = my_spaceship.getComponent<sp::Transform>())
        {
            auto lrr = my_spaceship.getComponent<LongRangeRadar>();
            targets.setNext(
                transform->getPosition(),
                lrr ? lrr->short_range : 5000.0f,
                TargetsContainer::ESelectionType::Targetable,
                TargetsContainer::KnownFriendOrFoe::KnownHostile
            );
            my_player_info->commandSetTarget(targets.get());
        }
    }
    if (keys.weapons_enemy_prev_target.getDown())
    {
        if (auto transform = my_spaceship.getComponent<sp::Transform>())
        {
            auto lrr = my_spaceship.getComponent<LongRangeRadar>();
            targets.setPrev(
                transform->getPosition(),
                lrr ? lrr->short_range : 5000.0f,
                TargetsContainer::ESelectionType::Targetable,
                TargetsContainer::KnownFriendOrFoe::KnownHostile
            );
            my_player_info->commandSetTarget(targets.get());
        }
    }

    // Select any non-friendly target.
    if (keys.weapons_next_target.getDown())
    {
        if (auto transform = my_spaceship.getComponent<sp::Transform>())
        {
            auto lrr = my_spaceship.getComponent<LongRangeRadar>();
            targets.setNext(
                transform->getPosition(),
                lrr ? lrr->short_range : 5000.0f,
                TargetsContainer::ESelectionType::Targetable,
                TargetsContainer::KnownFriendOrFoe::NotKnownFriendly
            );
            my_player_info->commandSetTarget(targets.get());
        }
    }
    if (keys.weapons_prev_target.getDown())
    {
        if (auto transform = my_spaceship.getComponent<sp::Transform>())
        {
            auto lrr = my_spaceship.getComponent<LongRangeRadar>();
            targets.setPrev(
                transform->getPosition(),
                lrr ? lrr->short_range : 5000.0f,
                TargetsContainer::ESelectionType::Targetable,
                TargetsContainer::KnownFriendOrFoe::NotKnownFriendly
            );
            my_player_info->commandSetTarget(targets.get());
        }
    }
    // Clear selected target.
    if (keys.weapons_clear_target.getDown())
        my_player_info->commandSetTarget(sp::ecs::Entity());

    // Manual missile aiming keybinds.
    auto aim_adjust = keys.weapons_aim_left.getValue() - keys.weapons_aim_right.getValue();
    if (aim_adjust != 0.0f)
    {
        missile_aim->setValue(missile_aim->getValue() - 5.0f * aim_adjust);
        tube_controls->setMissileTargetAngle(missile_aim->getValue());
    }

    // Light up clear target button if a target is selected.
    const bool has_target = targets.getTargets().size() > 0;
    clear_target
        ->setValue(has_target)
        ->setEnable(has_target);
}
