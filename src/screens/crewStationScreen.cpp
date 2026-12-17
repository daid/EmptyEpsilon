#include "crewStationScreen.h"
#include <i18n.h>
#include "epsilonServer.h"
#include "main.h"
#include "gameGlobalInfo.h"
#include "preferenceManager.h"
#include "playerInfo.h"
#include "multiplayer_client.h"
#include "soundManager.h"

#include "components/customshipfunction.h"

#include "screenComponents/indicatorOverlays.h"
#include "screenComponents/noiseOverlay.h"
#include "screenComponents/shipDestroyedPopup.h"
#include "screenComponents/helpOverlay.h"
#include "screenComponents/impulseSound.h"
#include "screenComponents/viewportMainScreen.h"

#include "gui/gui2_togglebutton.h"
#include "gui/gui2_panel.h"
#include "gui/gui2_scrolltext.h"
#include "gui/joystickConfig.h"

CrewStationScreen::CrewStationScreen(RenderLayer* render_layer, bool with_3d_viewport)
: GuiCanvas(render_layer)
{
    if (with_3d_viewport)
    {
        // The split camera view follows the replicated main screen setting
        // unless the split_view_sync preference is set to "0",
        // in which case it has its own local-only controls independent of
        // the main screen controls.
        split_view_sync = PreferencesManager::get("split_view_sync", "1") != "0";
        auto split_sync_state = split_view_sync
            ? GuiViewportMainScreen::SyncState::Synchronized
            : GuiViewportMainScreen::SyncState::NotSynchronized;

        // Create a 3D viewport behind everything, to serve as the split camera view.
        viewport = new GuiViewportMainScreen(this, "3D_VIEW", split_sync_state);
        viewport
            ->showCallsigns()
            ->showHeadings()
            ->showSpacedust()
            ->setPosition(1200.0f, 0.0f, sp::Alignment::TopLeft)
            ->setSize(GuiElement::GuiSizeMax, GuiElement::GuiSizeMax)
            ->hide();

        // Local controls for the split camera view, shown only if they aren't
        // being synchronized with the main screen.
        if (!split_view_sync)
        {
            split_view_controls = new GuiElement(this, "SPLIT_VIEW_CONTROLS");
            split_view_controls
                ->setPosition(-20.0f, 20.0f, sp::Alignment::TopRight)
                ->setSize(250.0f, GuiElement::GuiSizeMax);

            split_view_strip = new GuiPanel(split_view_controls, "SPLIT_VIEW_CONTROLS_STRIP");
            split_view_strip
                ->setSize(GuiElement::GuiSizeMax, 0.0f)
                ->hide()
                ->setAttribute("layout", "vertical");

            split_view_open_button = new GuiToggleButton(split_view_controls, "SPLIT_VIEW_CONTROLS_SHOW", tr("mainscreen", "Camera controls"),
                [this](bool value)
                {
                    if (value) syncSplitViewButtons();
                    split_view_strip
                        ->setVisible(value)
                        ->moveToFront();
                }
            );
            split_view_open_button->setValue(false)->setSize(GuiElement::GuiSizeMax, 50.0f);

            // Same UI pattern as main screen controls, without radar/comms options.
            auto makeFacingButton = [this](string text, GuiViewportMainScreen::CameraFacing facing)
            {
                return new GuiToggleButton(split_view_strip, "", text,
                    [this, facing](bool)
                    {
                        if (viewport) viewport->setCameraFacing(facing);
                        closeSplitViewPopup();
                    }
                );
            };
            split_front_button = makeFacingButton(
                tr("mainscreen", "Front"),
                GuiViewportMainScreen::CameraFacing::Front
            );
            split_back_button = makeFacingButton(
                tr("mainscreen", "Back"),
                GuiViewportMainScreen::CameraFacing::Back
            );
            split_left_button = makeFacingButton(
                tr("mainscreen", "Left"),
                GuiViewportMainScreen::CameraFacing::Left
            );
            split_right_button = makeFacingButton(
                tr("mainscreen", "Right"),
                GuiViewportMainScreen::CameraFacing::Right
            );
            split_target_button = makeFacingButton(
                tr("mainscreen", "Target lock"),
                GuiViewportMainScreen::CameraFacing::Target
            );

            split_view_strip->setSize(GuiElement::GuiSizeMax, 250.0f);
            for (auto* button : {split_front_button, split_back_button, split_left_button, split_right_button, split_target_button})
                button->setSize(GuiElement::GuiSizeMax, 50.0f);

            split_view_controls->hide();
        }
    }

    main_panel = new GuiElement(this, "MAIN");
    main_panel->setSize(1200, GuiElement::GuiSizeMax);

    select_station_button = new GuiButton(main_panel, "", "", [this]()
    {
        button_strip->show();
    });
    select_station_button->setPosition(-20, 20, sp::Alignment::TopRight)->setSize(250, 50);

    button_strip = new GuiPanel(main_panel, "");
    button_strip->setPosition(-20, 20, sp::Alignment::TopRight)->setSize(250, 50);
    button_strip->hide();

    message_frame = new GuiPanel(main_panel, "");
    message_frame->setPosition(0, 0, sp::Alignment::TopCenter)->setSize(900, 230)->hide();

    message_text = new GuiScrollFormattedText(message_frame, "", "");
    message_text->setTextSize(20)->setPosition(20, 20, sp::Alignment::TopLeft)->setSize(900 - 40, 200 - 40);
    message_close_button = new GuiButton(message_frame, "", tr("button", "Close"), [this]() {
        if (auto csf = my_spaceship.getComponent<CustomShipFunctions>())
        {
            for(auto& f : csf->functions)
            {
                if (f.crew_positions.has(current_position) && f.type == CustomShipFunctions::Function::Type::Message)
                {
                    my_player_info->commandCustomFunction(f.name);
                    break;
                }
            }
        }
    });
    message_close_button->setTextSize(30)->setPosition(-20, -20, sp::Alignment::BottomRight)->setSize(300, 30);

    keyboard_help = new GuiHelpOverlay(main_panel, tr("hotkey_F1", "Keyboard Shortcuts"));

    for (const auto& category : {tr("hotkey_menu", "General"), tr("hotkey_menu", "Crew screen")})
    {
        for (auto binding : sp::io::Keybinding::listAllByCategory(category))
            keyboard_general += tr("hotkey_F1", "{label}: {button}\n").format({{"label", binding->getLabel()}, {"button", binding->getHumanReadableKeyName(0)}});
    }

    if (viewport && !split_view_sync)
    {
        for (auto* binding : {&keys.splitview_forward, &keys.splitview_left, &keys.splitview_right, &keys.splitview_back, &keys.splitview_target})
        {
            if (binding->isBound())
                keyboard_general += tr("hotkey_F1", "{label}: {button}\n").format({{"label", binding->getLabel()}, {"button", binding->getHumanReadableKeyName(0)}});
        }
    }

#ifndef __ANDROID__
    if (PreferencesManager::get("music_enabled") == "1")
    {
        threat_estimate = new ThreatLevelEstimate();
        threat_estimate->setCallbacks([]()
        {
            LOG(INFO) << "Switching to ambient music";
            soundManager->playMusicSet(findResources("music/ambient/*.ogg"));
        }, []() {
            LOG(INFO) << "Switching to combat music";
            soundManager->playMusicSet(findResources("music/combat/*.ogg"));
        });
    }
#endif

    // Initialize and play the impulse engine sound.
    impulse_sound = std::unique_ptr<ImpulseSound>( new ImpulseSound(PreferencesManager::get("impulse_sound_enabled", "2") == "1") );
}

