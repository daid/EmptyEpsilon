#pragma once

#include <memory>
#include "engine.h"
#include "threatLevelEstimate.h"
#include "playerInfo.h"

#include "gui/gui2_canvas.h"

#include "screenComponents/helpOverlay.h"

class GuiButton;
class GuiHelpOverlay;
class GuiPanel;
class GuiToggleButton;
class GuiViewportMainScreen;
class ImpulseSound;

class CrewStationScreen : public GuiCanvas, public Updatable
{
    P<ThreatLevelEstimate> threat_estimate;
public:
    explicit CrewStationScreen(RenderLayer* render_layer, bool with_3d_viewport);
    virtual void destroy() override;

    GuiContainer* getTabContainer();
    void addStationTab(GuiElement* element, CrewPosition position, string name, string icon);
    void finishCreation();

    virtual void update(float delta) override;

    virtual bool onPointerDown(sp::io::Pointer::Button button, glm::vec2 position, sp::io::Pointer::ID id) override;

private:
    GuiElement* main_panel;
    GuiViewportMainScreen* viewport{ nullptr };
    // If true, the split viewport follows the replicated main screen
    // camera controls and local split screen controls aren't shown.
    bool split_view_sync = true;
    GuiElement* split_view_controls{ nullptr };
    GuiToggleButton* split_view_open_button{ nullptr };
    GuiPanel* split_view_strip{ nullptr };
    GuiToggleButton* split_front_button{ nullptr };
    GuiToggleButton* split_back_button{ nullptr };
    GuiToggleButton* split_left_button{ nullptr };
    GuiToggleButton* split_right_button{ nullptr };
    GuiToggleButton* split_target_button{ nullptr };
    GuiButton* select_station_button;
    GuiPanel* button_strip;
    GuiHelpOverlay* keyboard_help;
    GuiPanel* message_frame;
    GuiScrollText* message_text;
    GuiButton* message_close_button;
    std::unique_ptr<ImpulseSound> impulse_sound;

    struct CrewTabInfo {
        GuiToggleButton* button;
        GuiElement* element;
        CrewPosition position;
    };

    CrewPosition current_position = CrewPosition::helmsOfficer;
    std::vector<CrewTabInfo> tabs;
    string keyboard_general = "";
    void showNextTab(int offset=1);
    void showTab(GuiElement* element);
    string populateShortcutsList(CrewPosition position);

    GuiElement* findTab(string name);

    void tileViewport();
    void syncSplitViewButtons();
    void closeSplitViewPopup();
    void rotateSplitView(bool left);
};
