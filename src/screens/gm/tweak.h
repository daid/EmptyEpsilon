#ifndef SCREEN_GM_TWEAK_H
#define SCREEN_GM_TWEAK_H

#include "gui/gui2_panel.h"
#include "ecs/entity.h"


class GuiButton;
class GuiListbox;

std::vector<sp::ecs::Entity> getNonSpatialEntities();

class GuiTweakPage : public GuiElement
{
public:
    GuiTweakPage(GuiContainer* owner);

    void open(sp::ecs::Entity);
    virtual void onDraw(sp::RenderTarget& target) override;

    std::function<bool(sp::ecs::Entity)> has_component;
    std::function<void(sp::ecs::Entity)> add_component;
    std::function<void(sp::ecs::Entity)> remove_component;

    GuiButton* add_remove_button;
    GuiElement* tweaks;

    sp::ecs::Entity entity;
};

class GuiEntityTweak : public GuiPanel
{
public:
    GuiEntityTweak(GuiContainer* owner, bool include_faction_info = false);

    void open(sp::ecs::Entity target);

private:
    bool include_faction_info;
    sp::ecs::Entity entity;
    GuiElement* content;
    GuiListbox* page_list;
    std::vector<GuiTweakPage*> pages;
};

#endif//SCREEN_GM_TWEAK_H