void CrewStationScreen::destroy()
{
    if (threat_estimate)
        threat_estimate->destroy();
    PObject::destroy();
}

GuiContainer* CrewStationScreen::getTabContainer()
{
    return main_panel;
}

string CrewStationScreen::populateShortcutsList(CrewPosition position)
{
    string ret = "";

    bool show_additional_shortcuts_string = false;

    // Add shortcuts for this position.
    for (auto binding : sp::io::Keybinding::listAllByCategory(getCrewPositionName(position)))
    {
        if(binding->isBound())
        {
            ret += binding->getLabel() + ": " + binding->getHumanReadableKeyName(0) + "\n";
        }
        else
        {
            show_additional_shortcuts_string = true;
        }
    }

    // Check special positions that include multiple core positions' functions.
    if (position == CrewPosition::tacticalOfficer)
    {
        for (auto binding : sp::io::Keybinding::listAllByCategory(getCrewPositionName(CrewPosition::helmsOfficer)))
        {
            if(binding->isBound())
            {
                ret += binding->getLabel() + ": " + binding->getHumanReadableKeyName(0) + "\n";
            }
            else
            {
                show_additional_shortcuts_string = true;
            }
        }

        for (auto binding : sp::io::Keybinding::listAllByCategory(getCrewPositionName(CrewPosition::weaponsOfficer)))
        {
            if (binding->getLabel() != "Toggle shields")
            {
                if(binding->isBound())
                {
                    ret += binding->getLabel() + ": " + binding->getHumanReadableKeyName(0) + "\n";
                }
                else
                {
                    show_additional_shortcuts_string = true;
                }
            }
        }
    }
    else if (position == CrewPosition::engineeringAdvanced)
    {
        for (auto binding : sp::io::Keybinding::listAllByCategory(getCrewPositionName(CrewPosition::engineering)))
        {
            if(binding->isBound())
            {
                ret += binding->getLabel() + ": " + binding->getHumanReadableKeyName(0) + "\n";
            }
            else
            {
                show_additional_shortcuts_string = true;
            }
        }

        for (auto binding : sp::io::Keybinding::listAllByCategory(getCrewPositionName(CrewPosition::weaponsOfficer)))
        {
            if (binding->getLabel() == "Toggle shields")
            {
                if(binding->isBound())
                {
                    ret += binding->getLabel() + ": " + binding->getHumanReadableKeyName(0) + "\n";
                }
                else
                {
                    show_additional_shortcuts_string = true;
                }
            }
        }
    }
    else if (position == CrewPosition::singlePilot)
    {
        for (auto binding : sp::io::Keybinding::listAllByCategory(getCrewPositionName(CrewPosition::helmsOfficer)))
        {
            if(binding->isBound())
            {
                ret += binding->getLabel() + ": " + binding->getHumanReadableKeyName(0) + "\n";
            }
            else
            {
                show_additional_shortcuts_string = true;
            }
        }

        for (auto binding : sp::io::Keybinding::listAllByCategory(getCrewPositionName(CrewPosition::weaponsOfficer)))
        {
            if(binding->isBound())
            {
                ret += binding->getLabel() + ": " + binding->getHumanReadableKeyName(0) + "\n";
            }
            else
            {
                show_additional_shortcuts_string = true;
            }
        }
    }

    if (show_additional_shortcuts_string)
    {
        ret += "\n" + tr("More shortcuts available in settings") + "\n";
    }

    //    -- not yet used --
    //    else if (station == "Operations")
    //        return ret;
    //    ----

    return ret;
}

