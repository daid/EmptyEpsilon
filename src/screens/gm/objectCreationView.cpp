#include "objectCreationView.h"
#include "GMActions.h"
#include "i18n.h"
#include "gameGlobalInfo.h"
#include "ecs/query.h"
#include "components/collision.h"
#include "components/faction.h"
#include "components/rendering.h"
#include "gui/gui2_button.h"
#include "gui/gui2_panel.h"
#include "gui/gui2_selector.h"
#include "gui/gui2_listbox.h"
#include "gui/gui2_scrolltext.h"
#include "gui/gui2_textentry.h"
#include "screenComponents/rotatingModelView.h"
#include "menus/luaConsole.h"
#include <unordered_set>


GuiObjectCreationView::GuiObjectCreationView(GuiContainer* owner)
: GuiOverlay(owner, "OBJECT_CREATE_SCREEN", glm::u8vec4(0, 0, 0, 128))
{
    spawn_list = gameGlobalInfo->getGMSpawnableObjects();
    std::sort(spawn_list.begin(), spawn_list.end(), [](const GameGlobalInfo::ObjectSpawnInfo& a, const GameGlobalInfo::ObjectSpawnInfo& b) -> bool {
        return a.label.compare(b.label) < 0;
    });

    GuiPanel* box = new GuiPanel(this, "FRAME");
    box->setPosition(0, 0, sp::Alignment::Center)->setSize(1000, 650);
    box->setAttribute("padding", "20");
    box->setAttribute("layout", "horizontal");

    auto col1 = new GuiElement(box, "COLUMN_1");
    col1->setAttribute("stretch", "true");
    col1->setAttribute("layout", "vertical");
    auto col2 = new GuiElement(box, "COLUMN_2");
    col2->setAttribute("stretch", "true");
    col2->setAttribute("margin", "20,0");
    col2->setAttribute("layout", "vertical");
    auto col3 = new GuiElement(box, "COLUMN_3");
    col3->setAttribute("stretch", "true");
    col3->setAttribute("layout", "vertical");

    faction_selector = new GuiSelector(col1, "FACTION_SELECTOR",
        [this](int, string)
        {
            for (auto [entity, info] : sp::ecs::Query<FactionInfo>())
            {
                if (info.name == faction_selector->getSelectionValue())
                    gameGlobalInfo->on_gm_preview_faction_color = info.gm_color;
            }
            updateObjectIconColors();
        }
    );

    for (auto [entity, info] : sp::ecs::Query<FactionInfo>())
        faction_selector->addEntry(info.locale_name, info.name);

    faction_selector
        ->setSelectionIndex(0)
        ->setSize(GuiElement::GuiSizeMax, 50.0f);

    // Seed the initial faction color.
    for (auto [entity, info] : sp::ecs::Query<FactionInfo>())
        if (info.name == faction_selector->getSelectionValue())
            gameGlobalInfo->on_gm_preview_faction_color = info.gm_color;

    category_selector = new GuiListbox(col1, "CATEGORY_SELECTOR", [this](int index, string)
    {
        last_selection_index = -1;
        object_list->clear();
        object_filter->setText("");
        for(const auto& info : spawn_list) {
            if (info.category == category_selector->getSelectionValue()) {
                addObjectEntry(info);
            }
        }
    });
    std::unordered_set<string> categories_added;
    for(const auto& info : spawn_list) {
        if (categories_added.find(info.category) == categories_added.end()) {
            categories_added.insert(info.category);
            category_selector->addEntry(info.category, info.category);
        }
    }
    category_selector->setSelectionIndex(0);
    category_selector->setAttribute("stretch", "true");

    object_filter = new GuiTextEntry(col2, "OBJECT_FILTER", "");
    object_filter->setTextSize(20)->setSize(GuiElement::GuiSizeMax, 30)->setAttribute("fill_width", "true");
    object_filter->callback([this](string value) {
        value = value.lower();
        last_selection_index = -1;
        object_list->clear();
        for(const auto& info : spawn_list) {
            if (info.category == category_selector->getSelectionValue() && info.label.lower().find(value) >= 0) {
                addObjectEntry(info);
            }
        }
    });
    object_list = new GuiListbox(col2, "OBJECT_LIST", [this](int index, string value) {
        for(auto& info : spawn_list) {
            if (info.category == category_selector->getSelectionValue() && info.label == value) {
                if (last_selection_index == index) {
                    if (info.icon == "")
                        gameGlobalInfo->on_gm_click_cursor = gameGlobalInfo->DEFAULT_ON_GM_CLICK_CURSOR;
                    else
                        gameGlobalInfo->on_gm_click_cursor = info.icon;

                    // Create a temporary entity to read its RadarTrace for the
                    // hover preview, then immediately destroy it.
                    {
                        auto temp_res = info.create_callback.call<sp::ecs::Entity>();
                        if (temp_res.isOk())
                        {
                            auto temp_e = temp_res.value();
                            if (auto trace = temp_e.getComponent<RadarTrace>())
                                gameGlobalInfo->on_gm_preview_trace = *trace;
                            else
                                gameGlobalInfo->on_gm_preview_trace = std::nullopt;
                            temp_e.destroy();
                        }
                        else
                        {
                            gameGlobalInfo->on_gm_preview_trace = std::nullopt;
                        }
                    }

                    gameGlobalInfo->on_gm_click = [&info, this] (glm::vec2 position, std::optional<float> rotation)
                    {
                        auto res = info.create_callback.call<sp::ecs::Entity>();
                        LuaConsole::checkResult(res);
                        if (res.isOk()) {
                            auto e = res.value();
                            if (auto transform = e.getComponent<sp::Transform>())
                            {
                                transform->setPosition(position);
                                if (rotation)
                                    transform->setRotation(*rotation);
                            }
                            auto& faction = e.getOrAddComponent<Faction>();
                            faction.entity = Faction::find(faction_selector->getSelectionValue());
                        }
                    };
                } else {
                    gameGlobalInfo->on_gm_click_cursor = gameGlobalInfo->DEFAULT_ON_GM_CLICK_CURSOR;
                    description->setText(info.description);

                    // Update the 3D preview. Create a full entity to read its
                    // MeshRenderComponent, copy it to a display-only entity,
                    // then immediately destroy the full one so it has no effect
                    // on the simulation.
                    if (preview_entity)
                        preview_entity.destroy();
                    preview_entity = {};

                    auto prev_res = info.create_callback.call<sp::ecs::Entity>();
                    if (prev_res.isOk()) {
                        auto full = prev_res.value();
                        if (auto* mrc = full.getComponent<MeshRenderComponent>()) {
                            preview_entity = sp::ecs::Entity::create();
                            preview_entity.addComponent<MeshRenderComponent>() = *mrc;
                        }
                        full.destroy();
                    }
                }
            }
        }
        last_selection_index = index;
    });
    object_list->setTextSize(20)->setButtonHeight(30)->setAttribute("stretch", "true");
    for(const auto& info : spawn_list) {
        if (info.category == category_selector->getSelectionValue()) {
            addObjectEntry(info);
        }
    }

    model_area = new GuiElement(col3, "MODEL_PREVIEW_AREA");
    model_area->setSize(GuiElement::GuiSizeMax, 250.f);
    model_view = new GuiRotatingModelView(model_area, "MODEL_PREVIEW", preview_entity);
    model_view->setSize(GuiElement::GuiSizeMax, GuiElement::GuiSizeMax);

    description = new GuiScrollText(col3, "DESCRIPTION", "");
    description->setAttribute("stretch", "true");

    (new GuiButton(col1, "CLOSE_BUTTON", tr("button", "Cancel"), [this]() {
        if (preview_entity)
            preview_entity.destroy();
        preview_entity = {};
        this->hide();
    }))->setSize(300, 50);
}

void GuiObjectCreationView::addObjectEntry(const GameGlobalInfo::ObjectSpawnInfo& info)
{
    int index = object_list->addEntry(info.label, info.label);
    object_list->setEntryIcon(index, info.icon);
    object_list->setEntryIconColor(index, info.icon_color != glm::u8vec4{} ? info.icon_color : gameGlobalInfo->on_gm_preview_faction_color);
}

void GuiObjectCreationView::updateObjectIconColors()
{
    if (!object_list) return;
    for (const auto& info : spawn_list)
    {
        int index = object_list->indexByValue(info.label);
        if (index < 0) continue;
        object_list->setEntryIconColor(index, info.icon_color != glm::u8vec4{} ? info.icon_color : gameGlobalInfo->on_gm_preview_faction_color);
    }
}

bool GuiObjectCreationView::onMouseDown(sp::io::Pointer::Button button, glm::vec2 position, sp::io::Pointer::ID id)
{   //Catch clicks.
    return true;
}
