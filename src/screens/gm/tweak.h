#pragma once

#include "gui/gui2_panel.h"
#include "ecs/entity.h"

class GuiButton;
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
    std::vector<std::function<void()>> apply_functions;
    std::function<void()> mark_dirty;

    sp::ecs::Entity entity;
};

class GuiEntityTweak : public GuiPanel
{
public:
    GuiEntityTweak(GuiContainer* owner);

    void open(sp::ecs::Entity target);

private:
    sp::ecs::Entity entity;
    GuiElement* content;
    std::vector<GuiTweakPage*> pages;
};