void CrewStationScreen::addStationTab(GuiElement* element, CrewPosition position, string name, string icon)
{
    CrewTabInfo info;
    tileViewport();
    element->setSize(GuiElement::GuiSizeMax, GuiElement::GuiSizeMax);
    info.position = position;
    info.element = element;

    info.button = new GuiToggleButton(button_strip, "STATION_BUTTON_" + name, name, [this, element](bool value) {
        showTab(element);
        button_strip->hide();
    });
    info.button->setIcon(icon);
    info.button->setPosition(0, tabs.size() * 50, sp::Alignment::TopLeft)->setSize(GuiElement::GuiSizeMax, 50);

    if (tabs.size() == 0)
    {
        current_position = position;
        element->show();
        info.button->setValue(true);
        select_station_button->setText(name);
        select_station_button->setIcon(icon);

        string keyboard_category = "";
        keyboard_category = populateShortcutsList(position);
        keyboard_help->setText(keyboard_general + keyboard_category);
    }
    else
    {
        element->hide();
        info.button->setValue(false);
    }

    tabs.push_back(info);
}

void CrewStationScreen::finishCreation()
{
    select_station_button->moveToFront();
    button_strip
        ->setSize(button_strip->getSize().x, 50.0f * tabs.size())
        ->moveToFront();
    message_frame->moveToFront();

    new GuiIndicatorOverlays(main_panel);
    new GuiNoiseOverlay(main_panel);
    new GuiShipDestroyedPopup(this);

    // Show the crew screen selection button only if there's a choice.
    if (tabs.size() < 2) select_station_button->hide();

    keyboard_help->moveToFront();

    // Move split view controls up if present.
    if (split_view_controls) split_view_controls->moveToFront();
}

