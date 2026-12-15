#include "relayScreen.h"
#include "i18n.h"
#include "gameGlobalInfo.h"
#include "playerInfo.h"
#include "ecs/query.h"
#include "components/collision.h"
#include "components/docking.h"
#include "components/probe.h"
#include "components/hacking.h"
#include "components/scanning.h"
#include "components/radar.h"
#include "components/name.h"

#include "screenComponents/commsOverlay.h"
#include "screenComponents/radarView.h"
#include "screenComponents/radarZoomSlider.h"
#include "screenComponents/openCommsButton.h"
#include "screenComponents/shipsLogControl.h"
#include "screenComponents/hackingDialog.h"
#include "screenComponents/customShipFunctions.h"
#include "screenComponents/alertLevelButton.h"

#include "gui/mouseRenderer.h"
#include "gui/theme.h"
#include "gui/gui2_keyvaluedisplay.h"
#include "gui/gui2_label.h"
#include "gui/gui2_selector.h"
#include "gui/gui2_slider.h"
#include "gui/gui2_togglebutton.h"

//TODO: This function does not belong here.
static bool canHack(sp::ecs::Entity entity)
{
    auto scanstate = entity.getComponent<ScanState>();
    auto hackable_system = false;
    for(int n=0; n<int(ShipSystem::Type::COUNT); n++) {
        auto sys = ShipSystem::get(entity, ShipSystem::Type(n));
        if (sys && sys->can_be_hacked) {
            hackable_system = true;
            break;
        }
    }
    if (!hackable_system)
        return false;
    if (scanstate && scanstate->getStateFor(my_spaceship) == ScanState::State::NotScanned)
        return true;
    return Faction::getRelation(entity, my_spaceship) != FactionRelation::Friendly;
}

static bool isVisibleOnRelay(sp::ecs::Entity entity)
{
    auto target_transform = entity.getComponent<sp::Transform>();
    if (!target_transform) return false;
    for (auto [e, ssrr, transform] : sp::ecs::Query<ShareShortRangeRadar, sp::Transform>())
    {
        if (Faction::getRelation(my_spaceship, e) != FactionRelation::Friendly)
            continue;
        float r = 5000.0f;
        if (auto lrr = e.getComponent<LongRangeRadar>()) r = lrr->short_range;
        if (glm::length2(transform.getPosition() - target_transform->getPosition()) < r * r)
            return true;
    }
    return false;
}

