#pragma once

#include "gui/gui2_panel.h"
#include "ecs/entity.h"

#include <vector>

class GuiButton;
class GuiLabel;
class GuiListbox;
class GuiTextEntry;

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
    GuiEntityTweak(GuiContainer* owner);

    void open(sp::ecs::Entity target);
    virtual void onDraw(sp::RenderTarget& renderer) override;

private:
    // Show the top-level tweak page groups.
    void showGroups();
    // Show the tweak pages belonging to the given group.
    void showGroupComponents(int group_index);
    // Show tweak pages whose label contains the given query.
    void showSearchResults(const string& query);

    sp::ecs::Entity entity;
    GuiElement* content;
    // All tweak pages.
    std::vector<GuiTweakPage*> pages;
    // Labels associated with each tweak page.
    std::vector<string> page_labels;
    // Groups of tweak pages for navigation. A page can belong to
    // multiple groups, but should belong to at least one.
    struct TweakGroup
    {
        string name;
        std::vector<int> page_indices;
    };
    std::vector<TweakGroup> component_groups;
    // Text filter for selecting a component's tweak page by label.
    GuiTextEntry* search_filter;
    // Toggle to show only components present on the selected entity.
    GuiButton* show_existing_toggle;
    bool show_only_existing = false;
    GuiLabel* component_label;
    GuiListbox* component_list;
    // Page indices shown in the current group view, in list order
    // (excluding the "Back" entry).
    std::vector<int> filtered_indices;
    // Group indices shown in the top-level view, in list order.
    // Groups with no pages are omitted.
    std::vector<int> filtered_group_indices;
    // Page indices matching the current search query, in list order.
    std::vector<int> search_result_indices;
    // Index of the group shown in GroupComponents mode, or -1 otherwise.
    int current_group_index = -1;

    enum class NavMode
    {
        Groups,
        GroupComponents,
        Search
    };
    NavMode nav_mode = NavMode::Groups;
};