void CrewStationScreen::update(float delta)
{
    // Destroy screen on disconnect.
    if (game_client && game_client->getStatus() == GameClient::Disconnected)
    {
        destroy();
        soundManager->stopMusic();
        impulse_sound->stop();
        disconnectFromServer();
        returnToMainMenu(getRenderLayer());
        return;
    }

    if (keys.escape.getDown())
    {
        // If we're using autoconnect, do nothing on escape. Otherwise go back
        // to ship selection.
        if (PreferencesManager::get("autoconnect") == "")
        {
            destroy();
            soundManager->stopMusic();
            impulse_sound->stop();
            returnToShipSelection(getRenderLayer());
        }
    }

    // Toggle keyboard help.
    if (keys.help.getDown())
        keyboard_help->frame->setVisible(!keyboard_help->frame->isVisible());

    // Toggle pause if on the server unless victory has been declared.
    if (game_server && keys.pause.getDown())
    {
        if (!gameGlobalInfo->getVictoryFaction())
            engine->setGameSpeed(engine->getGameSpeed() > 0.0f ? 0.0f : 1.0f);
    }

    // Responsively show/hide the 3D viewport if enabled.
    if (viewport)
    {
        if (getRect().size.x < 1250.0f)
        {
            viewport->hide();
            if (split_view_controls) split_view_controls->hide();
            main_panel->setSize(GuiElement::GuiSizeMax, GuiElement::GuiSizeMax);
        }
        else
        {
            viewport->show();
            if (split_view_controls) split_view_controls->show();
            tileViewport();
        }
    }
    else main_panel->setSize(GuiElement::GuiSizeMax, GuiElement::GuiSizeMax);

    message_frame->hide();
    if (auto csf = my_spaceship.getComponent<CustomShipFunctions>())
    {
        // Show custom ship function messages.
        for (auto& f : csf->functions)
        {
            if (f.crew_positions.has(current_position) && f.type == CustomShipFunctions::Function::Type::Message)
            {
                message_frame->show();
                message_text->setText(f.caption);
                break;
            }
        }
    }

    // Update the impulse engine sound.
    if (my_spaceship) impulse_sound->update(delta);
    // If we're not the player ship (ie. we exploded), stop playing the impulse
    // engine sound.
    else impulse_sound->stop();

    // Local-only split viewport facing hotkeys.
    if (viewport && !split_view_sync && viewport->isVisible())
    {
        using CameraFacing = GuiViewportMainScreen::CameraFacing;
        bool facing_changed = false;
        if (keys.splitview_forward.getDown())
        {
            viewport->setCameraFacing(CameraFacing::Front);
            facing_changed = true;
        }
        if (keys.splitview_left.getDown())
        {
            viewport->setCameraFacing(CameraFacing::Left);
            facing_changed = true;
        }
        if (keys.splitview_right.getDown())
        {
            viewport->setCameraFacing(CameraFacing::Right);
            facing_changed = true;
        }
        if (keys.splitview_back.getDown())
        {
            viewport->setCameraFacing(CameraFacing::Back);
            facing_changed = true;
        }
        if (keys.splitview_target.getDown())
        {
            viewport->setCameraFacing(CameraFacing::Target);
            facing_changed = true;
        }
        if (facing_changed) syncSplitViewButtons();
    }

    if (keys.next_station.getDown())
        showNextTab(1);
    else if (keys.prev_station.getDown())
        showNextTab(-1);
    else if (keys.station_helms.getDown())
        showTab(findTab(getCrewPositionName(CrewPosition::helmsOfficer)));
    else if (keys.station_weapons.getDown())
        showTab(findTab(getCrewPositionName(CrewPosition::weaponsOfficer)));
    else if (keys.station_engineering.getDown())
        showTab(findTab(getCrewPositionName(CrewPosition::engineering)));
    else if (keys.station_science.getDown())
        showTab(findTab(getCrewPositionName(CrewPosition::scienceOfficer)));
    else if (keys.station_relay.getDown())
        showTab(findTab(getCrewPositionName(CrewPosition::relayOfficer)));
}

void CrewStationScreen::showNextTab(int offset)
{
    if (tabs.size() < 1) return;
    int current = 0;

    for(unsigned int n=0; n<tabs.size(); n++)
    {
        if (tabs[n].element->isVisible())
            current = n;
    }

    int next = (current + offset + tabs.size()) % tabs.size();

    showTab(tabs[next].element);
}