RelayScreen::RelayScreen(GuiContainer* owner, bool allow_comms)
: GuiOverlay(owner, "RELAY_SCREEN", GuiTheme::getColor("background")), mode(TargetSelection),
  allow_comms(allow_comms)
{
    targets.setAllowWaypointSelection();
    radar = new GuiRadarView(this, "RELAY_RADAR", MAX_ZOOM_DISTANCE, &targets);
    radar->longRange()->enableWaypoints()->enableCallsigns()->setStyle(GuiRadarView::Rectangular)->setFogOfWarStyle(GuiRadarView::FriendlysShortRangeFogOfWar);
    radar->setAutoCentering(false);
    radar->setPosition(0, 0, sp::Alignment::TopLeft)->setSize(GuiElement::GuiSizeMax, GuiElement::GuiSizeMax);
    radar->setCallbacks(
        [this](sp::io::Pointer::Button button, glm::vec2 position) { //down
            if (mode == TargetSelection && targets.getWaypointIndex() > -1) {
                if (auto waypoints = my_spaceship.getComponent<Waypoints>()) {
                    if (auto waypoint_position = waypoints->get(targets.getWaypointIndex())) {
                        if (glm::length(waypoint_position.value() - position) < 1000.0f) {
                            mode = MoveWaypoint;
                            drag_waypoint_index = targets.getWaypointIndex();
                        }
                    }
                }
            }
            mouse_down_position = position;
        },
        [this](glm::vec2 position) { //drag
            if (mode == TargetSelection)
                radar->setViewPosition(radar->getViewPosition() - (position - mouse_down_position));
            if (mode == MoveWaypoint && my_spaceship)
                my_player_info->commandMoveWaypoint(drag_waypoint_index, position);
        },
        [this](glm::vec2 position) { //up
            switch(mode)
            {
            case TargetSelection:
                targets.setToClosestTo(position, 1000, TargetsContainer::Targetable);
                break;
            case WaypointPlacement:
                if (my_spaceship)
                    my_player_info->commandAddWaypoint(position);
                mode = TargetSelection;
                option_buttons->show();
                cancel_button->hide();
                break;
            case MoveWaypoint:
                mode = TargetSelection;
                targets.setWaypointIndex(drag_waypoint_index);
                break;
            case LaunchProbe:
                if (my_spaceship)
                    my_player_info->commandLaunchProbe(position);
                mode = TargetSelection;
                option_buttons->show();
                cancel_button->hide();
                break;
            }
        },
        [this](float value, glm::vec2 position) { // wheel
            // Calculate the new zoom level.
            const float view_distance = std::clamp(
                radar->getDistance() * (1.0f - value * 0.1f),
                MIN_ZOOM_DISTANCE,
                MAX_ZOOM_DISTANCE
            );

            // Get the world coordinates under the pointer before zooming.
            const glm::vec2 world_position_before_zoom = radar->screenToWorld(position);

            // Set the new zoom level.
            radar->setDistance(view_distance);
            zoom_slider->setValue(view_distance);

            // Adjust the radar's view position to keep the world coordinates
            // under the pointer consistent.
            radar->setViewPosition(radar->getViewPosition() + world_position_before_zoom - radar->screenToWorld(position));
        }
    );

    if (auto transform = my_spaceship.getComponent<sp::Transform>())
        radar->setViewPosition(transform->getPosition());

    auto sidebar = new GuiElement(this, "SIDE_BAR");
    sidebar->setPosition(-20, 150, sp::Alignment::TopRight)->setSize(250, GuiElement::GuiSizeMax)->setAttribute("layout", "vertical");

    info_callsign = new GuiKeyValueDisplay(sidebar, "SCIENCE_CALLSIGN", 0.4, tr("Callsign"), "");
    info_callsign->setSize(GuiElement::GuiSizeMax, 30);

    info_faction = new GuiKeyValueDisplay(sidebar, "SCIENCE_FACTION", 0.4, tr("Faction"), "");
    info_faction->setSize(GuiElement::GuiSizeMax, 30);

    zoom_slider = new GuiRadarZoomSlider(this, "", MIN_ZOOM_DISTANCE, MAX_ZOOM_DISTANCE, MAX_ZOOM_DISTANCE, radar);
    zoom_slider
        ->setPosition(20.0f, -70.0f, sp::Alignment::BottomLeft)
        ->setSize(250.0f, 50.0f);

    // Option buttons for comms, waypoints, and probes.
    option_buttons = new GuiElement(this, "BUTTONS");
    option_buttons->setPosition(20, 50, sp::Alignment::TopLeft)->setSize(250, GuiElement::GuiSizeMax)->setAttribute("layout", "vertical");

    // Mode cancellation button.
    cancel_button = new GuiButton(this, "CANCEL_MODE", tr("Cancel"),
        [this]()
        {
            mode = TargetSelection;
            option_buttons->show();
            cancel_button->hide();
        }
    );
    cancel_button
        ->setPosition(20.0f, 50.0f)
        ->setSize(250.0f, 50.0f)
        ->hide();

    // Open comms button.
    (new GuiOpenCommsButton(option_buttons, "OPEN_COMMS_BUTTON", allow_comms == true ? tr("comms-button", "Open comms") : tr("comms-button", "Link to comms"), &targets))
        ->setSize(GuiElement::GuiSizeMax, 50.0f);

    // Hack target
    hack_target_button = new GuiButton(option_buttons, "HACK_TARGET", tr("Start hacking"),
        [this]()
        {
            auto target = targets.get();
            if (target && canHack(target)) hacking_dialog->open(target);
        }
    );
    hack_target_button->setSize(GuiElement::GuiSizeMax, 50.0f);

    // Link probe to science button.
    link_to_science_button = new GuiToggleButton(option_buttons, "LINK_TO_SCIENCE", tr("Link to science"),
        [this](bool value)
        {
            if (value)
                my_player_info->commandSetScienceLink(targets.get());
            else
                my_player_info->commandClearScienceLink();
        }
    );
    link_to_science_button
        ->setSize(GuiElement::GuiSizeMax, 50.0f)
        ->setVisible(my_spaceship.hasComponent<LongRangeRadar>() && my_spaceship.hasComponent<ScanProbeLauncher>() && my_spaceship.hasComponent<RadarLink>());

    // Manage waypoints.
    (new GuiButton(option_buttons, "WAYPOINT_PLACE_BUTTON", tr("Place waypoint"),
        [this]()
        {
            mode = WaypointPlacement;
            option_buttons->hide();
            cancel_button
                ->setText(tr("Cancel waypoint"))
                ->show();
        }
    ))->setSize(GuiElement::GuiSizeMax, 50.0f);

    delete_waypoint_button = new GuiButton(option_buttons, "WAYPOINT_DELETE_BUTTON", tr("Delete waypoint"),
        [this]()
        {
            if (my_spaceship && targets.getWaypointIndex() >= 0)
                my_player_info->commandRemoveWaypoint(targets.getWaypointIndex());
        }
    );
    delete_waypoint_button->setSize(GuiElement::GuiSizeMax, 50.0f);

    // Launch probe button.
    launch_probe_button = new GuiButton(option_buttons, "LAUNCH_PROBE_BUTTON", tr("Launch probe"),
        [this]()
        {
            mode = LaunchProbe;
            option_buttons->hide();
            cancel_button
                ->setText(tr("Cancel probe"))
                ->show();
        }
    );
    launch_probe_button
        ->setSize(GuiElement::GuiSizeMax, 50.0f)
        ->setVisible(my_spaceship.hasComponent<ScanProbeLauncher>());

    // Center on ship
    center_button = new GuiToggleButton(option_buttons, "CENTER_ON_SHIP", tr("Center on ship"),
        [this](bool value)
        {
            if (!my_spaceship) return;
            radar->setAutoCentering(value);
        }
    );
    center_button->setSize(GuiElement::GuiSizeMax, 50.0f);

    // Reputation display.
    info_reputation = new GuiKeyValueDisplay(option_buttons, "INFO_REPUTATION", 0.4f, tr("Reputation") + ":", "");
    info_reputation->setSize(GuiElement::GuiSizeMax, 40);

    // Scenario clock display.
    info_clock = new GuiKeyValueDisplay(option_buttons, "INFO_CLOCK", 0.4f, tr("Clock") + ":", "");
    info_clock->setSize(GuiElement::GuiSizeMax, 40);

    (new GuiAlertLevelSelect(this, ""))->setPosition(-20, -70, sp::Alignment::BottomRight)->setSize(300, GuiElement::GuiSizeMax)->setAttribute("layout", "verticalbottom");

    auto position = allow_comms ? CrewPosition::relayOfficer : CrewPosition::altRelay;
    (new GuiCustomShipFunctions(this, position, ""))->setPosition(-20, 240, sp::Alignment::TopRight)->setSize(250, GuiElement::GuiSizeMax);

    hacking_dialog = new GuiHackingDialog(this, "");

    if (allow_comms)
    {
        ships_log = new ShipsLog(this);
        comms_overlay = new GuiCommsOverlay(this);
        comms_overlay->setSize(GuiElement::GuiSizeMax, GuiElement::GuiSizeMax);
    }
}