void CrewStationScreen::showTab(GuiElement* element)
{
    if (!element)
        return;

    for(CrewTabInfo& info : tabs)
    {
        if (info.element == element)
        {
            current_position = info.position;
            info.element->show();
            info.button->setValue(true);
            select_station_button->setText(info.button->getText());
            select_station_button->setIcon(info.button->getIcon());

            string keyboard_category = "";
            keyboard_category = populateShortcutsList(info.position);
            keyboard_help->setText(keyboard_general + keyboard_category);

            // Explicitly reset focus after switching tabs, such as when changed
            // via hotkey.
            focus(main_panel);
        }
        else 
        {
            info.element->hide();
            info.button->setValue(false);
        }
    }
}

GuiElement* CrewStationScreen::findTab(string name)
{
    for(CrewTabInfo& info : tabs)
    {
        if (info.button->getText() == name)
            return info.element;
    }

    return nullptr;
}

void CrewStationScreen::tileViewport()
{
    if (!viewport)
        return;

    if (current_position == CrewPosition::singlePilot)
    {
        main_panel->setSize(1000, GuiElement::GuiSizeMax);
        main_panel->layout.fill_width = false;
        viewport->setPosition(1000, 0, sp::Alignment::TopLeft);
    }
    else 
    {
        main_panel->setSize(1200, GuiElement::GuiSizeMax);
        main_panel->layout.fill_width = false;
        viewport->setPosition(1200, 0, sp::Alignment::TopLeft);
    }
}

bool CrewStationScreen::onPointerDown(sp::io::Pointer::Button button, glm::vec2 position, sp::io::Pointer::ID id)
{
    // Pass through most taps/clicks.
    if (GuiCanvas::onPointerDown(button, position, id)) return true;

    // Discard 3D viewport clicks unless we can handle them.
    if (!viewport || split_view_sync || !viewport->isVisible())
        return false;
    if (!viewport->getRect().contains(position))
        return false;

    // Rotate split view if we're handling the tap/click, same pattern as
    // standalone main screen.
    rotateSplitView(position.x < viewport->getCenterPoint().x);
    return true;
}

void CrewStationScreen::rotateSplitView(bool left)
{
    // If no viewport, don't bother.
    if (!viewport) return;

    GuiViewportMainScreen::CameraFacing next;
    switch (viewport->getCameraFacing())
    {
    case GuiViewportMainScreen::CameraFacing::Front:
        next = left
            ? GuiViewportMainScreen::CameraFacing::Left
            : GuiViewportMainScreen::CameraFacing::Right;
        break;
    case GuiViewportMainScreen::CameraFacing::Left:
        next = left
            ? GuiViewportMainScreen::CameraFacing::Back
            : GuiViewportMainScreen::CameraFacing::Front;
        break;
    case GuiViewportMainScreen::CameraFacing::Back:
        next = left
            ? GuiViewportMainScreen::CameraFacing::Right
            : GuiViewportMainScreen::CameraFacing::Left;
        break;
    case GuiViewportMainScreen::CameraFacing::Right:
        next = left
            ? GuiViewportMainScreen::CameraFacing::Front
            : GuiViewportMainScreen::CameraFacing::Back;
        break;
    default:
        next = GuiViewportMainScreen::CameraFacing::Front;
        break;
    }
    viewport->setCameraFacing(next);
    syncSplitViewButtons();
}

void CrewStationScreen::syncSplitViewButtons()
{
    if (!viewport) return;

    auto facing = viewport->getCameraFacing();
    if (split_front_button)
        split_front_button->setValue(facing == GuiViewportMainScreen::CameraFacing::Front);
    if (split_back_button)
        split_back_button->setValue(facing == GuiViewportMainScreen::CameraFacing::Back);
    if (split_left_button)
        split_left_button->setValue(facing == GuiViewportMainScreen::CameraFacing::Left);
    if (split_right_button)
        split_right_button->setValue(facing == GuiViewportMainScreen::CameraFacing::Right);
    if (split_target_button)
        split_target_button->setValue(facing == GuiViewportMainScreen::CameraFacing::Target);
}

void CrewStationScreen::closeSplitViewPopup()
{
    if (split_view_strip) split_view_strip->hide();

    if (split_view_open_button)
    {
        split_view_open_button
            ->setValue(false)
            ->show();
    }
}