void RelayScreen::onDraw(sp::RenderTarget& renderer)
{
    float key_zoom_delta = keys.zoom_in.getValue() - keys.zoom_out.getValue();
    if (key_zoom_delta != 0.0f)
    {
        float view_distance = std::clamp(
            radar->getDistance() * (1.0f - (key_zoom_delta * 0.1f)),
            MIN_ZOOM_DISTANCE,
            MAX_ZOOM_DISTANCE
        );
        radar->setDistance(view_distance);
        zoom_slider->setValue(view_distance);
    }

    GuiOverlay::onDraw(renderer);

    info_faction->setValue("-");

    // If the player has a target and the player isn't destroyed...
    if (targets.get() && my_spaceship)
    {
        // Check each object to determine whether the target is still within
        // shared radar range of a friendly object.
        auto target = targets.get();
        bool near_friendly = false;

        // For each SpaceObject on the map...
        if (auto target_transform = target.getComponent<sp::Transform>()) {
            for(auto [entity, ssrr, transform] : sp::ecs::Query<ShareShortRangeRadar, sp::Transform>())
            {
                if (Faction::getRelation(my_spaceship, entity) != FactionRelation::Friendly)
                    continue;

                // Set the targetable radius to getShortRangeRadarRange() if the
                // object's a ShipTemplateBasedObject. Otherwise, default to 5U.
                float r = entity.getComponent<LongRangeRadar>() ? entity.getComponent<LongRangeRadar>()->short_range : 5000.0f;

                // If the target is within the short-range radar range/5U of the
                // object, consider it near a friendly object.
                if (glm::length2(transform.getPosition() - target_transform->getPosition()) < r * r)
                {
                    near_friendly = true;
                    break;
                }
            }
        }

        if (!near_friendly)
        {
            // If the target is no longer near a friendly object, unset it as
            // the target, and close any open hacking dialogs.
            targets.clear();
            hacking_dialog->hide();
        }
    }

    if (targets.get())
    {
        auto target = targets.get();

        if (auto cs = target.getComponent<CallSign>())
            info_callsign->setValue(cs->callsign);

        auto faction = Faction::getInfo(target);
        auto scanstate = target.getComponent<ScanState>();
        if (!scanstate || scanstate->getStateFor(my_spaceship) >= ScanState::State::SimpleScan)
            info_faction->setValue(faction.locale_name);

        if (auto arl = target.getComponent<AllowRadarLink>())
        {
            if (arl->owner == my_spaceship)
            {
                if (auto rl = my_spaceship.getComponent<RadarLink>())
                    link_to_science_button->setValue(rl->linked_entity == target);
                link_to_science_button->enable();
            }
            else
            {
                link_to_science_button->setValue(false);
                link_to_science_button->disable();
            }
        }
        else
        {
            link_to_science_button->setValue(false);
            link_to_science_button->disable();
        }

        if (canHack(target)) hack_target_button->enable();
        else hack_target_button->disable();
    }
    else
    {
        hack_target_button->disable();
        link_to_science_button->disable();
        link_to_science_button->setValue(false);
        info_callsign->setValue("-");
    }

    if (my_spaceship)
    {
        // Toggle ship capabilities.
        auto spl = my_spaceship.getComponent<ScanProbeLauncher>();
        launch_probe_button->setVisible(spl);
        launch_probe_button->setEnable(spl ? spl->stock > 0 : false);
        link_to_science_button->setVisible(my_spaceship.hasComponent<LongRangeRadar>() && spl && my_spaceship.hasComponent<RadarLink>());
        hack_target_button->setVisible(my_spaceship.hasComponent<HackingDevice>());
        center_button->setValue(radar->getAutoCentering());

        // Update reputation counter.
        info_reputation->setValue(string(Faction::getInfo(my_spaceship).reputation_points, 0));

        // Update mission clock
        info_clock->setValue(gameGlobalInfo->getMissionTime());

        if (auto spl = my_spaceship.getComponent<ScanProbeLauncher>())
            launch_probe_button->setText(tr("Launch probe ({stock})").format({{"stock", static_cast<string>(spl->stock)}}));
    }

    delete_waypoint_button->setEnable(targets.getWaypointIndex() >= 0);
}

void RelayScreen::onUpdate()
{
    if (!my_spaceship || !isVisible()) return;

    // Don't process hotkeys while the chat text entry has keyboard focus.
    if (comms_overlay && comms_overlay->isChatEntryFocused()) return;

    // Open comms with the selected target.
    if (allow_comms && keys.relay_open_comms.getDown())
    {
        auto target = targets.get();
        if (target) my_player_info->commandOpenTextComm(target);
    }

    // Start hacking the selected target.
    if (keys.relay_start_hacking.getDown())
    {
        auto target = targets.get();
        if (target && canHack(target)) hacking_dialog->open(target);
    }

    // Toggle science link on the selected probe.
    if (keys.relay_link_to_science.getDown())
    {
        auto target = targets.get();
        if (target)
        {
            if (auto radar_link = my_spaceship.getComponent<RadarLink>())
            {
                auto linked_entity = radar_link->linked_entity;
                if (linked_entity == target)
                    my_player_info->commandClearScienceLink();
                else if (auto target_arl = target.getComponent<AllowRadarLink>())
                {
                    if (target_arl->owner == my_spaceship)
                        my_player_info->commandSetScienceLink(target);
                }
            }
        }
    }

    // Toggle waypoint placement mode.
    if (keys.relay_toggle_waypoint.getDown())
    {
        if (mode == TargetSelection)
        {
            mode = WaypointPlacement;
            option_buttons->hide();
            cancel_button
                ->setText(tr("Cancel waypoint"))
                ->show();
        }
        else if (mode == WaypointPlacement)
        {
            mode = TargetSelection;
            option_buttons->show();
            cancel_button->hide();
        }
    }

    // Delete the selected waypoint.
    if (keys.relay_delete_waypoint.getDown())
    {
        if (targets.getWaypointIndex() >= 0)
            my_player_info->commandRemoveWaypoint(targets.getWaypointIndex());
    }

    // Toggle probe launch mode.
    if (keys.relay_launch_probe.getDown())
    {
        if (mode == LaunchProbe)
        {
            mode = TargetSelection;
            option_buttons->show();
            cancel_button->hide();
        }
        else if (mode == TargetSelection)
        {
            auto spl = my_spaceship.getComponent<ScanProbeLauncher>();
            if (spl && spl->stock > 0)
            {
                mode = LaunchProbe;
                option_buttons->hide();
                cancel_button
                    ->setText(tr("Cancel probe"))
                    ->show();
            }
        }
    }

    // Toggle view centered on ship.
    if (keys.relay_center_on_ship.getDown())
        radar->setAutoCentering(!radar->getAutoCentering());

    // Toggle ship's log min/maximized state.
    if (ships_log && keys.relay_toggle_ships_log.getDown())
        ships_log->toggle();
    if (auto transform = my_spaceship.getComponent<sp::Transform>())
    {
        const float view_range = radar->getDistance() * 1.42f;

        // Select visible targetable entities.
        if (keys.relay_next_target.getDown())
            targets.setNext(transform->getPosition(), view_range, TargetsContainer::Targetable, isVisibleOnRelay);
        if (keys.relay_prev_target.getDown())
            targets.setPrev(transform->getPosition(), view_range, TargetsContainer::Targetable, isVisibleOnRelay);

        // Select visible hostile entities.
        if (keys.relay_enemy_next_target.getDown())
        {
            targets.setNext(transform->getPosition(), view_range, TargetsContainer::Targetable,
                [](sp::ecs::Entity entity)
                {
                    if (!isVisibleOnRelay(entity)) return false;
                    auto ss = entity.getComponent<ScanState>();
                    bool fof_known = !ss || ss->getStateFor(my_spaceship) >= ScanState::State::FriendOrFoeIdentified;
                    return fof_known && Faction::getRelation(my_spaceship, entity) == FactionRelation::Enemy;
                }
            );
        }
        if (keys.relay_enemy_prev_target.getDown())
        {
            targets.setPrev(transform->getPosition(), view_range, TargetsContainer::Targetable,
                [](sp::ecs::Entity entity)
                {
                    if (!isVisibleOnRelay(entity)) return false;
                    auto ss = entity.getComponent<ScanState>();
                    bool fof_known = !ss || ss->getStateFor(my_spaceship) >= ScanState::State::FriendOrFoeIdentified;
                    return fof_known && Faction::getRelation(my_spaceship, entity) == FactionRelation::Enemy;
                }
            );
        }

        // Select visible hackable entities.
        if (keys.relay_next_hackable.getDown())
        {
            targets.setNext(transform->getPosition(), view_range, TargetsContainer::Targetable,
                [](sp::ecs::Entity entity)
                {
                    return isVisibleOnRelay(entity) && canHack(entity);
                }
            );
        }
        if (keys.relay_prev_hackable.getDown())
        {
            targets.setPrev(transform->getPosition(), view_range, TargetsContainer::Targetable,
                [](sp::ecs::Entity entity)
                {
                    return isVisibleOnRelay(entity) && canHack(entity);
                }
            );
        }

        // Select player-launched probes.
        if (keys.relay_next_probe.getDown())
        {
            targets.setNext(transform->getPosition(), view_range, TargetsContainer::Selectable,
                [](sp::ecs::Entity entity)
                {
                    auto arl = entity.getComponent<AllowRadarLink>();
                    return arl && arl->owner == my_spaceship;
                }
            );
        }
        if (keys.relay_prev_probe.getDown())
        {
            targets.setPrev(transform->getPosition(), view_range, TargetsContainer::Selectable,
                [](sp::ecs::Entity entity)
                {
                    auto arl = entity.getComponent<AllowRadarLink>();
                    return arl && arl->owner == my_spaceship;
                }
            );
        }
    }
}
