#include "tweak.h"
#include <i18n.h>
#include "playerInfo.h"
#include "engine.h"
#include "ai/ai.h"
#include "ecs/query.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <type_traits>

#include "components/collision.h"
#include "components/database.h"
#include "components/name.h"
#include "components/ai.h"
#include "components/avoidobject.h"
#include "components/beamweapon.h"
#include "components/comms.h"
#include "components/coolant.h"
#include "components/customshipfunction.h"
#include "components/destroy.h"
#include "components/docking.h"
#include "components/faction.h"
#include "components/gravity.h"
#include "components/hacking.h"
#include "components/hull.h"
#include "components/impulse.h"
#include "components/internalrooms.h"
#include "components/jumpdrive.h"
#include "components/lifetime.h"
#include "components/maneuveringthrusters.h"
#include "components/missile.h"
#include "components/missiletubes.h"
#include "components/moveto.h"
#include "components/name.h"
#include "components/orbit.h"
#include "components/pickup.h"
#include "components/player.h"
#include "components/probe.h"
#include "components/radar.h"
#include "components/radarblock.h"
#include "components/reactor.h"
#include "components/rendering.h"
#include "components/scanning.h"
#include "components/selfdestruct.h"
#include "components/sfx.h"
#include "components/shiplog.h"
#include "components/shields.h"
#include "components/spin.h"
#include "components/target.h"
#include "components/warpdrive.h"
#include "components/zone.h"

#include "gui/gui2_listbox.h"
#include "gui/gui2_keyvaluedisplay.h"
#include "gui/gui2_label.h"
#include "gui/gui2_progressbar.h"
#include "gui/gui2_textentry.h"
#include "gui/gui2_selector.h"
#include "gui/gui2_scrollbar.h"
#include "gui/gui2_slider.h"
#include "gui/gui2_togglebutton.h"
#include "gui/gui2_scrolltext.h"

// Normalize angles to 0-360 (#2990)
static float normalizeAngle(float angle)
{
    angle = fmodf(angle, 360.0f);
    if (angle < 0.0f) angle += 360.0f;
    return angle;
}

// String conversion function for FactionRelation enum
static string factionRelationToString(FactionRelation relation)
{
    switch(relation)
    {
    case FactionRelation::Friendly: return tr("faction_relation", "Friendly");
    case FactionRelation::Neutral: return tr("faction_relation", "Neutral");
    case FactionRelation::Enemy: return tr("faction_relation", "Enemy");
    }
    return "?";
}

static string getFactionDisplayName(const FactionInfo& info)
{
    return info.locale_name.empty() ? info.name : info.locale_name;
}

// String conversion function for DockingPort::State enum
static string getDockingStateString(DockingPort::State state)
{
    switch(state)
    {
    case DockingPort::State::NotDocking: return tr("docking_state", "Not docking");
    case DockingPort::State::Docking: return tr("docking_state", "Docking");
    case DockingPort::State::Docked: return tr("docking_state", "Docked");
    }
    return "Unknown";
}

// Single-line GuiTextEntry adapted for GM tweak
class GuiTextTweak : public GuiTextEntry {
public:
    GuiTextTweak(GuiContainer* owner) : GuiTextEntry(owner, "", "") {
        setSize(GuiElement::GuiSizeMax, 30);
        setTextSize(20);
    }
    virtual void onDraw(sp::RenderTarget& target) override {
        if (!focus) setText(update_func());
        GuiTextEntry::onDraw(target);
    }
    std::function<string()> update_func;
};

// GuiSlider adapted for GM tweak, with manual value entry.
class GuiSliderTweak : public GuiElement
{
public:
    GuiSliderTweak(GuiContainer* owner, const string& label, float min_value, float max_value, float start_value, GuiSlider::func_t user_callback)
    : GuiElement(owner, "")
    {
        setSize(GuiElement::GuiSizeMax, 30.0f);
        setAttribute("layout", "horizontal");

        slider = new GuiSlider(this, "", min_value, max_value, start_value,
            [this, user_callback](float value)
            {
                value_entry->setText(formatValue(value));
                if (user_callback) user_callback(value);
            }
        );
        slider->setSize(GuiElement::GuiSizeMax, 30.0f);

        value_entry = new GuiTextEntry(this, "", "");
        value_entry
            ->setTextSize(18.0f)
            ->callback(
                [min_value, max_value, this, user_callback](string text)
                {
                    // Allow scaling factors for units, such as distances in U
                    const float scale = display_scale == 0.0f ? 1.0f : display_scale;
                    const float val = std::clamp(text.toFloat() / scale, min_value, max_value);
                    slider->setValue(val);
                    if (user_callback) user_callback(val);
                }
            )
            ->setSize(70.0f, 30.0f);
    }

    virtual void onDraw(sp::RenderTarget& target) override
    {
        if (update_func)
        {
            float val = update_func();
            if (val != last_value)
            {
                last_value = val;
                slider->setValue(val);
                value_entry->setText(formatValue(val));
            }
        }
        GuiElement::onDraw(target);
    }

    GuiSliderTweak* setValue(float value)
    {
        slider->setValue(value);
        value_entry->setText(formatValue(value));
        return this;
    }

    GuiSliderTweak* setDisplayScale(float scale, int precision = 2)
    {
        display_scale = scale;
        display_precision = precision;
        return this;
    }

    float getValue()
    {
        return slider->getValue();
    }

    GuiSliderTweak* addOverlay(uint8_t num_ticks, float size)
    {
        // Text entry already shows the value, so don't use the slider's label.
        return this;
    }

    GuiSliderTweak* addSnapValue(float value, float snap_distance)
    {
        slider->addSnapValue(value, snap_distance);
        return this;
    }
    std::function<float()> update_func;
    GuiSlider* slider;
    GuiTextEntry* value_entry;
private:
    string formatValue(float value) const
    {
        return string(value * display_scale, display_precision);
    }

    float display_scale = 1.0f;
    // Default to 2 decimal points
    int display_precision = 2;
    // Explicitly uninitiailized to avoid checking against a potentially useful
    // value
    float last_value = std::numeric_limits<float>::quiet_NaN();
};

class GuiToggleTweak : public GuiToggleButton
{
public:
    GuiToggleTweak(GuiContainer* owner, const string& label, GuiToggleButton::func_t callback) : GuiToggleButton(owner, "", label, callback) {
        setSize(GuiElement::GuiSizeMax, 30);
        setTextSize(20);
    }
    virtual void onDraw(sp::RenderTarget& target) override {
        if (update_func) setValue(update_func());
        GuiToggleButton::onDraw(target);
    }
    std::function<bool()> update_func;
};
class GuiVectorTweak : public GuiSelector {
public:
    GuiVectorTweak(GuiContainer* owner, string id)
    : GuiSelector(owner, id, [](int index, string value) {}) {
        setSize(GuiElement::GuiSizeMax, 30);
        setTextSize(20);
    }
    virtual void onDraw(sp::RenderTarget& target) override {
        if (update_func) {
            int count = update_func();
            while(count > entryCount())
                addEntry(string(entryCount()+1), entryCount());
            while(count < entryCount())
                removeEntry(entryCount()-1);
            if (count > 0 && getSelectionIndex() < 0)
                setSelectionIndex(0);
            else if (getSelectionIndex() >= count)
                setSelectionIndex(count > 0 ? count - 1 : -1);
        }
        GuiSelector::onDraw(target);
    }
    std::function<size_t()> update_func;
};
class GuiSelectorTweak : public GuiSelector {
public:
    GuiSelectorTweak(GuiContainer* owner, string id, GuiSelector::func_t callback)
    : GuiSelector(owner, id, callback) {
        setSize(GuiElement::GuiSizeMax, 30);
        setTextSize(20);
    }
    virtual void onDraw(sp::RenderTarget& target) override {
        if (update_func) {
            auto new_index = update_func();
            if (new_index != getSelectionIndex())
                setSelectionIndex(new_index);
        }
        GuiSelector::onDraw(target);
    }
    std::function<int()> update_func;
};

// Scrollable container for tweak rows.
class GuiTweakScrollArea : public GuiElement
{
public:
    GuiTweakScrollArea(GuiContainer* owner, string id)
    : GuiElement(owner, id)
    {
        scrollbar = new GuiScrollbar(this, id + "_SCROLL", 0, 0, 0, [](int value) {});
        scrollbar
            ->setClickChange(30)
            ->setPosition(0.0f, 0.0f, sp::Alignment::TopRight)
            ->setSize(30.0f, GuiElement::GuiSizeMax)
            ->hide();
    }

    virtual void onUpdate() override
    {
        float total_height = 0.0f;
        for (GuiElement* child : children)
        {
            if (child == scrollbar || child->isDestroyed())
                continue;
            total_height += child->layout.size.y + child->layout.margin.top + child->layout.margin.bottom;
        }

        int content_height = static_cast<int>(std::ceil(total_height));
        int viewport_height = static_cast<int>(rect.size.y);
        // Do not decide scrollbar visibility before the first layout pass has
        // given this container its real viewport size.
        bool needs_scrolling = rect.size.y > 1.0f && content_height > viewport_height;

        scrollbar
            ->setRange(0, content_height)
            ->setValueSize(std::max(1, viewport_height))
            ->setVisible(needs_scrolling);
        if (!needs_scrolling)
            scrollbar->setValue(0);

        int scroll = scrollbar->getValue();
        float scrollbar_width = needs_scrolling ? scrollbar->getSize().x : 0.0f;
        float y = 0.0f;
        for (GuiElement* child : children)
        {
            if (child == scrollbar || child->isDestroyed())
                continue;

            float height = child->layout.size.y + child->layout.margin.top + child->layout.margin.bottom;
            child->layout.margin.right = scrollbar_width;

            bool visible = !needs_scrolling || (y >= scroll && y + height <= scroll + viewport_height);
            child->setVisible(visible);
            if (visible)
                child->layout.position.y = y - scroll;

            y += height;
        }
    }

    virtual bool onMouseWheelScroll(glm::vec2 position, float value) override
    {
        if (!scrollbar->isVisible())
            return false;
        scrollbar->setValue(scrollbar->getValue() - static_cast<int>(value * 60.0f));
        return true;
    }

private:
    GuiScrollbar* scrollbar;
};

// GM tweak selector to pick an active entity
class GuiEntityPicker : public GuiSelector
{
public:
    GuiEntityPicker(GuiContainer* owner, string id, GuiSelector::func_t callback)
    : GuiSelector(owner, id, callback)
    {
        setSize(GuiElement::GuiSizeMax, 30.0f);
        setTextSize(18.0f);
        addEntry(tr("tweak-entity", "(None)"), "");
    }

    virtual void onDraw(sp::RenderTarget& target) override
    {
        updateEntityList();
        if (update_func)
        {
            auto entity = update_func();
            if (!entity) setSelectionIndex(0);
            // Find entity in list
            else
            {
                string search_key = entity.toString();
                for (int i = 0; i < entryCount(); i++)
                {
                    if (getEntryValue(i) == search_key)
                    {
                        if (getSelectionIndex() != i) setSelectionIndex(i);
                        break;
                    }
                }
            }
        }

        GuiSelector::onDraw(target);
    }
    std::function<sp::ecs::Entity()> update_func;

private:
    float last_update_time = 0.0f;

    void updateEntityList()
    {
        // Update entity list no more than once per second.
        if (engine->getElapsedTime() - last_update_time < 1.0f) return;

        last_update_time = engine->getElapsedTime();

        int current_selection = getSelectionIndex();
        string current_value = current_selection >= 0 ? getEntryValue(current_selection) : "";

        // Clear all entries except "(None)".
        while (entryCount() > 1) removeEntry(entryCount() - 1);

        // Assume a callsign indicates enough utility to list here.
        // TODO: Make selection criteria more flexible
        for (auto [entity, callsign] : sp::ecs::Query<CallSign>())
        {
            string label = callsign.callsign;
            if (auto type_name = entity.getComponent<TypeName>())
                label = label + " (" + type_name->type_name + ")";
            addEntry(label, entity.toString());
        }

        // Restore selection if entity still exists
        if (!current_value.empty())
        {
            for (int i = 0; i < entryCount(); i++)
            {
                if (getEntryValue(i) == current_value)
                {
                    setSelectionIndex(i);
                    return;
                }
            }
        }

        // Default to none
        setSelectionIndex(0);
    }
};

// GM tweak for selecting a Database entity as anoter Database entity's parent.
// (Entity selector filtered to Database entities)
// TODO: Redundant if GuiEntityPicker gets better filtering options
class GuiDatabaseParentPicker : public GuiSelector
{
public:
    GuiDatabaseParentPicker(GuiContainer* owner, string id, GuiSelector::func_t callback)
    : GuiSelector(owner, id, callback)
    {
        setSize(GuiElement::GuiSizeMax, 30.0f);
        setTextSize(20.0f);
        addEntry(tr("tweak-entity", "(None)"), "");
    }

    virtual void onDraw(sp::RenderTarget& target) override
    {
        updateEntityList();
        if (update_func)
        {
            auto entity = update_func();

            if (!entity) setSelectionIndex(0); // None
            else
            {
                // Find entity in list
                string search_key = entity.toString();
                for (int i = 0; i < entryCount(); i++)
                {
                    if (getEntryValue(i) == search_key)
                    {
                        if (getSelectionIndex() != i) setSelectionIndex(i);
                        break;
                    }
                }
            }
        }

        GuiSelector::onDraw(target);
    }

    std::function<sp::ecs::Entity()> update_func;

private:
    float last_update_time = 0.0f;

    void updateEntityList()
    {
        // Update entity list no more than once per second.
        if (engine->getElapsedTime() - last_update_time < 1.0f) return;
        last_update_time = engine->getElapsedTime();

        int current_selection = getSelectionIndex();
        string current_value = current_selection >= 0 ? getEntryValue(current_selection) : "";

        // Clear all entries except "(None)"
        while(entryCount() > 1) removeEntry(entryCount() - 1);

        // Add all Database entities
        for (auto [entity, db] : sp::ecs::Query<Database>())
        {
            string label = db.name.empty() ? "(unnamed)" : db.name;
            // Show parent name if available
            if (db.parent)
            {
                if (auto parent_db = db.parent.getComponent<Database>())
                    label = parent_db->name + " > " + label;
            }

            addEntry(label, entity.toString());
        }

        // Restore selection if entity still exists
        if (!current_value.empty())
        {
            for (int i = 0; i < entryCount(); i++)
            {
                if (getEntryValue(i) == current_value)
                {
                    setSelectionIndex(i);
                    return;
                }
            }
        }

        // Default to none
        setSelectionIndex(0);
    }
};

// GM tweak for editing 2D X/Y vector values
class GuiVec2Tweak : public GuiElement
{
public:
    GuiVec2Tweak(GuiContainer* owner) : GuiElement(owner, "")
    {
        setSize(GuiElement::GuiSizeMax, 30.0f);
        setAttribute("layout", "horizontal");

        auto x_label = new GuiLabel(this, "", "X:", 20.0f);
        x_label->setSize(20.0f, 30.0f);

        x_input = new GuiTextEntry(this, "", "");
        x_input
            ->setTextSize(20.0f)
            ->callback(
                [this](string text)
                {
                    if (callback)
                    {
                        glm::vec2 value = update_func ? update_func() : glm::vec2(0.0f, 0.0f);
                        value.x = text.toFloat();
                        callback(value);
                    }
                }
            )
            ->setSize(GuiElement::GuiSizeMax, 30.0f);

        auto y_label = new GuiLabel(this, "", "Y:", 20.0f);
        y_label->setSize(20.0f, 30.0f);

        y_input = new GuiTextEntry(this, "", "");
        y_input
            ->setTextSize(20.0f)
            ->callback(
                [this](string text)
                {
                    if (callback)
                    {
                        glm::vec2 value = update_func ? update_func() : glm::vec2(0, 0);
                        value.y = text.toFloat();
                        callback(value);
                    }
                }
            )
            ->setSize(GuiElement::GuiSizeMax, 30.0f);
    }

    virtual void onDraw(sp::RenderTarget& target) override
    {
        if (update_func)
        {
            glm::vec2 value = update_func();
            // Update only if text isn't manually edited
            if (x_input->getText().toFloat() != value.x)
                x_input->setText(string(value.x, 1));
            if (y_input->getText().toFloat() != value.y)
                y_input->setText(string(value.y, 1));
        }

        GuiElement::onDraw(target);
    }

    std::function<glm::vec2()> update_func;
    std::function<void(glm::vec2)> callback;
    GuiTextEntry* x_input;
    GuiTextEntry* y_input;
};

// GM tweak to edit a value and its maximum on one row (i.e. ship energy)
class GuiValueMaxTweak : public GuiElement
{
public:
    GuiValueMaxTweak(GuiContainer* owner) : GuiElement(owner, "")
    {
        setSize(GuiElement::GuiSizeMax, 30.0f);
        setAttribute("layout", "horizontal");

        val_input = new GuiTextEntry(this, "", "");
        val_input
            ->setTextSize(20.0f)
            ->callback(
                [this](string text)
                {
                    if (val_callback) val_callback(text.toFloat());
                }
            )
            ->setSize(GuiElement::GuiSizeMax, 30.0f);

        auto sep = new GuiLabel(this, "", "/", 20.0f);
        sep->setSize(20.0f, 30.0f);

        max_input = new GuiTextEntry(this, "", "");
        max_input
            ->setTextSize(20.0f)
            ->callback(
                [this](string text)
                {
                    if (max_callback) max_callback(text.toFloat());
                }
            )
            ->setSize(GuiElement::GuiSizeMax, 30.0f);
    }

    virtual void onDraw(sp::RenderTarget& target) override
    {
        if (val_update_func)
        {
            auto val = val_update_func();
            if (val_input->getText().toFloat() != val)
                val_input->setText(string(val, display_precision));
        }

        if (max_update_func)
        {
            auto max = max_update_func();
            if (max_input->getText().toFloat() != max)
                max_input->setText(string(max, display_precision));
        }

        GuiElement::onDraw(target);
    }

    GuiValueMaxTweak* setDisplayPrecision(int precision)
    {
        display_precision = precision;
        return this;
    }

    std::function<float()> val_update_func;
    std::function<float()> max_update_func;
    std::function<void(float)> val_callback;
    std::function<void(float)> max_callback;
    GuiTextEntry* val_input;
    GuiTextEntry* max_input;
private:
    // Default to 1 decimal point
    int display_precision = 1;
};

// GM tweak for editing 3D X/Y/Z vector values
class GuiVec3Tweak : public GuiElement
{
public:
    GuiVec3Tweak(GuiContainer* owner) : GuiElement(owner, "")
    {
        setSize(GuiElement::GuiSizeMax, 30.0f);
        setAttribute("layout", "horizontal");

        auto x_label = new GuiLabel(this, "", "X:", 20.0f);
        x_label->setSize(20.0f, 30.0f);

        x_input = new GuiTextEntry(this, "", "");
        x_input
            ->setTextSize(20.0f)
            ->callback(
                [this](string text)
                {
                    if (callback)
                    {
                        glm::vec3 value = update_func ? update_func() : glm::vec3(0.0f, 0.0f, 0.0f);
                        value.x = text.toFloat();
                        callback(value);
                    }
                }
            )
            ->setSize(GuiElement::GuiSizeMax, 30.0f);

        auto y_label = new GuiLabel(this, "", "Y:", 20.0f);
        y_label->setSize(20.0f, 30.0f);

        y_input = new GuiTextEntry(this, "", "");
        y_input
            ->setTextSize(20.0f)
            ->callback(
                [this](string text)
                {
                    if (callback)
                    {
                        glm::vec3 value = update_func ? update_func() : glm::vec3(0.0f, 0.0f, 0.0f);
                        value.y = text.toFloat();
                        callback(value);
                    }
                }
            )
            ->setSize(GuiElement::GuiSizeMax, 30.0f);

        auto z_label = new GuiLabel(this, "", "Z:", 20.0f);
        z_label->setSize(20.0f, 30.0f);

        z_input = new GuiTextEntry(this, "", "");
        z_input
            ->setTextSize(20.0f)
            ->callback(
                [this](string text)
                {
                    if (callback)
                    {
                        glm::vec3 value = update_func ? update_func() : glm::vec3(0.0f, 0.0f, 0.0f);
                        value.z = text.toFloat();
                        callback(value);
                    }
                }
            )
            ->setSize(GuiElement::GuiSizeMax, 30.0f);
    }

    virtual void onDraw(sp::RenderTarget& target) override
    {
        if (update_func)
        {
            glm::vec3 value = update_func();
            if (x_input->getText().toFloat() != value.x)
                x_input->setText(string(value.x, 1));
            if (y_input->getText().toFloat() != value.y)
                y_input->setText(string(value.y, 1));
            if (z_input->getText().toFloat() != value.z)
                z_input->setText(string(value.z, 1));
        }

        GuiElement::onDraw(target);
    }

    std::function<glm::vec3()> update_func;
    std::function<void(glm::vec3)> callback;
    GuiTextEntry* x_input;
    GuiTextEntry* y_input;
    GuiTextEntry* z_input;
};

// Read-only progress bar for runtime values
class GuiProgressbarTweak : public GuiProgressbar
{
public:
    GuiProgressbarTweak(GuiContainer* owner, float min_value, float max_value)
    : GuiProgressbar(owner, "", min_value, max_value, 0.0f)
    {
        setSize(GuiElement::GuiSizeMax, 30.0f);
    }

    virtual void onDraw(sp::RenderTarget& target) override
    {
        string label;
        if (update_func)
        {
            float value = update_func();
            setValue(value);
            label = string(value * display_scale, display_precision);
        }
        setText("");
        GuiProgressbar::onDraw(target);
        target.drawText(rect, label, sp::Alignment::Center, 20.0f);
    }

    GuiProgressbarTweak* setDisplayScale(float scale, int precision = 2)
    {
        display_scale = scale;
        display_precision = precision;
        return this;
    }

    std::function<float()> update_func;
private:
    float display_scale = 1.0f;
    // Default to 2 decimal points
    int display_precision = 2;
};

// Read-only text value
class GuiReadOnlyLabel : public GuiLabel
{
public:
    GuiReadOnlyLabel(GuiContainer* owner) : GuiLabel(owner, "", "", 20.0f)
    {
        setSize(GuiElement::GuiSizeMax, 30.0f);
    }

    virtual void onDraw(sp::RenderTarget& target) override
    {
        if (update_func) setText(update_func());
        GuiLabel::onDraw(target);
    }

    std::function<string()> update_func;
};

// GM tweak for editing glm::vec4 R/G/B/A u8 (0-255) color values, with preview
// Use GuiVec3ColorPicker for R/G/B float (0-1) values
class GuiColorPicker : public GuiElement
{
public:
    GuiColorPicker(GuiContainer* owner) : GuiElement(owner, "")
    {
        setSize(GuiElement::GuiSizeMax, 150.0f);
        setAttribute("layout", "vertical");

        // Red slider
        auto r_row = new GuiElement(this, "");
        r_row
            ->setSize(GuiElement::GuiSizeMax, 30.0f)
            ->setAttribute("layout", "horizontal");

        auto r_label = new GuiLabel(r_row, "", tr("tweak-color-red", "R:"), 20.0f);
        r_label->setSize(30.0f, 30.0f);

        r_slider = new GuiSliderTweak(r_row, "", 0.0f, 255.0f, 0.0f,
            [this](float value)
            {
                if (callback && update_func)
                {
                    auto color = update_func();
                    color.r = static_cast<uint8_t>(value);
                    callback(color);
                }
            }
        );
        r_slider->setSize(GuiElement::GuiSizeMax, 30.0f);

        // Green slider
        auto g_row = new GuiElement(this, "");
        g_row
            ->setSize(GuiElement::GuiSizeMax, 30.0f)
            ->setAttribute("layout", "horizontal");

        auto g_label = new GuiLabel(g_row, "", tr("tweak-color-green", "G:"), 20.0f);
        g_label->setSize(30.0f, 30.0f);
        g_slider = new GuiSliderTweak(g_row, "", 0.0f, 255.0f, 0.0f,
            [this](float value)
            {
                if (callback && update_func)
                {
                    auto color = update_func();
                    color.g = static_cast<uint8_t>(value);
                    callback(color);
                }
            }
        );
        g_slider->setSize(GuiElement::GuiSizeMax, 30.0f);

        // Blue slider
        auto b_row = new GuiElement(this, "");
        b_row
            ->setSize(GuiElement::GuiSizeMax, 30.0f)
            ->setAttribute("layout", "horizontal");

        auto b_label = new GuiLabel(b_row, "", tr("tweak-color-blue", "B:"), 20.0f);
        b_label->setSize(30.0f, 30.0f);

        b_slider = new GuiSliderTweak(b_row, "", 0.0f, 255.0f, 0.0f,
            [this](float value)
            {
                if (callback && update_func)
                {
                    auto color = update_func();
                    color.b = static_cast<uint8_t>(value);
                    callback(color);
                }
            }
        );
        b_slider->setSize(GuiElement::GuiSizeMax, 30.0f);

        // Alpha slider
        auto a_row = new GuiElement(this, "");
        a_row
            ->setSize(GuiElement::GuiSizeMax, 30.0f)
            ->setAttribute("layout", "horizontal");

        auto a_label = new GuiLabel(a_row, "", tr("tweak-color-alpha", "A:"), 20.0f);
        a_label->setSize(30.0f, 30.0f);

        a_slider = new GuiSliderTweak(a_row, "", 0.0f, 255.0f, 255.0f,
            [this](float value)
            {
                if (callback && update_func)
                {
                    auto color = update_func();
                    color.a = static_cast<uint8_t>(value);
                    callback(color);
                }
            }
        );
        a_slider->setSize(GuiElement::GuiSizeMax, 30.0f);

        // Preview row
        auto preview_row = new GuiElement(this, "");
        preview_row
            ->setSize(GuiElement::GuiSizeMax, 30.0f)
            ->setAttribute("layout", "horizontal");
    }

    virtual void onDraw(sp::RenderTarget& target) override
    {
        glm::u8vec4 color{255, 255, 255, 255};

        if (update_func)
        {
            color = update_func();
            r_slider->setValue(static_cast<float>(color.r));
            g_slider->setValue(static_cast<float>(color.g));
            b_slider->setValue(static_cast<float>(color.b));
            a_slider->setValue(static_cast<float>(color.a));
        }

        GuiElement::onDraw(target);

        // Draw color preview in the bottom element
        target.fillRect(
            sp::Rect(rect.position.x, rect.position.y + 120.0f, rect.size.x, 30.0f),
            color
        );
    }

    std::function<glm::u8vec4()> update_func;
    std::function<void(glm::u8vec4)> callback;
    GuiSliderTweak* r_slider;
    GuiSliderTweak* g_slider;
    GuiSliderTweak* b_slider;
    GuiSliderTweak* a_slider;
};

// GM tweak for editing R/G/B float (0-1) color values
// Use GuiColorPicker for R/G/B/A u8 (0-255) values
class GuiVec3ColorPicker : public GuiElement
{
public:
    GuiVec3ColorPicker(GuiContainer* owner) : GuiElement(owner, "")
    {
        setSize(GuiElement::GuiSizeMax, 120.0f);
        setAttribute("layout", "vertical");

        // Red slider
        auto r_row = new GuiElement(this, "");
        r_row
            ->setSize(GuiElement::GuiSizeMax, 30.0f)
            ->setAttribute("layout", "horizontal");

        auto r_label = new GuiLabel(r_row, "", tr("tweak-color-red", "R:"), 20.0f);
        r_label->setSize(30.0f, 30.0f);
        r_slider = new GuiSliderTweak(r_row, "", 0.0f, 1.0f, 0.0f,
            [this](float value)
            {
                if (callback && update_func)
                {
                    auto color = update_func();
                    color.r = value;
                    callback(color);
                }
            }
        );
        r_slider->setSize(GuiElement::GuiSizeMax, 30.0f);

        // Green slider
        auto g_row = new GuiElement(this, "");
        g_row
            ->setSize(GuiElement::GuiSizeMax, 30.0f)
            ->setAttribute("layout", "horizontal");

        auto g_label = new GuiLabel(g_row, "", tr("tweak-color-green", "G:"), 20.0f);
        g_label->setSize(30.0f, 30.0f);

        g_slider = new GuiSliderTweak(g_row, "", 0.0f, 1.0f, 0.0f,
            [this](float value)
            {
                if (callback && update_func)
                {
                    auto color = update_func();
                    color.g = value;
                    callback(color);
                }
            }
        );
        g_slider->setSize(GuiElement::GuiSizeMax, 30.0f);

        // Blue slider
        auto b_row = new GuiElement(this, "");
        b_row
            ->setSize(GuiElement::GuiSizeMax, 30.0f)
            ->setAttribute("layout", "horizontal");

        auto b_label = new GuiLabel(b_row, "", tr("tweak-color-blue", "B:"), 20.0f);
        b_label->setSize(30.0f, 30.0f);

        b_slider = new GuiSliderTweak(b_row, "", 0.0f, 1.0f, 0.0f,
            [this](float value)
            {
                if (callback && update_func)
                {
                    auto color = update_func();
                    color.b = value;
                    callback(color);
                }
            }
        );
        b_slider->setSize(GuiElement::GuiSizeMax, 30.0f);

        // Preview row
        auto preview_row = new GuiElement(this, "");
        preview_row
            ->setSize(GuiElement::GuiSizeMax, 30.0f)
            ->setAttribute("layout", "horizontal");
    }

    virtual void onDraw(sp::RenderTarget& target) override
    {
        glm::vec3 color{1.0f, 1.0f, 1.0f};

        if (update_func)
        {
            color = update_func();
            r_slider->setValue(color.r);
            g_slider->setValue(color.g);
            b_slider->setValue(color.b);
        }

        GuiElement::onDraw(target);

        // Draw color preview in the bottom row
        target.fillRect(
            sp::Rect(rect.position.x, rect.position.y + 90.0f, rect.size.x, 30.0f),
            glm::u8vec4(
                static_cast<uint8_t>(color.r * 255.0f),
                static_cast<uint8_t>(color.g * 255.0f),
                static_cast<uint8_t>(color.b * 255.0f),
                255
            )
        );
    }

    std::function<glm::vec3()> update_func;
    std::function<void(glm::vec3)> callback;
    GuiSliderTweak* r_slider;
    GuiSliderTweak* g_slider;
    GuiSliderTweak* b_slider;
};

// GM tweak for editing multiline text
class GuiMultilineTextTweak : public GuiScrollText
{
public:
    GuiMultilineTextTweak(GuiContainer* owner, int lines = 5)
    : GuiScrollText(owner, "", "")
    {
        setSize(GuiElement::GuiSizeMax, lines * 30.0f);
        setTextSize(18.0f);
    }

    virtual void onDraw(sp::RenderTarget& target) override
    {
        if (update_func) setText(update_func());
        GuiScrollText::onDraw(target);
    }

    std::function<string()> update_func;
};

// GM tweak for selecting from faction list.
// (Entity selector filtered to Database entities)
// TODO: Redundant if GuiEntityPicker gets better filtering options
class GuiFactionSelectorTweak : public GuiSelector
{
public:
    GuiFactionSelectorTweak(GuiContainer* owner, string id, GuiSelector::func_t callback)
    : GuiSelector(owner, id, callback)
    {
        setSize(GuiElement::GuiSizeMax, 30.0f);
        setTextSize(20.0f);
        addEntry(tr("tweak-faction", "(None)"), "");
    }

    virtual void onDraw(sp::RenderTarget& target) override
    {
        updateFactionList();

        if (update_func)
        {
            if (auto faction_entity = update_func())
            {
                // Find faction in list
                string search_key = faction_entity.toString();
                for (int i = 0; i < entryCount(); i++)
                {
                    if (getEntryValue(i) == search_key)
                    {
                        if (getSelectionIndex() != i) setSelectionIndex(i);
                        break;
                    }
                }
            }
            else setSelectionIndex(0);
        }

        GuiSelector::onDraw(target);
    }

    std::function<sp::ecs::Entity()> update_func;

private:
    float last_update_time = 0.0f;

    void updateFactionList()
    {
        // Update entity list no more than once per second.
        if (engine->getElapsedTime() - last_update_time < 1.0f) return;
        last_update_time = engine->getElapsedTime();

        int current_selection = getSelectionIndex();
        string current_value = current_selection >= 0 ? getEntryValue(current_selection) : "";

        // Clear all entries except "(None)"
        while (entryCount() > 1) removeEntry(entryCount() - 1);

        // Add all factions
        for (auto [entity, faction_info] : sp::ecs::Query<FactionInfo>())
            addEntry(faction_info.name, entity.toString());

        // Restore selection if faction still exists
        if (!current_value.empty())
        {
            for (int i = 0; i < entryCount(); i++)
            {
                if (getEntryValue(i) == current_value)
                {
                    setSelectionIndex(i);
                    return;
                }
            }
        }

        // Default to none
        setSelectionIndex(0);
    }
};

// GM tweak for editing faction relationships
class GuiFactionRelationListTweak : public GuiElement
{
public:
    GuiFactionRelationListTweak(GuiContainer* owner) : GuiElement(owner, "")
    {
        setSize(GuiElement::GuiSizeMax, 30.0f);
        setAttribute("layout", "vertical");
    }

    virtual void onUpdate() override
    {
        auto subject = faction_getter ? faction_getter() : sp::ecs::Entity();
        auto entries = getOtherFactions(subject);

        // Update list only if cache is stale
        bool rebuild = subject != cached_subject || entries.size() != rows.size();
        for (size_t i = 0; !rebuild && i < entries.size(); i++)
        {
            if (rows[i].faction != entries[i].faction || rows[i].name != entries[i].name)
                rebuild = true;
        }
        if (!rebuild) return;

        cached_subject = subject;
        for (auto& row : rows) row.container->destroy();
        rows.clear();

        // Populate relationships between entries
        for (const auto& entry : entries)
        {
            auto row = new GuiElement(this, "");
            row
                ->setSize(GuiElement::GuiSizeMax, 30.0f)
                ->setAttribute("layout", "horizontal");

            (new GuiLabel(row, "", entry.name, 20.0f))
                ->setAlignment(sp::Alignment::CenterRight)
                ->setSize(GuiElement::GuiSizeMax, GuiElement::GuiSizeMax);

            auto selector = new GuiSelectorTweak(row, "FACTION_RELATION",
                [this, other = entry.faction](int index, string value)
                {
                    if (index < 0 || index > static_cast<int>(FactionRelation::Enemy))
                        return;

                    auto subject = faction_getter ? faction_getter() : sp::ecs::Entity();
                    if (!subject) return;

                    auto relation = static_cast<FactionRelation>(index);
                    if (auto info = subject.getComponent<FactionInfo>())
                        info->setRelation(other, relation);

                    auto other_faction = other;
                    if (auto other_info = other_faction.getComponent<FactionInfo>())
                        other_info->setRelation(subject, relation);
                }
            );

            for (int relation = static_cast<int>(FactionRelation::Friendly); relation <= static_cast<int>(FactionRelation::Enemy); relation++)
                selector->addEntry(factionRelationToString(static_cast<FactionRelation>(relation)), string(relation));

            selector->update_func = [this, other = entry.faction]() -> int
            {
                auto subject = faction_getter ? faction_getter() : sp::ecs::Entity();
                if (subject)
                {
                    if (auto info = subject.getComponent<FactionInfo>())
                        return static_cast<int>(info->getRelation(other));
                }

                return static_cast<int>(FactionRelation::Neutral);
            };
            selector->setSize(GuiElement::GuiSizeMax, GuiElement::GuiSizeMax);
            rows.push_back({entry.faction, entry.name, row});
        }

        // Resize to row count
        setSize(GuiElement::GuiSizeMax, std::max(30.0f, 30.0f * static_cast<float>(rows.size())));
    }

    std::function<sp::ecs::Entity()> faction_getter;

private:
    struct FactionEntry
    {
        sp::ecs::Entity faction;
        string name;
    };

    struct RelationRow
    {
        sp::ecs::Entity faction;
        string name;
        GuiElement* container;
    };

    static std::vector<FactionEntry> getOtherFactions(sp::ecs::Entity subject)
    {
        std::vector<FactionEntry> entries;

        for (auto [faction_entity, info] : sp::ecs::Query<FactionInfo>())
        {
            if (faction_entity == subject) continue;

            string display_name = getFactionDisplayName(info);
            if (display_name.empty()) display_name = tr("tweak-faction", "(unnamed)");

            entries.push_back({faction_entity, display_name});
        }

        // Alpha sort by faction name
        std::sort(entries.begin(), entries.end(),
            [](const FactionEntry& a, const FactionEntry& b)
            {
                return a.name.lower() < b.name.lower();
            }
        );

        return entries;
    }
    sp::ecs::Entity cached_subject;
    std::vector<RelationRow> rows;
};

// GM tweak for editing a CrewPositions bitmask
class GuiCrewPositionsTweak : public GuiElement
{
public:
    GuiCrewPositionsTweak(GuiContainer* owner) : GuiElement(owner, "")
    {
        setSize(GuiElement::GuiSizeMax, 30.0f * static_cast<float>(CrewPosition::MAX));
        setAttribute("layout", "vertical");

        for (int i = 0; i < static_cast<int>(CrewPosition::MAX); i++)
        {
            auto row = new GuiElement(this, "");
            row
                ->setSize(GuiElement::GuiSizeMax, 30.0f)
                ->setAttribute("layout", "horizontal");

            auto ui = new GuiToggleTweak(row, crewPositionToString(static_cast<CrewPosition>(i)),
                [this, i](bool value)
                {
                    if (!setter) return;
                    auto positions = getter ? getter() : CrewPositions{};
                    if (value) positions.add(static_cast<CrewPosition>(i));
                    else positions.remove(static_cast<CrewPosition>(i));
                    setter(positions);
                }
            );

            ui->update_func = [this, i]() -> bool
            {
                auto positions = getter ? getter() : CrewPositions{};
                return positions.has(static_cast<CrewPosition>(i));
            };
        }
    }

    std::function<CrewPositions()> getter;
    std::function<void(CrewPositions)> setter;
};

// GM tweak for displaying jump drive countdown
class GuiJumpCountdownDisplay : public GuiLabel
{
public:
    GuiJumpCountdownDisplay(GuiContainer* owner, sp::ecs::Entity& entity_ref)
    : GuiLabel(owner, "", " ---", 20.0f), entity(entity_ref)
    {
        setAlignment(sp::Alignment::CenterLeft);
        setSize(GuiElement::GuiSizeMax, 30.0f);
    }

    virtual void onDraw(sp::RenderTarget& target) override
    {
        auto v = entity.getComponent<JumpDrive>();
        if (v && v->delay > 0.0f) setText(" " + string(v->get_seconds_to_jump()));
        else setText(" ---");

        GuiLabel::onDraw(target);
    }

private:
    sp::ecs::Entity& entity;
};

// GM tweak for editing a set of strings (unordered_set<string>)
class GuiStringSetTweak : public GuiElement
{
public:
    GuiStringSetTweak(GuiContainer* owner) : GuiElement(owner, "")
    {
        setSize(GuiElement::GuiSizeMax, 150.0f);
        setAttribute("layout", "vertical");

        // List of current items
        item_list = new GuiListbox(this, "",
            [this](int index, string value)
            {
                selected_index = index;
            }
        );
        item_list
            ->setTextSize(18.0f)
            ->setButtonHeight(20.0f)
            ->setSize(GuiElement::GuiSizeMax, 90.0f);

        // Add new item controls
        auto add_row = new GuiElement(this, "");
        add_row
            ->setSize(GuiElement::GuiSizeMax, 30.0f)
            ->setAttribute("layout", "horizontal");

        new_item_entry = new GuiTextEntry(add_row, "", "");
        new_item_entry
            ->setTextSize(18.0f)
            ->setSize(GuiElement::GuiSizeMax, 30.0f);

        auto add_button = new GuiButton(add_row, "", tr("tweak-button", "Add"),
            [this]()
            {
                string new_item = new_item_entry->getText();
                if (!new_item.empty() && on_add)
                {
                    on_add(new_item);
                    new_item_entry->setText("");
                }
            }
        );
        add_button
            ->setTextSize(18.0f)
            ->setSize(60.0f, 30.0f);

        auto del_button = new GuiButton(add_row, "", tr("tweak-button", "Delete"),
            [this]()
            {
                if (selected_index >= 0 && selected_index < item_list->entryCount() && on_remove)
                {
                    string item = item_list->getEntryValue(selected_index);
                    on_remove(item);
                    selected_index = -1;
                }
            }
        );
        del_button
            ->setTextSize(18.0f)
            ->setSize(60.0f, 30.0f);
    }

    virtual void onDraw(sp::RenderTarget& target) override
    {
        // Rebuild list if set changed
        if (update_func)
        {
            auto current_set = update_func();

            if (current_set.size() != static_cast<size_t>(item_list->entryCount()))
            {
                item_list->setOptions({});
                for(const auto& item : current_set)
                    item_list->addEntry(item, item);
            }
        }

        GuiElement::onDraw(target);
    }

    std::function<std::unordered_set<string>()> update_func;
    std::function<void(const string&)> on_add;
    std::function<void(const string&)> on_remove;

private:
    GuiListbox* item_list;
    GuiTextEntry* new_item_entry;
    int selected_index = -1;
};

// GM tweak for editing a string map (unordered_map<string, string>)
class GuiStringMapTweak : public GuiElement
{
public:
    GuiStringMapTweak(GuiContainer* owner) : GuiElement(owner, "")
    {
        setSize(GuiElement::GuiSizeMax, 180.0f);
        setAttribute("layout", "vertical");

        // List of current key-value pairs
        item_list = new GuiListbox(this, "",
            [this](int index, string value)
            {
                selected_index = index;
            }
        );
        item_list
            ->setTextSize(18.0f)
            ->setButtonHeight(20.0f)
            ->setSize(GuiElement::GuiSizeMax, 90.0f);

        // Add new item controls
        auto add_row = new GuiElement(this, "");
        add_row
            ->setSize(GuiElement::GuiSizeMax, 30.0f)
            ->setAttribute("layout", "horizontal");

        key_entry = new GuiTextEntry(add_row, "", "");
        key_entry
            ->setTextSize(18.0f)
            ->setSize(GuiElement::GuiSizeMax, 30.0f);

        value_entry = new GuiTextEntry(add_row, "", "");
        value_entry
            ->setTextSize(18.0f)
            ->setSize(GuiElement::GuiSizeMax, 30.0f);

        auto add_button = new GuiButton(add_row, "", tr("tweak-button", "Add"),
            [this]()
            {
                string key = key_entry->getText();
                string value = value_entry->getText();

                if (!key.empty() && on_add)
                {
                    on_add(key, value);
                    key_entry->setText("");
                    value_entry->setText("");
                }
            }
        );
        add_button
            ->setTextSize(18.0f)
            ->setSize(60.0f, 30.0f);

        auto del_button = new GuiButton(add_row, "", tr("tweak-button", "Delete"),
            [this]()
            {
                if (selected_index >= 0 && selected_index < item_list->entryCount() && on_remove)
                {
                    string key = item_list->getEntryValue(selected_index);
                    on_remove(key);
                    selected_index = -1;
                }
            }
        );
        del_button
            ->setTextSize(18.0f)
            ->setSize(60.0f, 30.0f);
    }

    virtual void onDraw(sp::RenderTarget& target) override
    {
        // Rebuild list if map changed
        if (update_func)
        {
            auto current_map = update_func();

            if (current_map.size() != static_cast<size_t>(item_list->entryCount()))
            {
                item_list->setOptions({});
                for (const auto& [key, value] : current_map)
                    item_list->addEntry(key + " = " + value, key);
            }
        }

        GuiElement::onDraw(target);
    }

    std::function<std::unordered_map<string, string>()> update_func;
    std::function<void(const string&, const string&)> on_add;
    std::function<void(const string&)> on_remove;

private:
    GuiListbox* item_list;
    GuiTextEntry* key_entry;
    GuiTextEntry* value_entry;
    int selected_index = -1;
};

// GM tweak for editing lists of 2D points (std::vector<glm::vec2>), i.e. zones
class GuiVec2VectorTweak : public GuiElement
{
public:
    GuiVec2VectorTweak(GuiContainer* owner) : GuiElement(owner, "")
    {
        setSize(GuiElement::GuiSizeMax, 150.0f);
        setAttribute("layout", "vertical");

        // List of current points
        item_list = new GuiListbox(this, "",
            [this](int index, string value)
            {
                selected_index = index;
            }
        );
        item_list
            ->setTextSize(18.0f)
            ->setButtonHeight(20.0f)
            ->setSize(GuiElement::GuiSizeMax, 90.0f);

        // Add new point controls
        auto add_row = new GuiElement(this, "");
        add_row
            ->setSize(GuiElement::GuiSizeMax, 30.0f)
            ->setAttribute("layout", "horizontal");

        auto x_label = new GuiLabel(add_row, "", "X:", 16.0f);
        x_label->setSize(20.0f, 30.0f);

        x_entry = new GuiTextEntry(add_row, "", "");
        x_entry
            ->setTextSize(18.0f)
            ->setSize(GuiElement::GuiSizeMax, 30.0f);

        auto y_label = new GuiLabel(add_row, "", "Y:", 16.0f);
        y_label->setSize(20.0f, 30.0f);

        y_entry = new GuiTextEntry(add_row, "", "");
        y_entry
            ->setTextSize(18.0f)
            ->setSize(GuiElement::GuiSizeMax, 30.0f);

        auto add_button = new GuiButton(add_row, "", tr("tweak-button", "Add"),
            [this]()
            {
                string x_str = x_entry->getText();
                string y_str = y_entry->getText();

                // Add only if both points are populated
                if (!x_str.empty() && !y_str.empty() && on_add)
                {
                    glm::vec2 point(x_str.toFloat(), y_str.toFloat());
                    on_add(point);
                    x_entry->setText("");
                    y_entry->setText("");
                }
            }
        );
        add_button
            ->setTextSize(18.0f)
            ->setSize(60.0f, 30.0f);

        auto del_button = new GuiButton(add_row, "", tr("tweak-button", "Delete"),
            [this]()
            {
                if (selected_index >= 0 && selected_index < item_list->entryCount() && on_remove)
                {
                    on_remove(selected_index);
                    selected_index = -1;
                }
            }
        );
        del_button
            ->setTextSize(18.0f)
            ->setSize(60.0f, 30.0f);
    }

    virtual void onDraw(sp::RenderTarget& target) override
    {
        // Rebuild list if vector size changed
        if (update_func)
        {
            auto current_vector = update_func();

            if (current_vector.size() != static_cast<size_t>(item_list->entryCount()))
            {
                item_list->setOptions({});

                for (size_t i = 0; i < current_vector.size(); i++)
                {
                    const auto& point = current_vector[i];
                    string display = string(static_cast<int>(i)) + ": (" + string(point.x, 1) + ", " + string(point.y, 1) + ")";
                    item_list->addEntry(display, string(static_cast<int>(i)));
                }
            }
        }

        GuiElement::onDraw(target);
    }

    std::function<std::vector<glm::vec2>()> update_func;
    std::function<void(const glm::vec2&)> on_add;
    std::function<void(int)> on_remove;  // Remove by index
    std::function<void()> on_change;     // Called after any modification

private:
    GuiListbox* item_list;
    GuiTextEntry* x_entry;
    GuiTextEntry* y_entry;
    int selected_index = -1;
};

// GM tweak for editing lists of science DB key/values (std::vector<Database::KeyValue>)
class GuiDatabaseKeyValueTweak : public GuiElement
{
public:
    GuiDatabaseKeyValueTweak(GuiContainer* owner) : GuiElement(owner, "")
    {
        setSize(GuiElement::GuiSizeMax, 180.0f);
        setAttribute("layout", "vertical");

        // List of current key-value pairs
        item_list = new GuiListbox(this, "",
            [this](int index, string value)
            {
                selected_index = index;
            }
        );
        item_list
            ->setTextSize(18.0f)
            ->setButtonHeight(20.0f)
            ->setSize(GuiElement::GuiSizeMax, 120.0f);

        // Add new key-value controls
        auto add_row = new GuiElement(this, "");
        add_row
            ->setSize(GuiElement::GuiSizeMax, 30.0f)
            ->setAttribute("layout", "horizontal");

        key_entry = new GuiTextEntry(add_row, "", "");
        key_entry
            ->setTextSize(18.0f)
            ->setSize(GuiElement::GuiSizeMax, 30.0f);

        value_entry = new GuiTextEntry(add_row, "", "");
        value_entry
            ->setTextSize(18.0f)
            ->setSize(GuiElement::GuiSizeMax, 30.0f);

        auto add_button = new GuiButton(add_row, "", tr("tweak-button", "Add"),
            [this]()
            {
                string key = key_entry->getText();
                string value = value_entry->getText();

                // Add k/v only if the key is populated
                if (!key.empty() && on_add)
                {
                    on_add(key, value);
                    key_entry->setText("");
                    value_entry->setText("");
                }
            }
        );
        add_button
            ->setTextSize(18.0f)
            ->setSize(60.0f, 30.0f);

        auto del_button = new GuiButton(add_row, "", tr("tweak-button", "Delete"),
            [this]()
            {
                if (selected_index >= 0 && selected_index < item_list->entryCount() && on_remove)
                {
                    on_remove(selected_index);
                    selected_index = -1;
                }
            }
        );
        del_button
            ->setTextSize(18.0f)
            ->setSize(60.0f, 30.0f);
    }

    virtual void onDraw(sp::RenderTarget& target) override
    {
        // Rebuild list if vector size changed
        if (update_func)
        {
            auto current_vector = update_func();

            if (current_vector.size() != static_cast<size_t>(item_list->entryCount()))
            {
                item_list->setOptions({});
                for (size_t i = 0; i < current_vector.size(); i++)
                {
                    const auto& kv = current_vector[i];
                    string display = kv.key + " = " + kv.value;
                    item_list->addEntry(display, string(static_cast<int>(i)));
                }
            }
        }

        GuiElement::onDraw(target);
    }

    std::function<std::vector<Database::KeyValue>()> update_func;
    std::function<void(const string&, const string&)> on_add;
    std::function<void(int)> on_remove;  // Remove by index

private:
    GuiListbox* item_list;
    GuiTextEntry* key_entry;
    GuiTextEntry* value_entry;
    int selected_index = -1;
};

// GM tweak for editing ship rooms (std::vector<InternalRooms::Room>)
// Includes X/Y/W/H editing fields for rects
// TODO: Any more visual way of doing this would be way, way better
class GuiRoomVectorTweak : public GuiElement
{
public:
    GuiRoomVectorTweak(GuiContainer* owner) : GuiElement(owner, "")
    {
        setSize(GuiElement::GuiSizeMax, 150.0f);
        setAttribute("layout", "vertical");

        item_list = new GuiListbox(this, "",
            [this](int index, string value)
            {
                selected_index = index;
            }
        );
        item_list
            ->setTextSize(18.0f)
            ->setButtonHeight(20.0f)
            ->setSize(GuiElement::GuiSizeMax, 90.0f);

        auto pos_size_row = new GuiElement(this, "");
        pos_size_row
            ->setSize(GuiElement::GuiSizeMax, 30.0f)
            ->setAttribute("layout", "horizontal");

        auto px_label = new GuiLabel(pos_size_row, "", "X:", 16.0f);
        px_label->setSize(20.0f, 30.0f);
        pos_x_entry = new GuiTextEntry(pos_size_row, "", "");
        pos_x_entry
            ->setTextSize(18.0f)
            ->setSize(GuiElement::GuiSizeMax, 30.0f);

        auto py_label = new GuiLabel(pos_size_row, "", "Y:", 16.0f);
        py_label->setSize(20.0f, 30.0f);

        pos_y_entry = new GuiTextEntry(pos_size_row, "", "");
        pos_y_entry
            ->setTextSize(18.0f)
            ->setSize(GuiElement::GuiSizeMax, 30.0f);

        auto sw_label = new GuiLabel(pos_size_row, "", "W:", 16.0f);
        sw_label->setSize(20.0f, 30.0f);

        size_x_entry = new GuiTextEntry(pos_size_row, "", "");
        size_x_entry
            ->setTextSize(18.0f)
            ->setSize(GuiElement::GuiSizeMax, 30.0f);

        auto sh_label = new GuiLabel(pos_size_row, "", "H:", 16.0f);
        sh_label->setSize(20.0f, 30.0f);

        size_y_entry = new GuiTextEntry(pos_size_row, "", "");
        size_y_entry
            ->setTextSize(18.0f)
            ->setSize(GuiElement::GuiSizeMax, 30.0f);

        auto sys_row = new GuiElement(this, "");
        sys_row
            ->setSize(GuiElement::GuiSizeMax, 30.0f)
            ->setAttribute("layout", "horizontal");

        system_selector = new GuiSelector(sys_row, "ROOM_SYSTEM_SEL", nullptr);
        system_selector->addEntry(tr("tweak-room", "None"), "-1");

        for (int i = 0; i < ShipSystem::COUNT; i++)
            system_selector->addEntry(getLocaleSystemName(static_cast<ShipSystem::Type>(i)), string(i));

        system_selector
            ->setTextSize(18.0f)
            ->setSelectionIndex(0)
            ->setSize(GuiElement::GuiSizeMax, 30.0f);

        auto add_button = new GuiButton(sys_row, "", tr("tweak-button", "Add"),
            [this]()
            {
                if (on_add)
                {
                    InternalRooms::Room room;
                    room.position = glm::ivec2(pos_x_entry->getText().toInt(), pos_y_entry->getText().toInt());
                    room.size = glm::ivec2(size_x_entry->getText().toInt(), size_y_entry->getText().toInt());
                    room.system = static_cast<ShipSystem::Type>(system_selector->getSelectionIndex() - 1);
                    on_add(room);
                }
            }
        );
        add_button
            ->setTextSize(18.0f)
            ->setSize(60.0f, 30.0f);

        auto del_button = new GuiButton(sys_row, "", tr("tweak-button", "Delete"),
            [this]()
            {
                if (selected_index >= 0 && selected_index < item_list->entryCount() && on_remove)
                {
                    on_remove(selected_index);
                    selected_index = -1;
                }
            }
        );
        del_button
            ->setTextSize(18.0f)
            ->setSize(60.0f, 30.0f);
    }

    virtual void onDraw(sp::RenderTarget& target) override
    {
        // Update if rooms are added/removed
        if (update_func)
        {
            auto current_vector = update_func();
            if (current_vector.size() != static_cast<size_t>(item_list->entryCount()))
            {
                item_list->setOptions({});
                for (size_t i = 0; i < current_vector.size(); i++)
                {
                    const auto& room = current_vector[i];
                    const string display = tr("tweak-room", "({position_x},{position_y} {size_w}x{size_h}) {system_name}").format({
                        {"position_x", string(room.position.x)},
                        {"position_y", string(room.position.y)},
                        {"size_w", string(room.size.x)},
                        {"size_h", string(room.size.y)},
                        {"system_name", room.system == ShipSystem::Type::None ? "-" : getLocaleSystemName(room.system)}
                    });
                    item_list->addEntry(display, string(static_cast<int>(i)));
                }
            }
        }

        GuiElement::onDraw(target);
    }

    std::function<std::vector<InternalRooms::Room>()> update_func;
    std::function<void(const InternalRooms::Room&)> on_add;
    std::function<void(int)> on_remove;

private:
    GuiListbox* item_list;
    GuiTextEntry* pos_x_entry;
    GuiTextEntry* pos_y_entry;
    GuiTextEntry* size_x_entry;
    GuiTextEntry* size_y_entry;
    GuiSelector* system_selector;
    int selected_index = -1;
};

// GM tweak for editing internal room door positions and facings (std::vector<InternalRooms::Door>)
// TODO: Any more visual way of doing this would be way, way better
class GuiDoorVectorTweak : public GuiElement
{
public:
    GuiDoorVectorTweak(GuiContainer* owner) : GuiElement(owner, "")
    {
        setSize(GuiElement::GuiSizeMax, 120.0f);
        setAttribute("layout", "vertical");

        item_list = new GuiListbox(this, "",
            [this](int index, string value)
            {
                selected_index = index;
            }
        );
        item_list
            ->setTextSize(18.0f)
            ->setButtonHeight(20.0f)
            ->setSize(GuiElement::GuiSizeMax, 90.0f);

        auto input_row = new GuiElement(this, "");
        input_row
            ->setSize(GuiElement::GuiSizeMax, 30.0f)
            ->setAttribute("layout", "horizontal");

        auto dx_label = new GuiLabel(input_row, "", "X:", 16);
        dx_label->setSize(20.0f, 30.0f);

        pos_x_entry = new GuiTextEntry(input_row, "", "");
        pos_x_entry
            ->setTextSize(18.0f)
            ->setSize(GuiElement::GuiSizeMax, 30.0f);
        auto dy_label = new GuiLabel(input_row, "", "Y:", 16);
        dy_label->setSize(20.0f, 30.0f);

        pos_y_entry = new GuiTextEntry(input_row, "", "");
        pos_y_entry
            ->setTextSize(18.0f)
            ->setSize(GuiElement::GuiSizeMax, 30.0f);

        horizontal_toggle = new GuiToggleButton(input_row, "DOOR_HORIZ", tr("tweak-door", "Horizontal"), nullptr);
        horizontal_toggle
            ->setTextSize(18.0f)
            ->setSize(80.0f, 30.0f);

        auto add_button = new GuiButton(input_row, "", tr("tweak-button", "Add"),
            [this]()
            {
                if (on_add)
                {
                    InternalRooms::Door door;
                    door.position = glm::ivec2(pos_x_entry->getText().toInt(), pos_y_entry->getText().toInt());
                    door.horizontal = horizontal_toggle->getValue();
                    on_add(door);
                }
            }
        );
        add_button
            ->setTextSize(18.0f)
            ->setSize(60.0f, 30.0f);

        auto del_button = new GuiButton(input_row, "", tr("tweak-button", "Delete"),
            [this]()
            {
                if (selected_index >= 0 && selected_index < item_list->entryCount() && on_remove)
                {
                    on_remove(selected_index);
                    selected_index = -1;
                }
            }
        );
        del_button
            ->setTextSize(18.0f)
            ->setSize(60.0f, 30.0f);
    }

    virtual void onDraw(sp::RenderTarget& target) override
    {
        // Update when a door is added/removed
        if (update_func)
        {
            auto current_vector = update_func();
            if (current_vector.size() != static_cast<size_t>(item_list->entryCount()))
            {
                item_list->setOptions({});
                for (size_t i = 0; i < current_vector.size(); i++)
                {
                    const auto& door = current_vector[i];
                    const string display = tr("tweak-door", "({position_x},{position_y}) {orientation}").format({
                        {"position_x", string(door.position.x)},
                        {"position_y", string(door.position.y)},
                        {"orientation", door.horizontal ? tr("tweak-door", "Horizontal") : tr("tweak-door", "Vertical")}
                    });
                    item_list->addEntry(display, string(int(i)));
                }
            }
        }

        GuiElement::onDraw(target);
    }

    std::function<std::vector<InternalRooms::Door>()> update_func;
    std::function<void(const InternalRooms::Door&)> on_add;
    std::function<void(int)> on_remove;

private:
    GuiListbox* item_list;
    GuiTextEntry* pos_x_entry;
    GuiTextEntry* pos_y_entry;
    GuiToggleButton* horizontal_toggle;
    int selected_index = -1;
};

#define ADD_PAGE(LABEL, COMPONENT) \
    new_page = new GuiTweakPage(content); \
    new_page->has_component = [](sp::ecs::Entity e) { return e.hasComponent<COMPONENT>(); }; \
    new_page->add_component = [page_ptr = new_page](sp::ecs::Entity e) { \
        e.addComponent<COMPONENT>(); \
        for (auto& fn : page_ptr->apply_functions) fn(); \
    }; \
    new_page->remove_component = [](sp::ecs::Entity e) { e.removeComponent<COMPONENT>(); }; \
    pages.push_back(new_page); \
    list->addEntry(LABEL, "");
#define ADD_LABEL(LABEL) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row \
            ->setSize(GuiElement::GuiSizeMax, 30.0f) \
            ->setAttribute("layout", "horizontal"); \
        auto label = new GuiLabel(row, "", LABEL, 20.0f); \
        label \
            ->addBackground() \
            ->setAlignment(sp::Alignment::Center) \
            ->setSize(GuiElement::GuiSizeMax, 30.0f); \
    } while(0)
#define ADD_TEXT_TWEAK(LABEL, COMPONENT, VALUE) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row \
            ->setSize(GuiElement::GuiSizeMax, 30.0f) \
            ->setAttribute("layout", "horizontal"); \
        auto label = new GuiLabel(row, "", LABEL, 20.0f); \
        label \
            ->setAlignment(sp::Alignment::CenterRight) \
            ->setSize(GuiElement::GuiSizeMax, 30.0f); \
        auto ui = new GuiTextTweak(row); \
        ui->update_func = [this, ui]() -> string { auto v = entity.getComponent<COMPONENT>(); if (v) return v->VALUE; return ui->getText(); }; \
        ui->callback([this](string text) { auto v = entity.getComponent<COMPONENT>(); if (v) v->VALUE = text; }); \
        new_page->apply_functions.push_back([this, ui]() { \
            string text = ui->getText(); \
            if (!text.empty()) { auto v = entity.getComponent<COMPONENT>(); if (v) v->VALUE = text; } \
        }); \
    } while(0)
#define ADD_NUM_TEXT_TWEAK(LABEL, COMPONENT, VALUE) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row \
            ->setSize(GuiElement::GuiSizeMax, 30.0f) \
            ->setAttribute("layout", "horizontal"); \
        auto label = new GuiLabel(row, "", LABEL, 20.0f); \
        label \
            ->setAlignment(sp::Alignment::CenterRight) \
            ->setSize(GuiElement::GuiSizeMax, 30.0f); \
        auto ui = new GuiTextTweak(row); \
        ui->update_func = [this, ui]() -> string { auto v = entity.getComponent<COMPONENT>(); if (v) return string(v->VALUE, 3); return ui->getText(); }; \
        ui->callback([this](string text) { auto v = entity.getComponent<COMPONENT>(); if (v) v->VALUE = text.toFloat(); }); \
        new_page->apply_functions.push_back([this, ui]() { \
            string text = ui->getText(); \
            if (!text.empty()) { auto v = entity.getComponent<COMPONENT>(); if (v) v->VALUE = text.toFloat(); } \
        }); \
    } while(0)
#define ADD_NUM_TEXT_TWEAK_GS(LABEL, COMPONENT, GETTER, SETTER) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row \
            ->setSize(GuiElement::GuiSizeMax, 30.0f) \
            ->setAttribute("layout", "horizontal"); \
        auto label = new GuiLabel(row, "", LABEL, 20.0f); \
        label \
            ->setAlignment(sp::Alignment::CenterRight) \
            ->setSize(GuiElement::GuiSizeMax, 30.0f); \
        auto ui = new GuiTextTweak(row); \
        ui->update_func = [this, ui]() -> string { auto v = entity.getComponent<COMPONENT>(); if (v) return string(v->GETTER(), 3); return ui->getText(); }; \
        ui->callback([this](string text) { auto v = entity.getComponent<COMPONENT>(); if (v) v->SETTER(text.toFloat()); }); \
        new_page->apply_functions.push_back([this, ui]() { \
            string text = ui->getText(); \
            if (!text.empty()) { if (auto v = entity.getComponent<COMPONENT>()) v->SETTER(text.toFloat()); } \
        }); \
    } while(0)
#define ADD_INT_TEXT_TWEAK(LABEL, COMPONENT, VALUE) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row \
            ->setSize(GuiElement::GuiSizeMax, 30.0f) \
            ->setAttribute("layout", "horizontal"); \
        auto label = new GuiLabel(row, "", LABEL, 20.0f); \
        label \
            ->setAlignment(sp::Alignment::CenterRight) \
            ->setSize(GuiElement::GuiSizeMax, 30.0f); \
        auto ui = new GuiTextTweak(row); \
        ui->update_func = [this, ui]() -> string { auto v = entity.getComponent<COMPONENT>(); if (v) return string(v->VALUE); return ui->getText(); }; \
        ui->callback([this](string text) { auto v = entity.getComponent<COMPONENT>(); if (v) v->VALUE = text.toInt(); }); \
        new_page->apply_functions.push_back([this, ui]() { \
            string text = ui->getText(); \
            if (!text.empty()) { if (auto v = entity.getComponent<COMPONENT>()) v->VALUE = text.toInt(); } \
        }); \
    } while(0)
#define ADD_MULTILINE_TEXT_TWEAK(LABEL, COMPONENT, VALUE) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row \
            ->setSize(GuiElement::GuiSizeMax, 120.0f) \
            ->setAttribute("layout", "horizontal"); \
        auto label = new GuiLabel(row, "", LABEL, 20.0f); \
        label \
            ->setAlignment(sp::Alignment::CenterRight) \
            ->setSize(GuiElement::GuiSizeMax, 30.0f); \
        auto ui = new GuiTextTweak(row); \
        ui \
            ->setMultiline() \
            ->setSize(GuiElement::GuiSizeMax, GuiElement::GuiSizeMax); \
        ui->update_func = [this, ui]() -> string { auto v = entity.getComponent<COMPONENT>(); if (v) return v->VALUE; return ui->getText(); }; \
        ui->callback([this](string text) { auto v = entity.getComponent<COMPONENT>(); if (v) v->VALUE = text; }); \
        new_page->apply_functions.push_back([this, ui]() { \
            string text = ui->getText(); \
            if (!text.empty()) { if (auto v = entity.getComponent<COMPONENT>()) v->VALUE = text; } \
        }); \
    } while(0)
#define ADD_VEC3_TWEAK(LABEL, COMPONENT, VALUE) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row \
            ->setSize(GuiElement::GuiSizeMax, 30.0f) \
            ->setAttribute("layout", "horizontal"); \
        auto label = new GuiLabel(row, "", LABEL, 20.0f); \
        label \
            ->setAlignment(sp::Alignment::CenterRight) \
            ->setSize(GuiElement::GuiSizeMax, 30.0f); \
        auto ui = new GuiVec3Tweak(row); \
        ui->update_func = [this, ui]() -> glm::vec3 { auto v = entity.getComponent<COMPONENT>(); if (v) return v->VALUE; return glm::vec3(ui->x_input->getText().toFloat(), ui->y_input->getText().toFloat(), ui->z_input->getText().toFloat()); }; \
        ui->callback = [this](glm::vec3 val) { auto v = entity.getComponent<COMPONENT>(); if (v) v->VALUE = val; }; \
        new_page->apply_functions.push_back([this, ui]() { \
            if (auto v = entity.getComponent<COMPONENT>()) { \
                string x_text = ui->x_input->getText(); \
                string y_text = ui->y_input->getText(); \
                string z_text = ui->z_input->getText(); \
                if (!x_text.empty()) v->VALUE.x = x_text.toFloat(); \
                if (!y_text.empty()) v->VALUE.y = y_text.toFloat(); \
                if (!z_text.empty()) v->VALUE.z = z_text.toFloat(); \
            } \
        }); \
    } while(0)
#define ADD_VECTOR_VEC3_TWEAK(LABEL, COMPONENT, VECTOR, VALUE) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row \
            ->setSize(GuiElement::GuiSizeMax, 30.0f) \
            ->setAttribute("layout", "horizontal"); \
        auto label = new GuiLabel(row, "", LABEL, 20.0f); \
        label \
            ->setAlignment(sp::Alignment::CenterRight) \
            ->setSize(GuiElement::GuiSizeMax, 30.0f); \
        auto ui = new GuiVec3Tweak(row); \
        ui->update_func = [this, vector_selector, ui]() -> glm::vec3 { auto v = entity.getComponent<COMPONENT>(); \
            if (v && vector_selector->getSelectionIndex() >= 0 && vector_selector->getSelectionIndex() < int(v->VECTOR.size())) \
                return v->VECTOR[vector_selector->getSelectionIndex()].VALUE; \
            return glm::vec3(ui->x_input->getText().toFloat(), ui->y_input->getText().toFloat(), ui->z_input->getText().toFloat()); \
        }; \
        ui->callback = [this, vector_selector](glm::vec3 val) { auto v = entity.getComponent<COMPONENT>(); \
            if (v && vector_selector->getSelectionIndex() >= 0 && vector_selector->getSelectionIndex() < int(v->VECTOR.size())) \
                v->VECTOR[vector_selector->getSelectionIndex()].VALUE = val; \
        }; \
    } while(0)
#define ADD_VECTOR_TEXT_TWEAK(LABEL, COMPONENT, VECTOR, VALUE) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row \
            ->setSize(GuiElement::GuiSizeMax, 30.0f) \
            ->setAttribute("layout", "horizontal"); \
        auto label = new GuiLabel(row, "", LABEL, 20.0f); \
        label \
            ->setAlignment(sp::Alignment::CenterRight) \
            ->setSize(GuiElement::GuiSizeMax, 30.0f); \
        auto ui = new GuiTextTweak(row); \
        ui->update_func = [this, vector_selector, ui]() -> string { auto v = entity.getComponent<COMPONENT>(); \
            if (v && vector_selector->getSelectionIndex() >= 0 && vector_selector->getSelectionIndex() < int(v->VECTOR.size())) \
                return v->VECTOR[vector_selector->getSelectionIndex()].VALUE; \
            return ui->getText(); \
        }; \
        ui->callback([this, vector_selector, new_page](string text) { auto v = entity.getComponent<COMPONENT>(); \
            if (v && vector_selector->getSelectionIndex() >= 0 && vector_selector->getSelectionIndex() < int(v->VECTOR.size())) \
                v->VECTOR[vector_selector->getSelectionIndex()].VALUE = text; \
            if (new_page->mark_dirty) new_page->mark_dirty(); \
        }); \
    } while(0)
#define ADD_VECTOR_NUM_BAR_TWEAK(LABEL, COMPONENT, VECTOR, MIN_VALUE, MAX_MEMBER, VALUE) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row \
            ->setSize(GuiElement::GuiSizeMax, 30.0f) \
            ->setAttribute("layout", "horizontal"); \
        auto label = new GuiLabel(row, "", LABEL, 20.0f); \
        label \
            ->setAlignment(sp::Alignment::CenterRight) \
            ->setSize(GuiElement::GuiSizeMax, 30.0f); \
        auto ui = new GuiProgressbarTweak(row, MIN_VALUE, 0.0f); \
        ui->update_func = [this, vector_selector, ui]() -> float { auto v = entity.getComponent<COMPONENT>(); \
            if (v && vector_selector->getSelectionIndex() >= 0 && vector_selector->getSelectionIndex() < int(v->VECTOR.size())) { \
                const auto& entry = v->VECTOR[vector_selector->getSelectionIndex()]; \
                ui->setRange(MIN_VALUE, entry.MAX_MEMBER > 0.0f ? entry.MAX_MEMBER : 0.001f); \
                return entry.VALUE; \
            } \
            return 0.0f; \
        }; \
    } while(0)
#define ADD_NUM_BAR_TWEAK(LABEL, COMPONENT, MIN_VALUE, MAX_VALUE, VALUE) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row \
            ->setSize(GuiElement::GuiSizeMax, 30.0f) \
            ->setAttribute("layout", "horizontal"); \
        auto label = new GuiLabel(row, "", LABEL, 20.0f); \
        label \
            ->setAlignment(sp::Alignment::CenterRight) \
            ->setSize(GuiElement::GuiSizeMax, 30.0f); \
        auto ui = new GuiProgressbarTweak(row, MIN_VALUE, MAX_VALUE); \
        ui->update_func = [this]() -> float { auto v = entity.getComponent<COMPONENT>(); if (v) return v->VALUE; return 0.0f; }; \
    } while(0)
#define ADD_READONLY_LABEL_TWEAK(LABEL, COMPONENT, VALUE) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row \
            ->setSize(GuiElement::GuiSizeMax, 30.0f) \
            ->setAttribute("layout", "horizontal"); \
        auto label = new GuiLabel(row, "", LABEL, 20.0f); \
        label \
            ->setAlignment(sp::Alignment::CenterRight) \
            ->setSize(GuiElement::GuiSizeMax, 30.0f); \
        auto ui = new GuiReadOnlyLabel(row); \
        ui->update_func = [this]() -> string { auto v = entity.getComponent<COMPONENT>(); if (v) return string(v->VALUE, 3); return ""; }; \
    } while(0)
#define ADD_VECTOR_READONLY_INT_TWEAK(LABEL, COMPONENT, VECTOR, VALUE) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row \
            ->setSize(GuiElement::GuiSizeMax, 30.0f) \
            ->setAttribute("layout", "horizontal"); \
        auto label = new GuiLabel(row, "", LABEL, 20.0f); \
        label \
            ->setAlignment(sp::Alignment::CenterRight) \
            ->setSize(GuiElement::GuiSizeMax, 30.0f); \
        auto ui = new GuiReadOnlyLabel(row); \
        ui->update_func = [this, vector_selector]() -> string { auto v = entity.getComponent<COMPONENT>(); \
            if (v && vector_selector->getSelectionIndex() >= 0 && vector_selector->getSelectionIndex() < int(v->VECTOR.size())) \
                return string(static_cast<int>(v->VECTOR[vector_selector->getSelectionIndex()].VALUE)); \
            return ""; \
        }; \
    } while(0)
#define ADD_VECTOR_READONLY_LABEL_TWEAK(LABEL, COMPONENT, VECTOR, VALUE) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row \
            ->setSize(GuiElement::GuiSizeMax, 30.0f) \
            ->setAttribute("layout", "horizontal"); \
        auto label = new GuiLabel(row, "", LABEL, 20.0f); \
        label \
            ->setAlignment(sp::Alignment::CenterRight) \
            ->setSize(GuiElement::GuiSizeMax, 30.0f); \
        auto ui = new GuiReadOnlyLabel(row); \
        ui->update_func = [this, vector_selector]() -> string { auto v = entity.getComponent<COMPONENT>(); \
            if (v && vector_selector->getSelectionIndex() >= 0 && vector_selector->getSelectionIndex() < int(v->VECTOR.size())) \
                return string(v->VECTOR[vector_selector->getSelectionIndex()].VALUE, 3); \
            return ""; \
        }; \
    } while(0)
#define ADD_VECTOR_ENUM_TWEAK_FIXED(LABEL, COMPONENT, VECTOR, VALUE, MIN_VALUE, MAX_VALUE, STRING_CONVERT_FUNCTION) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row \
            ->setSize(GuiElement::GuiSizeMax, 30.0f) \
            ->setAttribute("layout", "horizontal"); \
        auto label = new GuiLabel(row, "", LABEL, 20.0f); \
        label \
            ->setAlignment(sp::Alignment::CenterRight) \
            ->setSize(GuiElement::GuiSizeMax, 30.0f); \
        auto ui = new GuiSelectorTweak(row, "", [this, vector_selector, new_page](int index, string value) { auto v = entity.getComponent<COMPONENT>(); \
            if (v && vector_selector->getSelectionIndex() >= 0 && vector_selector->getSelectionIndex() < int(v->VECTOR.size())) \
                v->VECTOR[vector_selector->getSelectionIndex()].VALUE = static_cast<decltype(v->VECTOR[0].VALUE)>(index + MIN_VALUE); \
            if (new_page->mark_dirty) new_page->mark_dirty(); \
        }); \
        for(int enum_value=MIN_VALUE; enum_value<=MAX_VALUE; enum_value++) \
            ui->addEntry(STRING_CONVERT_FUNCTION(static_cast<decltype(COMPONENT{}.VECTOR[0].VALUE)>(enum_value)), string(enum_value)); \
        ui->update_func = [this, vector_selector]() -> int { auto v = entity.getComponent<COMPONENT>(); \
            if (v && vector_selector->getSelectionIndex() >= 0 && vector_selector->getSelectionIndex() < int(v->VECTOR.size())) \
                return int(v->VECTOR[vector_selector->getSelectionIndex()].VALUE) - int(MIN_VALUE); \
            return 0; \
        }; \
    } while(0)
#define ADD_VECTOR_COLOR_TWEAK(LABEL, COMPONENT, VECTOR, VALUE) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row \
            ->setSize(GuiElement::GuiSizeMax, 150.0f) \
            ->setAttribute("layout", "horizontal"); \
        auto label = new GuiLabel(row, "", LABEL, 20.0f); \
        label \
            ->setAlignment(sp::Alignment::CenterRight) \
            ->setSize(GuiElement::GuiSizeMax, 150.0f); \
        auto ui = new GuiColorPicker(row); \
        ui->update_func = [this, vector_selector, ui]() -> glm::u8vec4 { auto v = entity.getComponent<COMPONENT>(); \
            if (v && vector_selector->getSelectionIndex() >= 0 && vector_selector->getSelectionIndex() < int(v->VECTOR.size())) \
                return v->VECTOR[vector_selector->getSelectionIndex()].VALUE; \
            return glm::u8vec4(static_cast<uint8_t>(ui->r_slider->getValue()), static_cast<uint8_t>(ui->g_slider->getValue()), static_cast<uint8_t>(ui->b_slider->getValue()), static_cast<uint8_t>(ui->a_slider->getValue())); \
        }; \
        ui->callback = [this, vector_selector](glm::u8vec4 val) { auto v = entity.getComponent<COMPONENT>(); \
            if (v && vector_selector->getSelectionIndex() >= 0 && vector_selector->getSelectionIndex() < int(v->VECTOR.size())) \
                v->VECTOR[vector_selector->getSelectionIndex()].VALUE = val; \
        }; \
    } while(0)
#define ADD_SHIP_SYSTEM_TWEAK_MEMBER(COMPONENT, SUBSYSTEM) \
      ADD_BOOL_TWEAK(tr("tweak-text", "System is hackable"), COMPONENT, SUBSYSTEM.can_be_hacked); \
      ADD_NUM_SLIDER_TWEAK(tr("tweak-text", "Hacked:"), COMPONENT, 0.0f, 1.0f, SUBSYSTEM.hacked_level); \
      ADD_VALUE_MAX_TWEAK(tr("tweak-text", "Health current/max:"), COMPONENT, SUBSYSTEM.health, SUBSYSTEM.health_max); \
      ADD_NUM_SLIDER_TWEAK(tr("tweak-text", "Power level:"), COMPONENT, 0.0f, 3.0f, SUBSYSTEM.power_level); \
      ADD_NUM_SLIDER_TWEAK_DETENT(tr("tweak-text", "Power request:"), COMPONENT, 0.0f, 3.0f, SUBSYSTEM.power_request, 1.0f, 0.1f); \
      ADD_NUM_SLIDER_TWEAK(tr("tweak-text", "Heat:"), COMPONENT, 0.0f, 1.0f, SUBSYSTEM.heat_level); \
      ADD_NUM_SLIDER_TWEAK_COOLANT(tr("tweak-text", "Coolant:"), COMPONENT, SUBSYSTEM.coolant_level); \
      ADD_NUM_SLIDER_TWEAK_COOLANT(tr("tweak-text", "Coolant request:"), COMPONENT, SUBSYSTEM.coolant_request); \
      ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Energy rate factor:"), COMPONENT, SUBSYSTEM.power_factor); \
      ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Heat added/sec:"), COMPONENT, SUBSYSTEM.heat_add_rate_per_second); \
      ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Coolant change/sec:"), COMPONENT, SUBSYSTEM.coolant_change_rate_per_second); \
      ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Power change/sec:"), COMPONENT, SUBSYSTEM.power_change_rate_per_second); \
      ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Auto repair/sec:"), COMPONENT, SUBSYSTEM.auto_repair_per_second); \
      ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Overheat damage/sec:"), COMPONENT, SUBSYSTEM.damage_per_second_on_overheat);
#define ADD_NUM_SLIDER_TWEAK(LABEL, COMPONENT, MIN_VALUE, MAX_VALUE, VALUE) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row \
            ->setSize(GuiElement::GuiSizeMax, 30.0f) \
            ->setAttribute("layout", "horizontal"); \
        auto label = new GuiLabel(row, "", LABEL, 20.0f); \
        label \
            ->setAlignment(sp::Alignment::CenterRight) \
            ->setSize(GuiElement::GuiSizeMax, 30.0f); \
        auto ui = new GuiSliderTweak(row, "", MIN_VALUE, MAX_VALUE, 0.0f, [this](float number) { \
            if (auto v = entity.getComponent<COMPONENT>()) \
                v->VALUE = number; \
        }); \
        ui->update_func = [this, ui]() -> float { \
            if (auto v = entity.getComponent<COMPONENT>()) \
                return v->VALUE; \
            return ui->value_entry->getText().toFloat(); \
        }; \
        new_page->apply_functions.push_back([this, ui]() { \
            string text = ui->value_entry->getText(); \
            if (!text.empty()) { \
                if (auto v = entity.getComponent<COMPONENT>()) \
                    v->VALUE = text.toFloat(); \
            } \
        }); \
    } while(0)
#define ADD_NUM_SLIDER_TWEAK_DETENT(LABEL, COMPONENT, MIN_VALUE, MAX_VALUE, VALUE, DETENT, SNAP) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row \
            ->setSize(GuiElement::GuiSizeMax, 30.0f) \
            ->setAttribute("layout", "horizontal"); \
        auto label = new GuiLabel(row, "", LABEL, 20.0f); \
        label \
            ->setAlignment(sp::Alignment::CenterRight) \
            ->setSize(GuiElement::GuiSizeMax, 30.0f); \
        auto ui = new GuiSliderTweak(row, "", MIN_VALUE, MAX_VALUE, 0.0f, [this](float number) { \
            if (auto v = entity.getComponent<COMPONENT>()) v->VALUE = number; \
        }); \
        ui->addSnapValue(DETENT, SNAP); \
        ui->update_func = [this, ui]() -> float { \
            if (auto v = entity.getComponent<COMPONENT>()) return v->VALUE; \
            return ui->value_entry->getText().toFloat(); \
        }; \
    } while(0)
#define ADD_NUM_SLIDER_TWEAK_SCALED(LABEL, COMPONENT, MIN_VALUE, MAX_VALUE, VALUE, SCALE, PRECISION) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row \
            ->setSize(GuiElement::GuiSizeMax, 30.0f) \
            ->setAttribute("layout", "horizontal"); \
        auto label = new GuiLabel(row, "", LABEL, 20.0f); \
        label \
            ->setAlignment(sp::Alignment::CenterRight) \
            ->setSize(GuiElement::GuiSizeMax, 30.0f); \
        auto ui = new GuiSliderTweak(row, "", MIN_VALUE, MAX_VALUE, 0.0f, [this](float number) { \
            if (auto v = entity.getComponent<COMPONENT>()) v->VALUE = number; \
        }); \
        ui->setDisplayScale(SCALE, PRECISION); \
        ui->update_func = [this, ui]() -> float { \
            if (auto v = entity.getComponent<COMPONENT>()) return v->VALUE; \
            return ui->value_entry->getText().toFloat() / (SCALE); \
        }; \
    } while(0)
#define ADD_NUM_SLIDER_TWEAK_GS_SCALED(LABEL, COMPONENT, MIN_VALUE, MAX_VALUE, GETTER, SETTER, SCALE, PRECISION) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row \
            ->setSize(GuiElement::GuiSizeMax, 30.0f) \
            ->setAttribute("layout", "horizontal"); \
        auto label = new GuiLabel(row, "", LABEL, 20.0f); \
        label \
            ->setAlignment(sp::Alignment::CenterRight) \
            ->setSize(GuiElement::GuiSizeMax, 30.0f); \
        auto ui = new GuiSliderTweak(row, "", MIN_VALUE, MAX_VALUE, 0.0f, [this](float number) { \
            if (auto v = entity.getComponent<COMPONENT>()) v->SETTER(number); \
        }); \
        ui->setDisplayScale(SCALE, PRECISION); \
        ui->update_func = [this, ui]() -> float { \
            if (auto v = entity.getComponent<COMPONENT>()) return v->GETTER(); \
            return ui->value_entry->getText().toFloat() / (SCALE); \
        }; \
    } while(0)
#define ADD_NUM_SLIDER_TWEAK_COOLANT(LABEL, COMPONENT, VALUE) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row \
            ->setSize(GuiElement::GuiSizeMax, 30.0f) \
            ->setAttribute("layout", "horizontal"); \
        auto label = new GuiLabel(row, "", LABEL, 20.0f); \
        label \
            ->setAlignment(sp::Alignment::CenterRight) \
            ->setSize(GuiElement::GuiSizeMax, 30.0f); \
        auto ui = new GuiSliderTweak(row, "", 0.0f, 0.0f, 0.0f, [this](float number) { \
            if (auto v = entity.getComponent<COMPONENT>()) v->VALUE = number; \
        }); \
        ui->update_func = [this, ui]() -> float { \
            auto coolant = entity.getComponent<Coolant>(); \
            float max_value = coolant ? coolant->max_coolant_per_system : 0.0f; \
            if (ui->slider->getRangeMax() != max_value) ui->slider->setRange(0.0f, max_value); \
            if (auto v = entity.getComponent<COMPONENT>()) return v->VALUE; \
            return 0.0f; \
        }; \
    } while(0)
#define ADD_INT_SLIDER_TWEAK(LABEL, COMPONENT, MIN_VALUE, MAX_VALUE, VALUE) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row \
            ->setSize(GuiElement::GuiSizeMax, 30.0f) \
            ->setAttribute("layout", "horizontal"); \
        auto label = new GuiLabel(row, "", LABEL, 20); \
        label \
            ->setAlignment(sp::Alignment::CenterRight) \
            ->setSize(GuiElement::GuiSizeMax, 30.0f); \
        auto ui = new GuiSliderTweak(row, "", MIN_VALUE, MAX_VALUE, 0u, [this](float number) { auto v = entity.getComponent<COMPONENT>(); if (v) v->VALUE = number; }); \
        for (float i = MIN_VALUE; i <= MAX_VALUE; i++) \
            ui->addSnapValue(i, 0.5f); \
        ui->addOverlay(0u, 20.0f); \
        ui->update_func = [this, ui]() -> float { \
            if (auto v = entity.getComponent<COMPONENT>()) \
                return v->VALUE; \
            return ui->value_entry->getText().toFloat(); }; \
        new_page->apply_functions.push_back([this, ui]() { \
            string text = ui->value_entry->getText(); \
            if (!text.empty()) { auto v = entity.getComponent<COMPONENT>(); if (v) v->VALUE = static_cast<int>(text.toFloat()); } \
        }); \
    } while(0)
#define ADD_BOOL_TWEAK(LABEL, COMPONENT, VALUE) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row \
            ->setSize(GuiElement::GuiSizeMax, 30.0f) \
            ->setAttribute("layout", "horizontal"); \
        auto ui = new GuiToggleTweak(row, LABEL, [this](bool value) { auto v = entity.getComponent<COMPONENT>(); if (v) v->VALUE = value; }); \
        ui->update_func = [this, ui]() -> bool { \
            if (auto v = entity.getComponent<COMPONENT>()) \
                return v->VALUE; \
            return ui->getValue(); \
        }; \
        new_page->apply_functions.push_back([this, ui]() \
        { \
            if (auto v = entity.getComponent<COMPONENT>()) \
                v->VALUE = ui->getValue(); \
        }); \
    } while(0)
#define ADD_VECTOR(LABEL, COMPONENT, VECTOR) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row \
            ->setSize(GuiElement::GuiSizeMax, 30.0f) \
            ->setAttribute("layout", "horizontal"); \
        auto label = new GuiLabel(row, "", LABEL, 20); \
        label \
            ->setAlignment(sp::Alignment::CenterRight) \
            ->setSize(GuiElement::GuiSizeMax, 30.0f); \
        vector_selector = new GuiVectorTweak(row, "VECTOR_SELECTOR"); \
        vector_selector->update_func = [this]() -> size_t { auto v = entity.getComponent<COMPONENT>(); if (v) return v->VECTOR.size(); return 0; }; \
        auto add = new GuiButton(row, "", "Add", [this, vector_selector](){ auto v = entity.getComponent<COMPONENT>(); if (v) { v->VECTOR.emplace_back(); vector_selector->setSelectionIndex(static_cast<int>(v->VECTOR.size()) - 1); } }); \
        add \
            ->setTextSize(20.0f) \
            ->setSize(50.0f, 30.0f); \
        auto del = new GuiButton(row, "", "Del", [this](){ auto v = entity.getComponent<COMPONENT>(); if (v && v->VECTOR.size() > 0) v->VECTOR.pop_back(); }); \
        del \
            ->setTextSize(20.0f) \
            ->setSize(50.0f, 30.0f); \
    } while(0)
#define ADD_VECTOR_NUM_TEXT_TWEAK(LABEL, COMPONENT, VECTOR, VALUE) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row \
            ->setSize(GuiElement::GuiSizeMax, 30.0f) \
            ->setAttribute("layout", "horizontal"); \
        auto label = new GuiLabel(row, "", LABEL, 20.0f); \
        label \
            ->setAlignment(sp::Alignment::CenterRight) \
            ->setSize(GuiElement::GuiSizeMax, 30.0f); \
        auto ui = new GuiTextTweak(row); \
        ui->update_func = [this, vector_selector, ui]() -> string { auto v = entity.getComponent<COMPONENT>(); \
            if (v && vector_selector->getSelectionIndex() >= 0 && vector_selector->getSelectionIndex() < int(v->VECTOR.size())) \
                return string(v->VECTOR[vector_selector->getSelectionIndex()].VALUE); \
            return ui->getText(); \
        }; \
        ui->callback([this, vector_selector, new_page](string text) { auto v = entity.getComponent<COMPONENT>(); \
            if (v && vector_selector->getSelectionIndex() >= 0 && vector_selector->getSelectionIndex() < int(v->VECTOR.size())) \
                v->VECTOR[vector_selector->getSelectionIndex()].VALUE = text.toFloat(); \
            if (new_page->mark_dirty) new_page->mark_dirty(); \
        }); \
    } while(0)
#define ADD_VECTOR_VALUE_MAX_TWEAK(LABEL, COMPONENT, VECTOR, VALUE, MAX_VALUE) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row \
            ->setSize(GuiElement::GuiSizeMax, 30.0f) \
            ->setAttribute("layout", "horizontal"); \
        auto label = new GuiLabel(row, "", LABEL, 20.0f); \
        label \
            ->setAlignment(sp::Alignment::CenterRight) \
            ->setSize(GuiElement::GuiSizeMax, 30.0f); \
        auto ui = new GuiValueMaxTweak(row); \
        ui->val_update_func = [this, vector_selector, ui]() -> float { auto v = entity.getComponent<COMPONENT>(); \
            if (v && vector_selector->getSelectionIndex() >= 0 && vector_selector->getSelectionIndex() < int(v->VECTOR.size())) \
                return float(v->VECTOR[vector_selector->getSelectionIndex()].VALUE); \
            return ui->val_input->getText().toFloat(); }; \
        ui->max_update_func = [this, vector_selector, ui]() -> float { auto v = entity.getComponent<COMPONENT>(); \
            if (v && vector_selector->getSelectionIndex() >= 0 && vector_selector->getSelectionIndex() < int(v->VECTOR.size())) \
                return float(v->VECTOR[vector_selector->getSelectionIndex()].MAX_VALUE); \
            return ui->max_input->getText().toFloat(); }; \
        ui->val_callback = [this, vector_selector](float val) { auto v = entity.getComponent<COMPONENT>(); \
            if (v && vector_selector->getSelectionIndex() >= 0 && vector_selector->getSelectionIndex() < int(v->VECTOR.size())) \
                v->VECTOR[vector_selector->getSelectionIndex()].VALUE = static_cast<std::remove_reference_t<decltype(v->VECTOR[0].VALUE)>>(val); }; \
        ui->max_callback = [this, vector_selector](float val) { auto v = entity.getComponent<COMPONENT>(); \
            if (v && vector_selector->getSelectionIndex() >= 0 && vector_selector->getSelectionIndex() < int(v->VECTOR.size())) \
                v->VECTOR[vector_selector->getSelectionIndex()].MAX_VALUE = static_cast<std::remove_reference_t<decltype(v->VECTOR[0].MAX_VALUE)>>(val); }; \
    } while(0)
#define ADD_VECTOR_BOOL_TWEAK(LABEL, COMPONENT, VECTOR, VALUE) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row \
            ->setSize(GuiElement::GuiSizeMax, 30.0f) \
            ->setAttribute("layout", "horizontal"); \
        auto label = new GuiLabel(row, "", LABEL, 20.0f); \
        label \
            ->setAlignment(sp::Alignment::CenterRight) \
            ->setSize(GuiElement::GuiSizeMax, 30.0f); \
        auto ui = new GuiToggleTweak(row, "", [this, vector_selector](bool value) { auto v = entity.getComponent<COMPONENT>(); \
            if (v && vector_selector->getSelectionIndex() >= 0 && vector_selector->getSelectionIndex() < int(v->VECTOR.size())) \
                v->VECTOR[vector_selector->getSelectionIndex()].VALUE = value; }); \
        ui->update_func = [this, vector_selector, ui]() -> bool { auto v = entity.getComponent<COMPONENT>(); \
            if (v && vector_selector->getSelectionIndex() >= 0 && vector_selector->getSelectionIndex() < int(v->VECTOR.size())) \
                return v->VECTOR[vector_selector->getSelectionIndex()].VALUE; \
            return ui->getValue(); }; \
    } while(0)
#define ADD_TOGGLE_MASK_TWEAK(LABEL, COMPONENT, VALUE, MASK) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row \
            ->setSize(GuiElement::GuiSizeMax, 30.0f) \
            ->setAttribute("layout", "horizontal"); \
        auto ui = new GuiToggleTweak(row, LABEL, [this](bool value) { auto v = entity.getComponent<COMPONENT>(); \
            if (v) { if (value) v->VALUE |= (MASK); else v->VALUE &= ~(MASK); } \
        }); \
        ui->update_func = [this]() -> bool { auto v = entity.getComponent<COMPONENT>(); \
            return v && (v->VALUE & (MASK)); \
        }; \
    } while(0)
#define ADD_VECTOR_TOGGLE_MASK_TWEAK(LABEL, COMPONENT, VECTOR, VALUE, MASK) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row \
            ->setSize(GuiElement::GuiSizeMax, 30.0f) \
            ->setAttribute("layout", "horizontal"); \
        auto ui = new GuiToggleTweak(row, LABEL, [this, vector_selector](bool value) { auto v = entity.getComponent<COMPONENT>(); \
            if (v && vector_selector->getSelectionIndex() >= 0 && vector_selector->getSelectionIndex() < int(v->VECTOR.size())) { \
                if (value) v->VECTOR[vector_selector->getSelectionIndex()].VALUE |= (MASK); else v->VECTOR[vector_selector->getSelectionIndex()].VALUE &=~(MASK); } \
            }); \
        ui->update_func = [this, vector_selector, ui]() -> bool { auto v = entity.getComponent<COMPONENT>(); \
            if (v && vector_selector->getSelectionIndex() >= 0 && vector_selector->getSelectionIndex() < int(v->VECTOR.size())) \
                return v->VECTOR[vector_selector->getSelectionIndex()].VALUE & (MASK); \
            return ui->getValue(); }; \
    } while(0)
#define ADD_VECTOR_NUM_SLIDER_TWEAK(LABEL, COMPONENT, VECTOR, MIN_VALUE, MAX_VALUE, VALUE) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row \
            ->setSize(GuiElement::GuiSizeMax, 30.0f) \
            ->setAttribute("layout", "horizontal"); \
        auto label = new GuiLabel(row, "", LABEL, 20.0f); \
        label \
            ->setAlignment(sp::Alignment::CenterRight) \
            ->setSize(GuiElement::GuiSizeMax, 30.0f); \
        auto ui = new GuiSliderTweak(row, "", MIN_VALUE, MAX_VALUE, 0.0f, [this, vector_selector](float number) { \
            auto v = entity.getComponent<COMPONENT>(); \
            if (v && vector_selector->getSelectionIndex() >= 0 && vector_selector->getSelectionIndex() < int(v->VECTOR.size())) \
                v->VECTOR[vector_selector->getSelectionIndex()].VALUE = number; \
        }); \
        ui->addOverlay(2u, 20.0f); \
        ui->update_func = [this, vector_selector, ui]() -> float { auto v = entity.getComponent<COMPONENT>(); \
            if (v && vector_selector->getSelectionIndex() >= 0 && vector_selector->getSelectionIndex() < int(v->VECTOR.size())) \
                return v->VECTOR[vector_selector->getSelectionIndex()].VALUE; \
            return ui->value_entry->getText().toFloat(); \
        }; \
    } while(0)
#define ADD_VECTOR_ANGLE_SLIDER_TWEAK(LABEL, COMPONENT, VECTOR, VALUE) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row \
            ->setSize(GuiElement::GuiSizeMax, 30.0f) \
            ->setAttribute("layout", "horizontal"); \
        auto label = new GuiLabel(row, "", LABEL, 20.0f); \
        label \
            ->setAlignment(sp::Alignment::CenterRight) \
            ->setSize(GuiElement::GuiSizeMax, 30.0f); \
        auto ui = new GuiSliderTweak(row, "", 0.0f, 360.0f, 0.0f, [this, vector_selector](float number) { \
            auto v = entity.getComponent<COMPONENT>(); \
            if (v && vector_selector->getSelectionIndex() >= 0 && vector_selector->getSelectionIndex() < int(v->VECTOR.size())) \
                v->VECTOR[vector_selector->getSelectionIndex()].VALUE = normalizeAngle(number); \
        }); \
        ui->update_func = [this, vector_selector, ui]() -> float { auto v = entity.getComponent<COMPONENT>(); \
            if (v && vector_selector->getSelectionIndex() >= 0 && vector_selector->getSelectionIndex() < int(v->VECTOR.size())) { \
                auto& value = v->VECTOR[vector_selector->getSelectionIndex()].VALUE; \
                float normalized = normalizeAngle(value); \
                if (normalized != value) value = normalized; \
                return normalized; \
            } \
            return normalizeAngle(ui->value_entry->getText().toFloat()); \
        }; \
    } while(0)
#define ADD_VECTOR_ENUM_TWEAK(LABEL, COMPONENT, VECTOR, VALUE, MIN_VALUE, MAX_VALUE, STRING_CONVERT_FUNCTION) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row \
            ->setSize(GuiElement::GuiSizeMax, 30.0f) \
            ->setAttribute("layout", "horizontal"); \
        auto label = new GuiLabel(row, "", LABEL, 20.0f); \
        label \
            ->setAlignment(sp::Alignment::CenterRight) \
            ->setSize(GuiElement::GuiSizeMax, 30.0f); \
        auto ui = new GuiSelectorTweak(row, "", [this, vector_selector, new_page](int index, string value) { auto v = entity.getComponent<COMPONENT>(); \
            if (v && vector_selector->getSelectionIndex() >= 0 && vector_selector->getSelectionIndex() < int(v->VECTOR.size())) \
                v->VECTOR[vector_selector->getSelectionIndex()].VALUE = static_cast<decltype(decltype(COMPONENT::VECTOR)::value_type::VALUE)>(index + MIN_VALUE); \
        }); \
        for(int enum_value=MIN_VALUE; enum_value<=MAX_VALUE; enum_value++) \
            ui->addEntry(STRING_CONVERT_FUNCTION(static_cast<decltype(decltype(COMPONENT::VECTOR)::value_type::VALUE)>(enum_value)), string(enum_value)); \
        ui->update_func = [this, vector_selector, ui]() -> float { auto v = entity.getComponent<COMPONENT>(); \
            if (v && vector_selector->getSelectionIndex() >= 0 && vector_selector->getSelectionIndex() < int(v->VECTOR.size())) \
                return int(v->VECTOR[vector_selector->getSelectionIndex()].VALUE) - int(MIN_VALUE); \
            return ui->getSelectionIndex(); \
        }; \
    } while(0)
#define ADD_SHIP_SYSTEM_TWEAK(SYSTEM) \
      ADD_BOOL_TWEAK(tr("tweak-text", "Hackable"), SYSTEM, can_be_hacked); \
      ADD_VALUE_MAX_TWEAK(tr("tweak-text", "Health current/max:"), SYSTEM, health, health_max); \
      ADD_NUM_SLIDER_TWEAK(tr("tweak-text", "Power level:"), SYSTEM, 0.0f, 3.0f, power_level); \
      ADD_NUM_SLIDER_TWEAK_DETENT(tr("tweak-text", "Power request:"), SYSTEM, 0.0f, 3.0f, power_request, 1.0f, 0.1f); \
      ADD_NUM_SLIDER_TWEAK(tr("tweak-text", "Heat:"), SYSTEM, 0.0f, 1.0f, heat_level); \
      ADD_NUM_SLIDER_TWEAK_COOLANT(tr("tweak-text", "Coolant:"), SYSTEM, coolant_level); \
      ADD_NUM_SLIDER_TWEAK_COOLANT(tr("tweak-text", "Coolant request:"), SYSTEM, coolant_request); \
      ADD_NUM_SLIDER_TWEAK(tr("tweak-text", "Hacked:"), SYSTEM, 0.0f, 1.0f, hacked_level); \
      ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Energy rate factor:"), SYSTEM, power_factor); \
      { \
          auto row = new GuiElement(new_page->tweaks, ""); \
          row \
              ->setSize(GuiElement::GuiSizeMax, 30.0f) \
              ->setAttribute("layout", "horizontal"); \
          auto label = new GuiLabel(row, "", tr("tweak-text", "Value x power level x 0.08 = energy drained/sec"), 20.0f); \
          label \
              ->setAlignment(sp::Alignment::CenterRight) \
              ->setSize(GuiElement::GuiSizeMax, 30.0f); \
      } \
      ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Heat added/sec:"), SYSTEM, heat_add_rate_per_second); \
      ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Coolant change/sec:"), SYSTEM, coolant_change_rate_per_second); \
      ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Power change/sec:"), SYSTEM, power_change_rate_per_second); \
      ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Auto repair/sec:"), SYSTEM, auto_repair_per_second); \
      ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Overheat damage/sec:"), SYSTEM, damage_per_second_on_overheat);

// New widget macros for additional component types

#define ADD_ENTITY_TWEAK(LABEL, COMPONENT, VALUE) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row \
            ->setSize(GuiElement::GuiSizeMax, 30.0f) \
            ->setAttribute("layout", "horizontal"); \
        auto label = new GuiLabel(row, "", LABEL, 20); \
        label \
            ->setAlignment(sp::Alignment::CenterRight) \
            ->setSize(GuiElement::GuiSizeMax, 30.0f); \
        auto ui = new GuiEntityPicker(row, "ENTITY_PICKER", [this](int index, string value) { \
            auto v = entity.getComponent<COMPONENT>(); \
            if (v) v->VALUE = value.empty() ? sp::ecs::Entity() : sp::ecs::Entity::fromString(value); \
        }); \
        ui->update_func = [this, ui]() -> sp::ecs::Entity { \
            auto v = entity.getComponent<COMPONENT>(); \
            if (v) return v->VALUE; \
            int idx = ui->getSelectionIndex(); \
            if (idx < 0) return sp::ecs::Entity(); \
            string val = ui->getEntryValue(idx); \
            return val.empty() ? sp::ecs::Entity() : sp::ecs::Entity::fromString(val); \
        }; \
        new_page->apply_functions.push_back([this, ui]() { \
            int idx = ui->getSelectionIndex(); \
            if (idx >= 0) { \
                string val = ui->getEntryValue(idx); \
                auto v = entity.getComponent<COMPONENT>(); \
                if (v) v->VALUE = val.empty() ? sp::ecs::Entity() : sp::ecs::Entity::fromString(val); \
            } \
        }); \
    } while(0)

#define ADD_DATABASE_PARENT_TWEAK(LABEL, COMPONENT, VALUE) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row \
            ->setSize(GuiElement::GuiSizeMax, 30.0f) \
            ->setAttribute("layout", "horizontal"); \
        auto label = new GuiLabel(row, "", LABEL, 20); \
        label \
            ->setAlignment(sp::Alignment::CenterRight) \
            ->setSize(GuiElement::GuiSizeMax, 30.0f); \
        auto ui = new GuiDatabaseParentPicker(row, "DATABASE_PARENT_PICKER", [this](int index, string value) { \
            auto v = entity.getComponent<COMPONENT>(); \
            if (v) v->VALUE = value.empty() ? sp::ecs::Entity() : sp::ecs::Entity::fromString(value); \
        }); \
        ui->update_func = [this, ui]() -> sp::ecs::Entity { \
            auto v = entity.getComponent<COMPONENT>(); \
            if (v) return v->VALUE; \
            int idx = ui->getSelectionIndex(); \
            if (idx < 0) return sp::ecs::Entity(); \
            string val = ui->getEntryValue(idx); \
            return val.empty() ? sp::ecs::Entity() : sp::ecs::Entity::fromString(val); \
        }; \
        new_page->apply_functions.push_back([this, ui]() { \
            int idx = ui->getSelectionIndex(); \
            if (idx >= 0) { \
                string val = ui->getEntryValue(idx); \
                auto v = entity.getComponent<COMPONENT>(); \
                if (v) v->VALUE = val.empty() ? sp::ecs::Entity() : sp::ecs::Entity::fromString(val); \
            } \
        }); \
    } while(0)

#define ADD_VECTOR2_TWEAK(LABEL, COMPONENT, VALUE) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row \
            ->setSize(GuiElement::GuiSizeMax, 30.0f) \
            ->setAttribute("layout", "horizontal"); \
        auto label = new GuiLabel(row, "", LABEL, 20); \
        label \
            ->setAlignment(sp::Alignment::CenterRight) \
            ->setSize(GuiElement::GuiSizeMax, 30.0f); \
        auto ui = new GuiVec2Tweak(row); \
        ui->update_func = [this, ui]() -> glm::vec2 { \
            auto v = entity.getComponent<COMPONENT>(); \
            if (v) return v->VALUE; \
            return glm::vec2(ui->x_input->getText().toFloat(), ui->y_input->getText().toFloat()); \
        }; \
        ui->callback = [this](glm::vec2 val) { \
            auto v = entity.getComponent<COMPONENT>(); \
            if (v) v->VALUE = val; \
        }; \
        new_page->apply_functions.push_back([this, ui]() { \
            string x_text = ui->x_input->getText(); \
            string y_text = ui->y_input->getText(); \
            if (!x_text.empty() || !y_text.empty()) { \
                auto v = entity.getComponent<COMPONENT>(); \
                if (v) { \
                    glm::vec2 val = v->VALUE; \
                    if (!x_text.empty()) val.x = x_text.toFloat(); \
                    if (!y_text.empty()) val.y = y_text.toFloat(); \
                    v->VALUE = val; \
                } \
            } \
        }); \
    } while(0)
#define ADD_VALUE_MAX_TWEAK(LABEL, COMPONENT, VALUE, MAX_VALUE) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row \
            ->setSize(GuiElement::GuiSizeMax, 30.0f) \
            ->setAttribute("layout", "horizontal"); \
        auto label = new GuiLabel(row, "", LABEL, 20); \
        label \
            ->setAlignment(sp::Alignment::CenterRight) \
            ->setSize(GuiElement::GuiSizeMax, 30.0f); \
        auto ui = new GuiValueMaxTweak(row); \
        ui->val_update_func = [this, ui]() -> float { auto v = entity.getComponent<COMPONENT>(); if (v) return float(v->VALUE); return ui->val_input->getText().toFloat(); }; \
        ui->max_update_func = [this, ui]() -> float { auto v = entity.getComponent<COMPONENT>(); if (v) return float(v->MAX_VALUE); return ui->max_input->getText().toFloat(); }; \
        ui->val_callback = [this](float val) { auto v = entity.getComponent<COMPONENT>(); if (v) v->VALUE = static_cast<std::remove_reference_t<decltype(v->VALUE)>>(val); }; \
        ui->max_callback = [this](float val) { auto v = entity.getComponent<COMPONENT>(); if (v) v->MAX_VALUE = static_cast<std::remove_reference_t<decltype(v->MAX_VALUE)>>(val); }; \
        new_page->apply_functions.push_back([this, ui]() { \
            string val_text = ui->val_input->getText(); \
            string max_text = ui->max_input->getText(); \
            auto v = entity.getComponent<COMPONENT>(); \
            if (v) { \
                if (!val_text.empty()) v->VALUE = static_cast<std::remove_reference_t<decltype(v->VALUE)>>(val_text.toFloat()); \
                if (!max_text.empty()) v->MAX_VALUE = static_cast<std::remove_reference_t<decltype(v->MAX_VALUE)>>(max_text.toFloat()); \
            } \
        }); \
    } while(0)

#define ADD_VALUE_MAX_INT_TWEAK(LABEL, COMPONENT, VALUE, MAX_VALUE) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row \
            ->setSize(GuiElement::GuiSizeMax, 30.0f) \
            ->setAttribute("layout", "horizontal"); \
        auto label = new GuiLabel(row, "", LABEL, 20.0f); \
        label \
            ->setAlignment(sp::Alignment::CenterRight) \
            ->setSize(GuiElement::GuiSizeMax, 30.0f); \
        auto ui = new GuiValueMaxTweak(row); \
        ui->setDisplayPrecision(0); \
        ui->val_update_func = [this, ui]() -> float { auto v = entity.getComponent<COMPONENT>(); if (v) return float(v->VALUE); return ui->val_input->getText().toFloat(); }; \
        ui->max_update_func = [this, ui]() -> float { auto v = entity.getComponent<COMPONENT>(); if (v) return float(v->MAX_VALUE); return ui->max_input->getText().toFloat(); }; \
        ui->val_callback = [this](float val) { auto v = entity.getComponent<COMPONENT>(); if (v) v->VALUE = static_cast<std::remove_reference_t<decltype(v->VALUE)>>(val); }; \
        ui->max_callback = [this](float val) { auto v = entity.getComponent<COMPONENT>(); if (v) v->MAX_VALUE = static_cast<std::remove_reference_t<decltype(v->MAX_VALUE)>>(val); }; \
    } while(0)
#define ADD_MISSILE_ARRAY_TWEAK(LABEL, COMPONENT, ARRAY, INDEX) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row \
            ->setSize(GuiElement::GuiSizeMax, 30.0f) \
            ->setAttribute("layout", "horizontal"); \
        auto label = new GuiLabel(row, "", LABEL, 20); \
        label \
            ->setAlignment(sp::Alignment::CenterRight) \
            ->setSize(GuiElement::GuiSizeMax, 30.0f); \
        auto ui = new GuiTextTweak(row); \
        ui->update_func = [this]() -> string { auto v = entity.getComponent<COMPONENT>(); if (v) return string(v->ARRAY[INDEX]); return ""; }; \
        ui->callback([this](string text) { auto v = entity.getComponent<COMPONENT>(); if (v) v->ARRAY[INDEX] = text.toInt(); }); \
    } while(0)

#define ADD_IVEC2_TWEAK(LABEL, COMPONENT, VALUE) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row \
            ->setSize(GuiElement::GuiSizeMax, 30.0f) \
            ->setAttribute("layout", "horizontal"); \
        auto label = new GuiLabel(row, "", LABEL, 20); \
        label \
            ->setAlignment(sp::Alignment::CenterRight) \
            ->setSize(GuiElement::GuiSizeMax, 30.0f); \
        auto ui = new GuiVec2Tweak(row); \
        ui->update_func = [this, ui]() -> glm::vec2 { \
            auto v = entity.getComponent<COMPONENT>(); \
            if (v) return glm::vec2(v->VALUE); \
            return glm::vec2(ui->x_input->getText().toFloat(), ui->y_input->getText().toFloat()); \
        }; \
        ui->callback = [this](glm::vec2 val) { \
            auto v = entity.getComponent<COMPONENT>(); \
            if (v) v->VALUE = glm::ivec2(val); \
        }; \
        new_page->apply_functions.push_back([this, ui]() { \
            string x_text = ui->x_input->getText(); \
            string y_text = ui->y_input->getText(); \
            if (!x_text.empty() || !y_text.empty()) { \
                auto v = entity.getComponent<COMPONENT>(); \
                if (v) { \
                    glm::ivec2 val = v->VALUE; \
                    if (!x_text.empty()) val.x = static_cast<int>(x_text.toFloat()); \
                    if (!y_text.empty()) val.y = static_cast<int>(y_text.toFloat()); \
                    v->VALUE = val; \
                } \
            } \
        }); \
    } while(0)

#define ADD_COLOR_TWEAK(LABEL, COMPONENT, VALUE) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row \
            ->setSize(GuiElement::GuiSizeMax, 150.0f) \
            ->setAttribute("layout", "horizontal"); \
        auto label = new GuiLabel(row, "", LABEL, 20); \
        label \
            ->setAlignment(sp::Alignment::CenterRight) \
            ->setSize(GuiElement::GuiSizeMax, 150.0f); \
        auto ui = new GuiColorPicker(row); \
        ui->update_func = [this, ui]() -> glm::u8vec4 { \
            auto v = entity.getComponent<COMPONENT>(); \
            if (v) return v->VALUE; \
            return glm::u8vec4( \
                static_cast<uint8_t>(ui->r_slider->getValue()), \
                static_cast<uint8_t>(ui->g_slider->getValue()), \
                static_cast<uint8_t>(ui->b_slider->getValue()), \
                static_cast<uint8_t>(ui->a_slider->getValue())); \
        }; \
        ui->callback = [this](glm::u8vec4 val) { \
            auto v = entity.getComponent<COMPONENT>(); \
            if (v) v->VALUE = val; \
        }; \
        new_page->apply_functions.push_back([this, ui]() { \
            auto v = entity.getComponent<COMPONENT>(); \
            if (v) v->VALUE = glm::u8vec4( \
                static_cast<uint8_t>(ui->r_slider->getValue()), \
                static_cast<uint8_t>(ui->g_slider->getValue()), \
                static_cast<uint8_t>(ui->b_slider->getValue()), \
                static_cast<uint8_t>(ui->a_slider->getValue())); \
        }); \
    } while(0)

#define ADD_VEC3_COLOR_TWEAK(LABEL, COMPONENT, VALUE) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row \
            ->setSize(GuiElement::GuiSizeMax, 120.0f) \
            ->setAttribute("layout", "horizontal"); \
        auto label = new GuiLabel(row, "", LABEL, 20); \
        label \
            ->setAlignment(sp::Alignment::CenterRight) \
            ->setSize(GuiElement::GuiSizeMax, 120.0f); \
        auto ui = new GuiVec3ColorPicker(row); \
        ui->update_func = [this, ui]() -> glm::vec3 { \
            auto v = entity.getComponent<COMPONENT>(); \
            if (v) return v->VALUE; \
            return glm::vec3(ui->r_slider->getValue(), ui->g_slider->getValue(), ui->b_slider->getValue()); \
        }; \
        ui->callback = [this](glm::vec3 val) { \
            auto v = entity.getComponent<COMPONENT>(); \
            if (v) v->VALUE = val; \
        }; \
        new_page->apply_functions.push_back([this, ui]() { \
            auto v = entity.getComponent<COMPONENT>(); \
            if (v) v->VALUE = glm::vec3(ui->r_slider->getValue(), ui->g_slider->getValue(), ui->b_slider->getValue()); \
        }); \
    } while(0)

#define ADD_FACTION_SELECTOR_TWEAK(LABEL, COMPONENT, VALUE) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row \
            ->setSize(GuiElement::GuiSizeMax, 30.0f) \
            ->setAttribute("layout", "horizontal"); \
        auto label = new GuiLabel(row, "", LABEL, 20); \
        label \
            ->setAlignment(sp::Alignment::CenterRight) \
            ->setSize(GuiElement::GuiSizeMax, 30.0f); \
        auto ui = new GuiFactionSelectorTweak(row, "FACTION_SELECTOR", [this](int index, string value) { \
            auto v = entity.getComponent<COMPONENT>(); \
            if (v) v->VALUE = value.empty() ? sp::ecs::Entity() : sp::ecs::Entity::fromString(value); \
        }); \
        ui->update_func = [this, ui]() -> sp::ecs::Entity { \
            auto v = entity.getComponent<COMPONENT>(); \
            if (v) return v->VALUE; \
            int idx = ui->getSelectionIndex(); \
            if (idx < 0) return sp::ecs::Entity(); \
            string val = ui->getEntryValue(idx); \
            return val.empty() ? sp::ecs::Entity() : sp::ecs::Entity::fromString(val); \
        }; \
        new_page->apply_functions.push_back([this, ui]() { \
            int idx = ui->getSelectionIndex(); \
            if (idx >= 0) { \
                string val = ui->getEntryValue(idx); \
                auto v = entity.getComponent<COMPONENT>(); \
                if (v) v->VALUE = val.empty() ? sp::ecs::Entity() : sp::ecs::Entity::fromString(val); \
            } \
        }); \
    } while(0)

#define ADD_ENUM_TWEAK(LABEL, COMPONENT, VALUE, MIN_VALUE, MAX_VALUE, STRING_CONVERT_FUNCTION) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row \
            ->setSize(GuiElement::GuiSizeMax, 30.0f) \
            ->setAttribute("layout", "horizontal"); \
        auto label = new GuiLabel(row, "", LABEL, 20); \
        label \
            ->setAlignment(sp::Alignment::CenterRight) \
            ->setSize(GuiElement::GuiSizeMax, 30.0f); \
        auto ui = new GuiSelectorTweak(row, "ENUM_SELECTOR", [this](int index, string value) { \
            auto v = entity.getComponent<COMPONENT>(); \
            if (v) v->VALUE = static_cast<decltype(v->VALUE)>(index + MIN_VALUE); \
        }); \
        for(int enum_value = MIN_VALUE; enum_value <= MAX_VALUE; enum_value++) \
            ui->addEntry(STRING_CONVERT_FUNCTION(static_cast<decltype(COMPONENT{}.VALUE)>(enum_value)), string(enum_value)); \
        ui->update_func = [this, ui]() -> int { \
            auto v = entity.getComponent<COMPONENT>(); \
            if (v) return static_cast<int>(v->VALUE) - static_cast<int>(MIN_VALUE); \
            return ui->getSelectionIndex(); \
        }; \
        new_page->apply_functions.push_back([this, ui]() { \
            int idx = ui->getSelectionIndex(); \
            if (idx >= 0) { \
                auto v = entity.getComponent<COMPONENT>(); \
                if (v) v->VALUE = static_cast<decltype(v->VALUE)>(idx + MIN_VALUE); \
            } \
        }); \
    } while(0)

#define ADD_STRING_SET_TWEAK(LABEL, COMPONENT, VALUE) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row \
            ->setSize(GuiElement::GuiSizeMax, 150.0f) \
            ->setAttribute("layout", "horizontal"); \
        auto label = new GuiLabel(row, "", LABEL, 20); \
        label \
            ->setAlignment(sp::Alignment::CenterRight) \
            ->setSize(GuiElement::GuiSizeMax, 150.0f); \
        auto ui = new GuiStringSetTweak(row); \
        ui->update_func = [this]() -> std::unordered_set<string> { \
            auto v = entity.getComponent<COMPONENT>(); \
            if (v) return v->VALUE; \
            return {}; \
        }; \
        ui->on_add = [this](const string& item) { \
            auto v = entity.getComponent<COMPONENT>(); \
            if (v) { \
                v->VALUE.insert(item); \
                v->VALUE##_dirty = true; \
            } \
        }; \
        ui->on_remove = [this](const string& item) { \
            auto v = entity.getComponent<COMPONENT>(); \
            if (v) { \
                v->VALUE.erase(item); \
                v->VALUE##_dirty = true; \
            } \
        }; \
    } while(0)

#define ADD_STRING_MAP_TWEAK(LABEL, COMPONENT, VALUE) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row \
            ->setSize(GuiElement::GuiSizeMax, 180.0f) \
            ->setAttribute("layout", "horizontal"); \
        auto label = new GuiLabel(row, "", LABEL, 20); \
        label \
            ->setAlignment(sp::Alignment::CenterRight) \
            ->setSize(GuiElement::GuiSizeMax, 180.0f); \
        auto ui = new GuiStringMapTweak(row); \
        ui->update_func = [this]() -> std::unordered_map<string, string> { \
            auto v = entity.getComponent<COMPONENT>(); \
            if (v) return v->VALUE; \
            return {}; \
        }; \
        ui->on_add = [this](const string& key, const string& value) { \
            auto v = entity.getComponent<COMPONENT>(); \
            if (v) { \
                v->VALUE[key] = value; \
            } \
        }; \
        ui->on_remove = [this](const string& key) { \
            auto v = entity.getComponent<COMPONENT>(); \
            if (v) { \
                v->VALUE.erase(key); \
            } \
        }; \
    } while(0)

#define ADD_VEC2_VECTOR_TWEAK(LABEL, COMPONENT, VALUE) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row \
            ->setSize(GuiElement::GuiSizeMax, 150.0f) \
            ->setAttribute("layout", "horizontal"); \
        auto label = new GuiLabel(row, "", LABEL, 20); \
        label \
            ->setAlignment(sp::Alignment::CenterRight) \
            ->setSize(GuiElement::GuiSizeMax, 150.0f); \
        auto ui = new GuiVec2VectorTweak(row); \
        ui->update_func = [this]() -> std::vector<glm::vec2> { \
            auto v = entity.getComponent<COMPONENT>(); \
            if (v) return v->VALUE; \
            return {}; \
        }; \
        ui->on_add = [this](const glm::vec2& point) { \
            auto v = entity.getComponent<COMPONENT>(); \
            if (v) { \
                v->VALUE.push_back(point); \
                v->updateTriangles(); \
            } \
        }; \
        ui->on_remove = [this](int index) { \
            auto v = entity.getComponent<COMPONENT>(); \
            if (v && index >= 0 && index < static_cast<int>(v->VALUE.size())) { \
                v->VALUE.erase(v->VALUE.begin() + index); \
                v->updateTriangles(); \
            } \
        }; \
    } while(0)

#define ADD_DATABASE_KEYVALUE_TWEAK(LABEL, COMPONENT, VALUE) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row \
            ->setSize(GuiElement::GuiSizeMax, 180.0f) \
            ->setAttribute("layout", "horizontal"); \
        auto label = new GuiLabel(row, "", LABEL, 20); \
        label \
            ->setAlignment(sp::Alignment::CenterRight) \
            ->setSize(GuiElement::GuiSizeMax, 180.0f); \
        auto ui = new GuiDatabaseKeyValueTweak(row); \
        ui->update_func = [this]() -> std::vector<Database::KeyValue> { \
            auto v = entity.getComponent<COMPONENT>(); \
            if (v) return v->VALUE; \
            return {}; \
        }; \
        ui->on_add = [this](const string& key, const string& value) { \
            auto v = entity.getComponent<COMPONENT>(); \
            if (v) { \
                v->VALUE.push_back({key, value}); \
                v->VALUE##_dirty = true; \
            } \
        }; \
        ui->on_remove = [this](int index) { \
            auto v = entity.getComponent<COMPONENT>(); \
            if (v && index >= 0 && index < static_cast<int>(v->VALUE.size())) { \
                v->VALUE.erase(v->VALUE.begin() + index); \
                v->VALUE##_dirty = true; \
            } \
        }; \
    } while(0)

#define ADD_ROOM_VECTOR_TWEAK(LABEL, COMPONENT, VALUE) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row \
            ->setSize(GuiElement::GuiSizeMax, 150.0f) \
            ->setAttribute("layout", "horizontal"); \
        auto label = new GuiLabel(row, "", LABEL, 20); \
        label \
            ->setAlignment(sp::Alignment::CenterRight) \
            ->setSize(GuiElement::GuiSizeMax, 150.0f); \
        auto ui = new GuiRoomVectorTweak(row); \
        ui->update_func = [this]() -> std::vector<InternalRooms::Room> { \
            auto v = entity.getComponent<COMPONENT>(); \
            if (v) return v->VALUE; \
            return {}; \
        }; \
        ui->on_add = [this](const InternalRooms::Room& room) { \
            auto v = entity.getComponent<COMPONENT>(); \
            if (v) { \
                v->VALUE.push_back(room); \
                v->VALUE##_dirty = true; \
            } \
        }; \
        ui->on_remove = [this](int index) { \
            auto v = entity.getComponent<COMPONENT>(); \
            if (v && index >= 0 && index < static_cast<int>(v->VALUE.size())) { \
                v->VALUE.erase(v->VALUE.begin() + index); \
                v->VALUE##_dirty = true; \
            } \
        }; \
    } while(0)

#define ADD_DOOR_VECTOR_TWEAK(LABEL, COMPONENT, VALUE) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row \
            ->setSize(GuiElement::GuiSizeMax, 120.0f) \
            ->setAttribute("layout", "horizontal"); \
        auto label = new GuiLabel(row, "", LABEL, 20); \
        label \
            ->setAlignment(sp::Alignment::CenterRight) \
            ->setSize(GuiElement::GuiSizeMax, 120.0f); \
        auto ui = new GuiDoorVectorTweak(row); \
        ui->update_func = [this]() -> std::vector<InternalRooms::Door> { \
            auto v = entity.getComponent<COMPONENT>(); \
            if (v) return v->VALUE; \
            return {}; \
        }; \
        ui->on_add = [this](const InternalRooms::Door& door) { \
            auto v = entity.getComponent<COMPONENT>(); \
            if (v) { \
                v->VALUE.push_back(door); \
                v->VALUE##_dirty = true; \
            } \
        }; \
        ui->on_remove = [this](int index) { \
            auto v = entity.getComponent<COMPONENT>(); \
            if (v && index >= 0 && index < static_cast<int>(v->VALUE.size())) { \
                v->VALUE.erase(v->VALUE.begin() + index); \
                v->VALUE##_dirty = true; \
            } \
        }; \
    } while(0)

static string damageTypeToString(DamageType t)
{
    switch(t)
    {
    case DamageType::Energy: return tr("damage_type", "Energy");
    case DamageType::Kinetic: return tr("damage_type", "Kinetic");
    case DamageType::EMP: return tr("damage_type", "EMP");
    default: return "?";
    }
}

static string getMissileMountStateString(MissileTubes::MountPoint::State state)
{
    switch(state)
    {
    case MissileTubes::MountPoint::State::Empty: return tr("tube_state", "Empty");
    case MissileTubes::MountPoint::State::Loading: return tr("tube_state", "Loading");
    case MissileTubes::MountPoint::State::Loaded: return tr("tube_state", "Loaded");
    case MissileTubes::MountPoint::State::Unloading: return tr("tube_state", "Unloading");
    case MissileTubes::MountPoint::State::Firing: return tr("tube_state", "Firing");
    }
    return "?";
}

static string getCommsTransmitterStateString(CommsTransmitter::State state)
{
    switch(state)
    {
    case CommsTransmitter::State::Inactive: return tr("comms_state", "Inactive");
    case CommsTransmitter::State::OpeningChannel: return tr("comms_state", "Opening channel");
    case CommsTransmitter::State::BeingHailed: return tr("comms_state", "Being hailed");
    case CommsTransmitter::State::BeingHailedByGM: return tr("comms_state", "Being hailed by GM");
    case CommsTransmitter::State::ChannelOpen: return tr("comms_state", "Channel open");
    case CommsTransmitter::State::ChannelOpenPlayer: return tr("comms_state", "Channel open (player)");
    case CommsTransmitter::State::ChannelOpenGM: return tr("comms_state", "Channel open (GM)");
    case CommsTransmitter::State::ChannelFailed: return tr("comms_state", "Channel failed");
    case CommsTransmitter::State::ChannelBroken: return tr("comms_state", "Channel broken");
    case CommsTransmitter::State::ChannelClosed: return tr("comms_state", "Channel closed");
    }
    return "?";
}

static string physicsTypeToString(sp::Physics::Type type)
{
    switch(type)
    {
    case sp::Physics::Type::Sensor: return tr("physics_type", "Sensor");
    case sp::Physics::Type::Dynamic: return tr("physics_type", "Dynamic");
    case sp::Physics::Type::Static: return tr("physics_type", "Static");
    }
    return "?";
}

static string physicsShapeToString(sp::Physics::Shape shape)
{
    switch(shape)
    {
    case sp::Physics::Shape::Circle: return tr("physics_shape", "Circle");
    case sp::Physics::Shape::Rectangle: return tr("physics_shape", "Rectangle");
    }
    return "?";
}

static string mainScreenSettingToLocaleString(MainScreenSetting setting)
{
    switch(setting)
    {
    case MainScreenSetting::Front: return tr("main_screen", "Front");
    case MainScreenSetting::Back: return tr("main_screen", "Back");
    case MainScreenSetting::Left: return tr("main_screen", "Left");
    case MainScreenSetting::Right: return tr("main_screen", "Right");
    case MainScreenSetting::Target: return tr("main_screen", "Target");
    case MainScreenSetting::Tactical: return tr("main_screen", "Tactical");
    case MainScreenSetting::LongRange: return tr("main_screen", "Long range");
    default: return "?";
    }
}

static string mainScreenOverlayToLocaleString(MainScreenOverlay overlay)
{
    switch(overlay)
    {
    case MainScreenOverlay::HideComms: return tr("main_screen", "Hide comms");
    case MainScreenOverlay::ShowComms: return tr("main_screen", "Show comms");
    default: return "?";
    }
}

GuiEntityTweak::GuiEntityTweak(GuiContainer* owner)
: GuiPanel(owner, "GM_TWEAK_DIALOG")
{
    setPosition(0, -100, sp::Alignment::BottomCenter);
    setSize(1000, 700);
    setAttribute("padding", "20");

    content = new GuiElement(this, "GM_TWEAK_DIALOG_CONTENT");
    content
        ->setSize(GuiElement::GuiSizeMax,GuiElement::GuiSizeMax)
        ->setAttribute("layout", "horizontal");

    GuiListbox* list = new GuiListbox(content, "", [this](int index, string value)
    {
        for(GuiTweakPage* page : pages)
            page->hide();
        pages[index]->show();
    });

    list->setSize(300.0f, GuiElement::GuiSizeMax);
    list->setPosition(0.0f, 0.0f, sp::Alignment::TopLeft);

    GuiTweakPage* new_page;
    GuiVectorTweak* vector_selector;

    // Transform component, custom implementation since it uses functions
    // instead of direct access to members
    ADD_PAGE(tr("tweak-tab", "Transform"), sp::Transform);
    {
        // Position as vec2 widget
        auto row = new GuiElement(new_page->tweaks, "");
        row
            ->setSize(GuiElement::GuiSizeMax, 30.0f)
            ->setAttribute("layout", "horizontal");
        auto label = new GuiLabel(row, "", tr("tweak-text", "Position:"), 20.0f);
        label
            ->setAlignment(sp::Alignment::CenterRight)
            ->setSize(GuiElement::GuiSizeMax, 30.0f);
        auto ui = new GuiVec2Tweak(row);
        ui->update_func = [this, ui]() -> glm::vec2 {
            if (auto t = entity.getComponent<sp::Transform>())
                return t->getPosition();
            // Component doesn't exist, return current widget values to preserve user input
            return glm::vec2(
                ui->x_input->getText().toFloat(),
                ui->y_input->getText().toFloat()
            );
        };
        ui->callback = [this](glm::vec2 value) {
            if (auto t = entity.getComponent<sp::Transform>())
                t->setPosition(value);
        };
        // Register apply function to initialize from UI when component is created
        new_page->apply_functions.push_back([this, ui]() {
            string x_text = ui->x_input->getText();
            string y_text = ui->y_input->getText();
            if (!x_text.empty() || !y_text.empty()) {
                if (auto t = entity.getComponent<sp::Transform>()) {
                    glm::vec2 pos = t->getPosition();
                    if (!x_text.empty()) pos.x = x_text.toFloat();
                    if (!y_text.empty()) pos.y = y_text.toFloat();
                    t->setPosition(pos);
                }
            }
        });
    }
    {
        // Rotation slider
        auto row = new GuiElement(new_page->tweaks, "");
        row
            ->setSize(GuiElement::GuiSizeMax, 30.0f)
            ->setAttribute("layout", "horizontal");
        auto label = new GuiLabel(row, "", tr("tweak-text", "Rotation:"), 20.0f);
        label
            ->setAlignment(sp::Alignment::CenterRight)
            ->setSize(GuiElement::GuiSizeMax, 30.0f);
        auto ui = new GuiSliderTweak(row, "", 0.0f, 360.0f, 0.0f,
            [this](float value)
            {
                if (auto t = entity.getComponent<sp::Transform>())
                    t->setRotation(normalizeAngle(value));
            }
        );
        ui->update_func = [this, ui]() -> float {
            if (auto t = entity.getComponent<sp::Transform>())
            {
                float rotation = normalizeAngle(t->getRotation());
                if (rotation != t->getRotation())
                    t->setRotation(rotation);
                return rotation;
            }
            // Component doesn't exist, return current widget value to preserve user input
            return normalizeAngle(ui->value_entry->getText().toFloat());
        };
        // Register apply function to initialize from UI when component is created
        new_page->apply_functions.push_back([this, ui]() {
            string rot_text = ui->value_entry->getText();
            if (!rot_text.empty()) {
                if (auto t = entity.getComponent<sp::Transform>())
                    t->setRotation(normalizeAngle(rot_text.toFloat()));
            }
        });
    }

    // Physics component
    ADD_PAGE(tr("tweak-tab", "Physics"), sp::Physics);
    {
        auto row = new GuiElement(new_page->tweaks, "");
        row
            ->setSize(GuiElement::GuiSizeMax, 30.0f)
            ->setAttribute("layout", "horizontal");
        auto label = new GuiLabel(row, "", tr("tweak-text", "Type:"), 20.0f);
        label
            ->setAlignment(sp::Alignment::CenterRight)
            ->setSize(GuiElement::GuiSizeMax, 30.0f);
        auto ui = new GuiSelectorTweak(row, "PHYSICS_TYPE", [this](int index, string value) {
            if (auto v = entity.getComponent<sp::Physics>())
                v->setType(static_cast<sp::Physics::Type>(index));
        });
        for (int i = 0; i <= 2; i++)
            ui->addEntry(physicsTypeToString(static_cast<sp::Physics::Type>(i)), string(i));
        ui->update_func = [this]() -> int {
            auto v = entity.getComponent<sp::Physics>();
            return v ? static_cast<int>(v->getType()) : 0;
        };
    }
    {
        auto row = new GuiElement(new_page->tweaks, "");
        row
            ->setSize(GuiElement::GuiSizeMax, 30.0f)
            ->setAttribute("layout", "horizontal");
        auto label = new GuiLabel(row, "", tr("tweak-text", "Shape:"), 20.0f);
        label
            ->setAlignment(sp::Alignment::CenterRight)
            ->setSize(GuiElement::GuiSizeMax, 30.0f);
        auto ui = new GuiSelectorTweak(row, "PHYSICS_SHAPE", [this](int index, string value) {
            if (auto v = entity.getComponent<sp::Physics>())
            {
                auto type = v->getType();
                auto size = v->getSize();
                if (index == 0) v->setCircle(type, size.x);
                else v->setRectangle(type, size);
            }
        });
        for (int i = 0; i <= 1; i++)
            ui->addEntry(physicsShapeToString(static_cast<sp::Physics::Shape>(i)), string(i));
        ui->update_func = [this]() -> int {
            auto v = entity.getComponent<sp::Physics>();
            return v ? static_cast<int>(v->getShape()) : 0;
        };
    }
    {
        auto row = new GuiElement(new_page->tweaks, "");
        row
            ->setSize(GuiElement::GuiSizeMax, 30.0f)
            ->setAttribute("layout", "horizontal");
        auto label = new GuiLabel(row, "", tr("tweak-text", "Size (W x H):"), 20.0f);
        label
            ->setAlignment(sp::Alignment::CenterRight)
            ->setSize(GuiElement::GuiSizeMax, 30.0f);
        auto w_ui = new GuiTextTweak(row);
        w_ui->update_func = [this]() -> string { auto v = entity.getComponent<sp::Physics>(); if (v) return string(v->getSize().x, 1); return ""; };
        w_ui->callback([this](string text) {
            if (auto v = entity.getComponent<sp::Physics>())
            {
                auto size = v->getSize();
                size.x = text.toFloat();
                v->setRectangle(v->getType(), size);
            }
        });
        auto h_ui = new GuiTextTweak(row);
        h_ui->update_func = [this]() -> string { auto v = entity.getComponent<sp::Physics>(); if (v) return string(v->getSize().y, 1); return ""; };
        h_ui->callback([this](string text) {
            if (auto v = entity.getComponent<sp::Physics>())
            {
                auto size = v->getSize();
                size.y = text.toFloat();
                v->setRectangle(v->getType(), size);
            }
        });
    }
    {
        auto row = new GuiElement(new_page->tweaks, "");
        row
            ->setSize(GuiElement::GuiSizeMax, 30.0f)
            ->setAttribute("layout", "horizontal");
        auto label = new GuiLabel(row, "", tr("tweak-text", "Velocity:"), 20.0f);
        label
            ->setAlignment(sp::Alignment::CenterRight)
            ->setSize(GuiElement::GuiSizeMax, 30.0f);
        auto ui = new GuiVec2Tweak(row);
        ui->update_func = [this]() -> glm::vec2 { auto v = entity.getComponent<sp::Physics>(); return v ? v->getVelocity() : glm::vec2(0.0f, 0.0f); };
        ui->callback = [this](glm::vec2 val) { if (auto v = entity.getComponent<sp::Physics>()) v->setVelocity(val); };
    }
    {
        auto row = new GuiElement(new_page->tweaks, "");
        row
            ->setSize(GuiElement::GuiSizeMax, 30.0f)
            ->setAttribute("layout", "horizontal");
        auto label = new GuiLabel(row, "", tr("tweak-text", "Angular velocity:"), 20.0f);
        label
            ->setAlignment(sp::Alignment::CenterRight)
            ->setSize(GuiElement::GuiSizeMax, 30.0f);
        auto ui = new GuiTextTweak(row);
        ui->update_func = [this]() -> string { auto v = entity.getComponent<sp::Physics>(); if (v) return string(v->getAngularVelocity(), 3); return ""; };
        ui->callback([this](string text) { if (auto v = entity.getComponent<sp::Physics>()) v->setAngularVelocity(text.toFloat()); });
    }

    ADD_PAGE(tr("tweak-tab", "Callsign"), CallSign);
    ADD_TEXT_TWEAK(tr("tweak-text", "Callsign:"), CallSign, callsign);

    ADD_PAGE(tr("tweak-tab", "Type name"), TypeName);
    ADD_TEXT_TWEAK(tr("tweak-text", "Type name:"), TypeName, type_name);
    ADD_TEXT_TWEAK(tr("tweak-text", "Localized:"), TypeName, localized);

    ADD_PAGE(tr("tweak-tab", "Coolant"), Coolant);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Max:"), Coolant, max);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Max per system:"), Coolant, max_coolant_per_system);
    ADD_BOOL_TWEAK(tr("tweak-text", "Auto levels"), Coolant, auto_levels);

    ADD_PAGE(tr("tweak-tab", "Hull"), Hull);
    ADD_VALUE_MAX_TWEAK(tr("tweak-text", "Hull:"), Hull, current, max);
    ADD_BOOL_TWEAK(tr("tweak-text", "Allow destruction"), Hull, allow_destruction);
    ADD_NUM_BAR_TWEAK(tr("tweak-text", "Damage indicator:"), Hull, 0.0f, 1.5f, damage_indicator);
    ADD_LABEL(tr("tweak-text", "Damage types that can damage this hull"));
    ADD_TOGGLE_MASK_TWEAK(tr("tweak-text", "Energy damage"), Hull, damaged_by_flags, (1 << static_cast<int>(DamageType::Energy)));
    ADD_TOGGLE_MASK_TWEAK(tr("tweak-text", "Kinetic damage"), Hull, damaged_by_flags, (1 << static_cast<int>(DamageType::Kinetic)));
    ADD_TOGGLE_MASK_TWEAK(tr("tweak-text", "EMP damage"), Hull, damaged_by_flags, (1 << static_cast<int>(DamageType::EMP)));

    ADD_PAGE(tr("tweak-tab", "Impulse engine"), ImpulseEngine);
    ADD_TEXT_TWEAK(tr("tweak-text", "Sound:"), ImpulseEngine, sound);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Speed forward:"), ImpulseEngine, max_speed_forward);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Speed reverse:"), ImpulseEngine, max_speed_reverse);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Acceleration forward:"), ImpulseEngine, acceleration_forward);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Acceleration reverse:"), ImpulseEngine, acceleration_reverse);
    ADD_NUM_BAR_TWEAK(tr("tweak-text", "Actual speed:"), ImpulseEngine, -1.0f, 1.0f, actual);
    ADD_LABEL(tr("tweak-text", "Impulse commands"));
    {
        auto row = new GuiElement(new_page->tweaks, "");
        row
            ->setSize(GuiElement::GuiSizeMax, 30.0f)
            ->setAttribute("layout", "horizontal");
        auto label = new GuiLabel(row, "", tr("tweak-text", "Impulse speed:"), 20);
        label
            ->setAlignment(sp::Alignment::CenterRight)
            ->setSize(GuiElement::GuiSizeMax, 30.0f);
        auto ui = new GuiSliderTweak(row, "", -1.0f, 1.0f, 0.0f, [this](float value) {
            auto v = entity.getComponent<ImpulseEngine>();
            if (v) v->request = value;
        });
        ui->addSnapValue(-1.0f, 0.1f);
        ui->addSnapValue(0.0f, 0.1f);
        ui->addSnapValue(1.0f, 0.1f);
        ui->update_func = [this, ui]() -> float {
            auto v = entity.getComponent<ImpulseEngine>();
            if (v) return v->request;
            return ui->value_entry->getText().toFloat();
        };
    }
    ADD_LABEL(tr("tweak-text", "Impulse engine system"));
    ADD_SHIP_SYSTEM_TWEAK(ImpulseEngine);

    ADD_PAGE(tr("tweak-tab", "Maneuvering thrusters"), ManeuveringThrusters);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Rotational speed:"), ManeuveringThrusters, speed);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Rotation request:"), ManeuveringThrusters, rotation_request);
    ADD_LABEL(tr("tweak-text", "Heading control"));
    {
        auto row = new GuiElement(new_page->tweaks, "");
        row
            ->setSize(GuiElement::GuiSizeMax, 30.0f)
            ->setAttribute("layout", "horizontal");
        auto label = new GuiLabel(row, "", tr("tweak-text", "Target heading:"), 20.0f);
        label
            ->setAlignment(sp::Alignment::CenterRight)
            ->setSize(GuiElement::GuiSizeMax, 30.0f);
        auto ui = new GuiSliderTweak(row, "", 0.0f, 360.0f, 0.0f, [this](float player_heading) {
            auto v = entity.getComponent<ManeuveringThrusters>();
            if (v) {
                // Convert player heading to internal heading (player - 90)
                float internal_heading = player_heading - 90.0f;
                if (internal_heading < 0.0f) internal_heading += 360.0f;
                v->target = internal_heading;
            }
        });
        ui->update_func = [this, ui]() -> float {
            auto v = entity.getComponent<ManeuveringThrusters>();
            if (v && v->target != std::numeric_limits<float>::min()) {
                // Convert internal heading to player heading (internal + 90)
                return normalizeAngle(v->target + 90.0f);
            }
            return ui->value_entry->getText().toFloat();
        };
    }
    ADD_LABEL(tr("tweak-text", "Maneuvering thrusters system"));
    ADD_SHIP_SYSTEM_TWEAK(ManeuveringThrusters);

    ADD_PAGE(tr("tweak-tab", "Combat thrusters"), CombatManeuveringThrusters);
    ADD_NUM_SLIDER_TWEAK(tr("tweak-text", "Charge available:"), CombatManeuveringThrusters, 0.0f, 1.0f, charge);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Seconds to full recharge from 0:"), CombatManeuveringThrusters, charge_time);
    ADD_LABEL(tr("tweak-text", "Boost"));
    ADD_NUM_SLIDER_TWEAK(tr("tweak-text", "Boost request:"), CombatManeuveringThrusters, 0.0f, 1.0f, boost.request);
    ADD_NUM_BAR_TWEAK(tr("tweak-text", "Boost active:"), CombatManeuveringThrusters, 0.0f, 1.0f, boost.active);
    ADD_NUM_SLIDER_TWEAK(tr("tweak-text", "Boost speed:"), CombatManeuveringThrusters, 0.0f, 1000.0f, boost.speed);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Boost max time:"), CombatManeuveringThrusters, boost.max_time);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Boost heat/sec:"), CombatManeuveringThrusters, boost.heat_per_second);
    ADD_LABEL(tr("tweak-text", "Strafe"));
    ADD_NUM_SLIDER_TWEAK_DETENT(tr("tweak-text", "Strafe request:"), CombatManeuveringThrusters, -1.0f, 1.0f, strafe.request, 0.0f, 0.1f);
    ADD_NUM_BAR_TWEAK(tr("tweak-text", "Strafe active:"), CombatManeuveringThrusters, -1.0f, 1.0f, strafe.active);
    ADD_NUM_SLIDER_TWEAK(tr("tweak-text", "Strafe speed:"), CombatManeuveringThrusters, 0.0f, 1000.0f, strafe.speed);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Strafe max time:"), CombatManeuveringThrusters, strafe.max_time);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Strafe heat/sec:"), CombatManeuveringThrusters, strafe.heat_per_second);

    ADD_PAGE(tr("tweak-tab", "Beam system"), BeamWeaponSys);
    {
        auto row = new GuiElement(new_page->tweaks, "");
        row
            ->setSize(GuiElement::GuiSizeMax, 30.0f)
            ->setAttribute("layout", "horizontal");
        auto label = new GuiLabel(row, "", tr("tweak-text", "Frequency:"), 20.0f);
        label
            ->setAlignment(sp::Alignment::CenterRight)
            ->setSize(GuiElement::GuiSizeMax, 30.0f);
        auto ui = new GuiSelectorTweak(row, "BEAM_FREQUENCY", [this](int index, string value) {
            if (auto v = entity.getComponent<BeamWeaponSys>()) v->setFrequency(index);
        });
        for (int n = 0; n <= BeamWeaponSys::max_frequency; n++)
            ui->addEntry(frequencyToString(n), string(n));
        ui->update_func = [this]() -> int {
            auto v = entity.getComponent<BeamWeaponSys>();
            return v ? v->frequency : 0;
        };
    }
    ADD_ENUM_TWEAK(tr("tweak-text", "System target:"), BeamWeaponSys, system_target, -1, static_cast<int>(ShipSystem::Type::COUNT) - 1, getLocaleSystemName);
    ADD_LABEL(tr("tweak-text", "Beam weapons system"));
    ADD_SHIP_SYSTEM_TWEAK(BeamWeaponSys);

    ADD_PAGE(tr("tweak-tab", "Beam mounts"), BeamWeaponSys);
    ADD_VECTOR(tr("tweak-vector", "Mount"), BeamWeaponSys, mounts);
    ADD_VECTOR_VEC3_TWEAK(tr("tweak-text", "Position:"), BeamWeaponSys, mounts, position);
    ADD_VECTOR_ANGLE_SLIDER_TWEAK(tr("tweak-text", "Arc:"), BeamWeaponSys, mounts, arc);
    ADD_VECTOR_ANGLE_SLIDER_TWEAK(tr("tweak-text", "Direction:"), BeamWeaponSys, mounts, direction);
    ADD_VECTOR_NUM_SLIDER_TWEAK(tr("tweak-text", "Range:"), BeamWeaponSys, mounts, 1.0f, 5000.0f, range);
    ADD_VECTOR_NUM_TEXT_TWEAK(tr("tweak-text", "Cycle time:"), BeamWeaponSys, mounts, cycle_time);
    ADD_VECTOR_NUM_TEXT_TWEAK(tr("tweak-text", "Damage:"), BeamWeaponSys, mounts, damage);
    ADD_VECTOR_NUM_TEXT_TWEAK(tr("tweak-text", "Energy per beam fire:"), BeamWeaponSys, mounts, energy_per_beam_fire);
    ADD_VECTOR_NUM_TEXT_TWEAK(tr("tweak-text", "Heat per beam fire:"), BeamWeaponSys, mounts, heat_per_beam_fire);
    ADD_VECTOR_ANGLE_SLIDER_TWEAK(tr("tweak-text", "Turret arc:"), BeamWeaponSys, mounts, turret_arc);
    ADD_VECTOR_ANGLE_SLIDER_TWEAK(tr("tweak-text", "Turret direction:"), BeamWeaponSys, mounts, turret_direction);
    ADD_VECTOR_NUM_TEXT_TWEAK(tr("tweak-text", "Turret rotation rate:"), BeamWeaponSys, mounts, turret_rotation_rate);
    ADD_VECTOR_COLOR_TWEAK(tr("tweak-text", "Arc color:"), BeamWeaponSys, mounts, arc_color);
    ADD_VECTOR_COLOR_TWEAK(tr("tweak-text", "Firing arc color:"), BeamWeaponSys, mounts, arc_color_fire);
    ADD_VECTOR_ENUM_TWEAK_FIXED(tr("tweak-text", "Damage type:"), BeamWeaponSys, mounts, damage_type, static_cast<int>(DamageType::Energy), static_cast<int>(DamageType::EMP), damageTypeToString);
    ADD_VECTOR_READONLY_LABEL_TWEAK(tr("tweak-text", "Cooldown:"), BeamWeaponSys, mounts, cooldown);
    ADD_VECTOR_TEXT_TWEAK(tr("tweak-text", "Texture:"), BeamWeaponSys, mounts, texture);

    ADD_PAGE(tr("tweak-tab", "Missile system"), MissileTubes);
    ADD_LABEL(tr("tweak-text", "Weapon stores and capacity"));
    ADD_VALUE_MAX_INT_TWEAK(tr("tweak-text", "Homing:"), MissileTubes, storage[MW_Homing], storage_max[MW_Homing]);
    ADD_VALUE_MAX_INT_TWEAK(tr("tweak-text", "Nuke:"), MissileTubes, storage[MW_Nuke], storage_max[MW_Nuke]);
    ADD_VALUE_MAX_INT_TWEAK(tr("tweak-text", "EMP:"), MissileTubes, storage[MW_EMP], storage_max[MW_EMP]);
    ADD_VALUE_MAX_INT_TWEAK(tr("tweak-text", "HVLI:"), MissileTubes, storage[MW_HVLI], storage_max[MW_HVLI]);
    ADD_VALUE_MAX_INT_TWEAK(tr("tweak-text", "Mines:"), MissileTubes, storage[MW_Mine], storage_max[MW_Mine]);
    ADD_LABEL(tr("tweak-text", "Missile weapons system"));
    ADD_SHIP_SYSTEM_TWEAK(MissileTubes);

    ADD_PAGE(tr("tweak-tab", "Missile mounts"), MissileTubes);
    ADD_VECTOR(tr("tweak-vector", "Mount"), MissileTubes, mounts);
    ADD_VECTOR_VEC3_TWEAK(tr("tweak-text", "Position:"), MissileTubes, mounts, position);
    ADD_VECTOR_ANGLE_SLIDER_TWEAK(tr("tweak-text", "Direction:"), MissileTubes, mounts, direction);
    ADD_VECTOR_NUM_TEXT_TWEAK(tr("tweak-text", "Load time:"), MissileTubes, mounts, load_time);
    ADD_VECTOR_ENUM_TWEAK(tr("tweak-text", "Size:"), MissileTubes, mounts, size, MS_Small, MS_Large, getMissileSizeString);
    ADD_VECTOR_ENUM_TWEAK_FIXED(tr("tweak-text", "Loaded type:"), MissileTubes, mounts, type_loaded, static_cast<int>(MW_None), static_cast<int>(MW_HVLI), getLocaleMissileWeaponName);
    ADD_VECTOR_ENUM_TWEAK_FIXED(tr("tweak-text", "State:"), MissileTubes, mounts, state, 0, 4, getMissileMountStateString);
    ADD_VECTOR_NUM_BAR_TWEAK(tr("tweak-text", "Time to completion (sec.)"), MissileTubes, mounts, 0.0f, load_time, delay);
    ADD_VECTOR_READONLY_INT_TWEAK(tr("tweak-text", "Barrage count remaining:"), MissileTubes, mounts, fire_count);
    ADD_VECTOR_TOGGLE_MASK_TWEAK(tr("tweak-text", "Allow homing"), MissileTubes, mounts, type_allowed_mask, 1 << MW_Homing);
    ADD_VECTOR_TOGGLE_MASK_TWEAK(tr("tweak-text", "Allow nuke"), MissileTubes, mounts, type_allowed_mask, 1 << MW_Nuke);
    ADD_VECTOR_TOGGLE_MASK_TWEAK(tr("tweak-text", "Allow mine"), MissileTubes, mounts, type_allowed_mask, 1 << MW_Mine);
    ADD_VECTOR_TOGGLE_MASK_TWEAK(tr("tweak-text", "Allow EMP"), MissileTubes, mounts, type_allowed_mask, 1 << MW_EMP);
    ADD_VECTOR_TOGGLE_MASK_TWEAK(tr("tweak-text", "Allow HVLI"), MissileTubes, mounts, type_allowed_mask, 1 << MW_HVLI);

    ADD_PAGE(tr("tweak-tab", "Shields"), Shields);
    ADD_BOOL_TWEAK(tr("tweak-text", "Activate shields"), Shields, active);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Seconds required to recalibrate:"), Shields, calibration_time);
    // ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Calibration delay:"), Shields, calibration_delay);
    ADD_NUM_BAR_TWEAK(tr("tweak-text", "Remaining recalibration time (sec.):"), Shields, 0.0f, 30.0f, calibration_delay);
    { // Frequency tweak
        auto row = new GuiElement(new_page->tweaks, "");
        row
            ->setSize(GuiElement::GuiSizeMax, 30.0f)
            ->setAttribute("layout", "horizontal");

        auto label = new GuiLabel(row, "", tr("tweak-text", "Shields frequency:"), 20.0f);
        label
            ->setAlignment(sp::Alignment::CenterRight)
            ->setSize(GuiElement::GuiSizeMax, 30.0f);

        auto ui = new GuiSelectorTweak(row, "SHIELD_FREQUENCY",
            [this](int index, string value)
            {
                if (auto v = entity.getComponent<Shields>())
                    v->frequency = index == 0 ? -1 : index - 1;
            }
        );
        ui->addEntry(tr("tweak-text", "None"), "-1");
        for (int n = 0; n <= BeamWeaponSys::max_frequency; n++)
            ui->addEntry(frequencyToString(n), string(n));
        ui->update_func = [this]() -> int
        {
            auto v = entity.getComponent<Shields>();
            return v && v->frequency >= 0 ? v->frequency + 1 : 0;
        };
    }
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Energy use per second:"), Shields, energy_use_per_second);
    ADD_VECTOR(tr("tweak-vector", "Shield segments"), Shields, entries);
    ADD_VECTOR_VALUE_MAX_TWEAK(tr("tweak-text", "Level:"), Shields, entries, level, max);
    // ADD_VECTOR_NUM_TEXT_TWEAK(tr("tweak-text", "Hit effect:"), Shields, entries, hit_effect);
    ADD_LABEL(tr("tweak-text", "Front shield system"));
    ADD_SHIP_SYSTEM_TWEAK_MEMBER(Shields, front_system);
    ADD_LABEL(tr("tweak-text", "Rear shield system (2+ segments only)"));
    ADD_SHIP_SYSTEM_TWEAK_MEMBER(Shields, rear_system);

    ADD_PAGE(tr("tweak-tab", "Warp drive"), WarpDrive);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Charge time:"), WarpDrive, charge_time);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Discharge time:"), WarpDrive, decharge_time);
    ADD_INT_TEXT_TWEAK(tr("tweak-text", "Max level:"), WarpDrive, max_level);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Speed per warp factor:"), WarpDrive, speed_per_level);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Heat per warp factor:"), WarpDrive, heat_per_warp);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Energy per warp factor per second:"), WarpDrive, energy_warp_per_second);
    ADD_NUM_BAR_TWEAK(tr("tweak-text", "Current warp factor:"), WarpDrive, 0.0f, 4.0f, current);
    ADD_LABEL(tr("tweak-text", "Warp drive system"));
    ADD_SHIP_SYSTEM_TWEAK(WarpDrive);
    ADD_LABEL(tr("tweak-text", "Warp commands"));
    {
        auto row = new GuiElement(new_page->tweaks, "");
        row
            ->setSize(GuiElement::GuiSizeMax, 30.0f)
            ->setAttribute("layout", "horizontal");
        auto label = new GuiLabel(row, "", tr("tweak-text", "Warp factor:"), 20);
        label
            ->setAlignment(sp::Alignment::CenterRight)
            ->setSize(GuiElement::GuiSizeMax, 30.0f);
        auto ui = new GuiSliderTweak(row, "", 0, 4, 0, [this](float value) {
            auto v = entity.getComponent<WarpDrive>();
            if (v) v->request = static_cast<int>(value);
        });
        for (int i = 0; i <= 4; i++)
            ui->addSnapValue(static_cast<float>(i), 0.5f);
        ui->addOverlay(0u, 20.0f);
        ui->update_func = [this, ui]() -> float {
            auto v = entity.getComponent<WarpDrive>();
            if (v) return static_cast<float>(v->request);
            return ui->value_entry->getText().toFloat();
        };
    }

    ADD_PAGE(tr("tweak-tab", "Jump drive"), JumpDrive);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Default recharge period from 0 to full (sec.):"), JumpDrive, charge_time);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Energy consumed per U:"), JumpDrive, energy_per_km_charge);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Heat added to system per jump:"), JumpDrive, heat_per_jump);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Default period until jump (sec.):"), JumpDrive, activation_delay);
    ADD_VALUE_MAX_TWEAK(tr("tweak-text", "Distance min/max:"), JumpDrive, min_distance, max_distance);
    {
        auto row = new GuiElement(new_page->tweaks, "");
        row
            ->setSize(GuiElement::GuiSizeMax, 30.0f)
            ->setAttribute("layout", "horizontal");
        auto label = new GuiLabel(row, "", tr("tweak-text", "Charge:"), 20.0f);
        label
            ->setAlignment(sp::Alignment::CenterRight)
            ->setSize(GuiElement::GuiSizeMax, 30.0f);
        auto ui = new GuiSliderTweak(row, "", 5000.0f, 50000.0f, 0.0f, [this](float value) {
            if (auto v = entity.getComponent<JumpDrive>())
                v->charge = value;
        });
        ui->addOverlay(0u, 20.0f);
        ui->update_func = [this, ui]() -> float {
            if (auto v = entity.getComponent<JumpDrive>())
            {
                // Update slider range based on component's min/max distance
                ui->slider->setRange(0.0f, v->max_distance);
                return v->charge;
            }
            return ui->value_entry->getText().toFloat();
        };
        new_page->apply_functions.push_back([this, ui]() {
            string text = ui->value_entry->getText();
            if (!text.empty())
            {
                if (auto v = entity.getComponent<JumpDrive>())
                    v->charge = text.toFloat();
            }
        });
    }
    ADD_LABEL(tr("tweak-text", "Jump drive system"));
    ADD_SHIP_SYSTEM_TWEAK(JumpDrive);
    ADD_LABEL(tr("tweak-text", "Jump commands"));
    {
        auto row = new GuiElement(new_page->tweaks, "");
        row
            ->setSize(GuiElement::GuiSizeMax, 30.0f)
            ->setAttribute("layout", "horizontal");

        auto label = new GuiLabel(row, "", tr("tweak-text", "Jump distance:"), 20.0f);
        label
            ->setAlignment(sp::Alignment::CenterRight)
            ->setSize(GuiElement::GuiSizeMax, 30.0f);

        auto ui = new GuiSliderTweak(row, "", 5000.0f, 50000.0f, 0.0f, [this](float value)
        {
            if (auto v = entity.getComponent<JumpDrive>())
                v->distance = value;
        });
        ui->addOverlay(0u, 20.0f);
        ui->update_func = [this, ui]() -> float {
            // Update slider range based on component's min/max distance
            if (auto v = entity.getComponent<JumpDrive>())
            {
                ui->slider->setRange(v->min_distance, v->max_distance);
                return v->distance;
            }

            return ui->value_entry->getText().toFloat();
        };
    }
    {
        auto row = new GuiElement(new_page->tweaks, "");
        row
            ->setSize(GuiElement::GuiSizeMax, 30.0f)
            ->setAttribute("layout", "horizontal");

        auto label = new GuiLabel(row, "", tr("tweak-text", "Seconds to jump:"), 20.0f);
        label
            ->setAlignment(sp::Alignment::CenterRight)
            ->setSize(GuiElement::GuiSizeMax, 30.0f);

        new GuiJumpCountdownDisplay(row, entity);
    }
    {
        auto row = new GuiElement(new_page->tweaks, "");
        row
            ->setSize(GuiElement::GuiSizeMax, 30.0f)
            ->setAttribute("layout", "horizontal");

        (new GuiButton(row, "", tr("tweak-button", "Initiate jump"), [this]()
        {
            if (auto v = entity.getComponent<JumpDrive>())
                v->delay = v->activation_delay;
        }))
            ->setTextSize(20.0f)
            ->setSize(GuiElement::GuiSizeMax, 30.0f);

        (new GuiButton(row, "", tr("tweak-button", "Abort jump"), [this]()
        {
            if (auto v = entity.getComponent<JumpDrive>())
                v->delay = 0.0f;
        }))
            ->setTextSize(20.0f)
            ->setSize(GuiElement::GuiSizeMax, 30.0f);
    }
    ADD_READONLY_LABEL_TWEAK(tr("tweak-text", "Delay:"), JumpDrive, delay);
    ADD_NUM_BAR_TWEAK(tr("tweak-text", "Just jumped:"), JumpDrive, 0.0f, 10.0f, just_jumped);

    // Orbit component, allows entities to orbit around a target or fixed point
    ADD_PAGE(tr("tweak-tab", "Orbit"), Orbit);
    ADD_ENTITY_TWEAK(tr("tweak-text", "Orbit center target:"), Orbit, target);
    ADD_VECTOR2_TWEAK(tr("tweak-text", "Orbit center coordinates:"), Orbit, center);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Orbit distance:"), Orbit, distance);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Orbit period (seconds):"), Orbit, time);

    // Faction component, assigns entity to a faction
    // Redundant with GM screen faction selector, but this allows addition/removal
    // of the component itself
    ADD_PAGE(tr("tweak-tab", "Faction"), Faction);
    ADD_FACTION_SELECTOR_TWEAK(tr("tweak-text", "Faction:"), Faction, entity);

    // Spin component, makes entity rotate continuously
    ADD_PAGE(tr("tweak-tab", "Spin"), Spin);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Rotation rate (degrees/second):"), Spin, rate);

    // LifeTime component, entity expires after lifetime seconds
    ADD_PAGE(tr("tweak-tab", "Life time"), LifeTime);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Maximum lifetime (seconds):"), LifeTime, maximum);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Elapsed lifetime (seconds):"), LifeTime, alive_for);

    // WarpJammer component, prevents ships from warping within range
    ADD_PAGE(tr("tweak-tab", "Warp jammer"), WarpJammer);
    ADD_NUM_SLIDER_TWEAK(tr("tweak-text", "Jamming range:"), WarpJammer, 0.0f, 50000.0f, range);

    // Zone component, defines areas with visual effects and properties
    ADD_PAGE(tr("tweak-tab", "Zone"), Zone);
    ADD_COLOR_TWEAK(tr("tweak-text", "Zone color:"), Zone, color);
    ADD_TEXT_TWEAK(tr("tweak-text", "Label:"), Zone, label);
    ADD_VECTOR2_TWEAK(tr("tweak-text", "Label offset:"), Zone, label_offset);
    ADD_TEXT_TWEAK(tr("tweak-text", "Skybox:"), Zone, skybox);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Skybox fade distance:"), Zone, skybox_fade_distance);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Radius:"), Zone, radius);
    ADD_VEC2_VECTOR_TWEAK(tr("tweak-text", "Outline points:"), Zone, outline);

    // Database component, science database entries
    ADD_PAGE(tr("tweak-tab", "Database"), Database);
    ADD_DATABASE_PARENT_TWEAK(tr("tweak-text", "Parent entry:"), Database, parent);
    ADD_TEXT_TWEAK(tr("tweak-text", "Name:"), Database, name);
    ADD_DATABASE_KEYVALUE_TWEAK(tr("tweak-text", "Key-value pairs:"), Database, key_values);
    ADD_MULTILINE_TEXT_TWEAK(tr("tweak-text", "Description:"), Database, description);
    ADD_TEXT_TWEAK(tr("tweak-text", "Image:"), Database, image);

    // MoveTo component, move entity to target location at fixed speed
    ADD_PAGE(tr("tweak-tab", "Move to"), MoveTo);
    ADD_NUM_SLIDER_TWEAK_SCALED(tr("tweak-text", "Speed (U/sec):"), MoveTo, 0.0f, 50000.0f, speed, 0.001f, 3);
    ADD_VECTOR2_TWEAK(tr("tweak-text", "Target position:"), MoveTo, target);

    // AvoidObject component, entity is avoided by pathfinding AI
    ADD_PAGE(tr("tweak-tab", "Avoid object"), AvoidObject);
    ADD_NUM_SLIDER_TWEAK_GS_SCALED(tr("tweak-text", "Avoidance range (U):"), AvoidObject, 0.0f, 50000.0f, getRange, setRange, 0.001f, 3);

    // DelayedAvoidObject component, entity becomes avoidable after delay
    ADD_PAGE(tr("tweak-tab", "Delayed avoid object"), DelayedAvoidObject);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Activation delay (seconds):"), DelayedAvoidObject, delay);
    ADD_NUM_SLIDER_TWEAK_GS_SCALED(tr("tweak-text", "Avoidance range (U):"), DelayedAvoidObject, 0.0f, 50000.0f, getRange, setRange, 0.001f, 3);

    // Target component, entity reference for targeting systems
    ADD_PAGE(tr("tweak-tab", "Target"), Target);
    ADD_ENTITY_TWEAK(tr("tweak-text", "Target entity:"), Target, entity);

    // Sfx component, plays a sound effect once
    ADD_PAGE(tr("tweak-tab", "Sound effect"), Sfx);
    ADD_TEXT_TWEAK(tr("tweak-text", "Sound file:"), Sfx, sound);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Volume:"), Sfx, volume);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Pitch:"), Sfx, pitch);
    ADD_BOOL_TWEAK(tr("tweak-text", "Played"), Sfx, played);

    // InternalRooms component, ship interior layout with rooms and doors
    ADD_PAGE(tr("tweak-tab", "Internal rooms"), InternalRooms);
    ADD_BOOL_TWEAK(tr("tweak-text", "Auto repair"), InternalRooms, auto_repair_enabled);
    ADD_ROOM_VECTOR_TWEAK(tr("tweak-text", "Rooms:"), InternalRooms, rooms);
    ADD_DOOR_VECTOR_TWEAK(tr("tweak-text", "Doors:"), InternalRooms, doors);

    // InternalRepairCrew component, crew member repair and unhack rates
    ADD_PAGE(tr("tweak-tab", "Internal repair crew"), InternalRepairCrew);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Repair per second:"), InternalRepairCrew, repair_per_second);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Unhack per second:"), InternalRepairCrew, unhack_per_second);

    // TODO: InternalCrew component disabled — adding it via GM Tweaks destroys the entity.
    // Needs a different approach before re-enabling.
    // ADD_PAGE(tr("tweak-tab", "Internal crew"), InternalCrew);
    // ADD_ENTITY_TWEAK(tr("tweak-text", "Ship:"), InternalCrew, ship);
    // ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Move speed:"), InternalCrew, move_speed);
    // ADD_VECTOR2_TWEAK(tr("tweak-text", "Position:"), InternalCrew, position);
    // ADD_IVEC2_TWEAK(tr("tweak-text", "Target position:"), InternalCrew, target_position);

    // PickupCallback component, entity that gives items on touch and destroys itself
    ADD_PAGE(tr("tweak-tab", "Pickup"), PickupCallback);
    ADD_BOOL_TWEAK(tr("tweak-text", "Players only"), PickupCallback, player);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Give energy:"), PickupCallback, give_energy);
    ADD_MISSILE_ARRAY_TWEAK(tr("tweak-text", "Give homing:"), PickupCallback, give_missile, MW_Homing);
    ADD_MISSILE_ARRAY_TWEAK(tr("tweak-text", "Give nuke:"), PickupCallback, give_missile, MW_Nuke);
    ADD_MISSILE_ARRAY_TWEAK(tr("tweak-text", "Give mine:"), PickupCallback, give_missile, MW_Mine);
    ADD_MISSILE_ARRAY_TWEAK(tr("tweak-text", "Give EMP:"), PickupCallback, give_missile, MW_EMP);
    ADD_MISSILE_ARRAY_TWEAK(tr("tweak-text", "Give HVLI:"), PickupCallback, give_missile, MW_HVLI);

    // CollisionCallback component, entity that triggers a callback on touch
    ADD_PAGE(tr("tweak-tab", "Collision callback"), CollisionCallback);
    ADD_BOOL_TWEAK(tr("tweak-text", "Activate only on player ship collision"), CollisionCallback, player);

    // DockingBay component, allows other entities to dock with this entity
    ADD_PAGE(tr("tweak-tab", "Docking bay"), DockingBay);
    ADD_STRING_SET_TWEAK(tr("tweak-text", "External dock classes:"), DockingBay, external_dock_classes);
    ADD_STRING_SET_TWEAK(tr("tweak-text", "Internal dock classes:"), DockingBay, internal_dock_classes);
    ADD_LABEL(tr("tweak-text", "Docking bay services"));
    // DockingBay flags, custom toggle tweaks for bitfield
    {
        auto row = new GuiElement(new_page->tweaks, "");
        row
            ->setSize(GuiElement::GuiSizeMax, 30.0f)
            ->setAttribute("layout", "horizontal");
        auto ui = new GuiToggleTweak(row, tr("tweak-text", "Share energy"), [this](bool value)
            {
                if (auto v = entity.getComponent<DockingBay>())
                {
                    if (value) v->flags |= DockingBay::ShareEnergy;
                    else v->flags &= ~DockingBay::ShareEnergy;
                }
            }
        );
        ui->update_func = [this]() -> bool {
            auto v = entity.getComponent<DockingBay>();
            return v && (v->flags & DockingBay::ShareEnergy);
        };
    }
    {
        auto row = new GuiElement(new_page->tweaks, "");
        row
            ->setSize(GuiElement::GuiSizeMax, 30.0f)
            ->setAttribute("layout", "horizontal");
        auto ui = new GuiToggleTweak(row, tr("tweak-text", "Repair hull"), [this](bool value)
            {
                if (auto v = entity.getComponent<DockingBay>())
                {
                    if (value) v->flags |= DockingBay::Repair;
                    else v->flags &= ~DockingBay::Repair;
                }
            }
        );
        ui->update_func = [this]() -> bool {
            auto v = entity.getComponent<DockingBay>();
            return v && (v->flags & DockingBay::Repair);
        };
    }
    {
        auto row = new GuiElement(new_page->tweaks, "");
        row
            ->setSize(GuiElement::GuiSizeMax, 30.0f)
            ->setAttribute("layout", "horizontal");
        auto ui = new GuiToggleTweak(row, tr("tweak-text", "Charge shields"), [this](bool value)
            {
                if (auto v = entity.getComponent<DockingBay>())
                {
                    if (value) v->flags |= DockingBay::ChargeShield;
                    else v->flags &= ~DockingBay::ChargeShield;
                }
            }
        );
        ui->update_func = [this]() -> bool {
            auto v = entity.getComponent<DockingBay>();
            return v && (v->flags & DockingBay::ChargeShield);
        };
    }
    {
        auto row = new GuiElement(new_page->tweaks, "");
        row
            ->setSize(GuiElement::GuiSizeMax, 30.0f)
            ->setAttribute("layout", "horizontal");
        auto ui = new GuiToggleTweak(row, tr("tweak-text", "Restock probes"), [this](bool value)
            {
                if (auto v = entity.getComponent<DockingBay>())
                {
                    if (value) v->flags |= DockingBay::RestockProbes;
                    else v->flags &= ~DockingBay::RestockProbes;
                }
            }
        );
        ui->update_func = [this]() -> bool {
            auto v = entity.getComponent<DockingBay>();
            return v && (v->flags & DockingBay::RestockProbes);
        };
    }
    {
        auto row = new GuiElement(new_page->tweaks, "");
        row
            ->setSize(GuiElement::GuiSizeMax, 30.0f)
            ->setAttribute("layout", "horizontal");
        auto ui = new GuiToggleTweak(row, tr("tweak-text", "Restock missiles (AI only)"), [this](bool value)
            {
                if (auto v = entity.getComponent<DockingBay>())
                {
                    if (value) v->flags |= DockingBay::RestockMissiles;
                    else v->flags &= ~DockingBay::RestockMissiles;
                }
            }
        );
        ui->update_func = [this]() -> bool {
            auto v = entity.getComponent<DockingBay>();
            return v && (v->flags & DockingBay::RestockMissiles);
        };
    }

    // DockingPort component, allows this entity to dock with others
    ADD_PAGE(tr("tweak-tab", "Docking port"), DockingPort);
    ADD_TEXT_TWEAK(tr("tweak-text", "Dock class:"), DockingPort, dock_class);
    ADD_TEXT_TWEAK(tr("tweak-text", "Dock subclass:"), DockingPort, dock_subclass);
    ADD_ENUM_TWEAK(tr("tweak-text", "Docking state:"), DockingPort, state,
        static_cast<int>(DockingPort::State::NotDocking),
        static_cast<int>(DockingPort::State::Docked), getDockingStateString);
    ADD_ENTITY_TWEAK(tr("tweak-text", "Dock target:"), DockingPort, target);
    ADD_VECTOR2_TWEAK(tr("tweak-text", "Docked offset:"), DockingPort, docked_offset);
    ADD_BOOL_TWEAK(tr("tweak-text", "Auto reload missiles"), DockingPort, auto_reload_missiles);
    ADD_VALUE_MAX_TWEAK(tr("tweak-text", "Reload timer:"), DockingPort, auto_reload_missile_delay, auto_reload_missile_time);

    ADD_PAGE(tr("tweak-tab", "Player controller"), PlayerControl);
    ADD_TEXT_TWEAK(tr("tweak-text", "Control code:"), PlayerControl, control_code);
    ADD_ENUM_TWEAK(tr("tweak-text", "Main screen:"), PlayerControl, main_screen_setting, 0, 7, mainScreenSettingToLocaleString);
    ADD_ENUM_TWEAK(tr("tweak-text", "Main screen overlay:"), PlayerControl, main_screen_overlay, 0, 1, mainScreenOverlayToLocaleString);
    ADD_ENUM_TWEAK(tr("tweak-text", "Alert level:"), PlayerControl, alert_level, 0, 2, alertLevelToLocaleString);
    ADD_LABEL(tr("tweak-text", "Allowed crew positions"));
    for (int i = 0; i < int(CrewPosition::MAX); i++)
    {
        auto row = new GuiElement(new_page->tweaks, "");
        row
            ->setSize(GuiElement::GuiSizeMax, 30.0f)
            ->setAttribute("layout", "horizontal");
        auto ui = new GuiToggleTweak(row, crewPositionToString(CrewPosition(i)), [this, i](bool value)
            {
                if (auto v = entity.getComponent<PlayerControl>())
                {
                    if (value) v->allowed_positions.add(CrewPosition(i));
                    else v->allowed_positions.remove(CrewPosition(i));
                }
            }
        );
        ui->update_func = [this, i]() -> bool {
            auto v = entity.getComponent<PlayerControl>();
            return v && v->allowed_positions.has(CrewPosition(i));
        };
    }

    ADD_PAGE(tr("tweak-tab", "Reactor"), Reactor);
    ADD_VALUE_MAX_TWEAK(tr("tweak-text", "Energy:"), Reactor, energy, max_energy);
    ADD_BOOL_TWEAK(tr("tweak-text", "Explode on overload"), Reactor, overload_explode);
    ADD_LABEL(tr("tweak-text", "Reactor system"));
    ADD_SHIP_SYSTEM_TWEAK(Reactor);

    ADD_PAGE(tr("tweak-tab", "Radar range"), LongRangeRadar);
    ADD_NUM_SLIDER_TWEAK_SCALED(tr("tweak-text", "Short-range radar range (U):"), LongRangeRadar, 0.0f, 50000.0f, short_range, 0.001f, 3);
    ADD_NUM_SLIDER_TWEAK_SCALED(tr("tweak-text", "Long-range radar range (U):"), LongRangeRadar, 0.0f, 100000.0f, long_range, 0.001f, 3);

    ADD_PAGE(tr("tweak-tab", "Scanner"), ScienceScanner);
    ADD_VALUE_MAX_TWEAK(tr("tweak-text", "Max scan delay:"), ScienceScanner, delay, max_scanning_delay);
    ADD_ENTITY_TWEAK(tr("tweak-text", "Scan target:"), ScienceScanner, target);
    // ADD_ENTITY_TWEAK(tr("tweak-text", "Source:"), ScienceScanner, source);

    ADD_PAGE(tr("tweak-tab", "Comms receiver"), CommsReceiver);
    ADD_TEXT_TWEAK(tr("tweak-text", "Script:"), CommsReceiver, script);

    ADD_PAGE(tr("tweak-tab", "Comms transmitter"), CommsTransmitter);
    ADD_ENUM_TWEAK(tr("tweak-text", "State:"), CommsTransmitter, state,
        static_cast<int>(CommsTransmitter::State::Inactive),
        static_cast<int>(CommsTransmitter::State::ChannelClosed), getCommsTransmitterStateString);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Open delay:"), CommsTransmitter, open_delay);
    ADD_TEXT_TWEAK(tr("tweak-text", "Target name:"), CommsTransmitter, target_name);
    ADD_MULTILINE_TEXT_TWEAK(tr("tweak-text", "Incoming message:"), CommsTransmitter, incomming_message);
    ADD_ENTITY_TWEAK(tr("tweak-text", "Target:"), CommsTransmitter, target);

    ADD_PAGE(tr("tweak-tab", "Scan probe launcher"), ScanProbeLauncher);
    ADD_VALUE_MAX_TWEAK(tr("tweak-text", "Probes:"), ScanProbeLauncher, stock, max);
    ADD_VALUE_MAX_TWEAK(tr("tweak-text", "Recharge:"), ScanProbeLauncher, recharge, charge_time);

    // AllowRadarLink component, marks entity as a linkable radar probe
    ADD_PAGE(tr("tweak-tab", "Allow radar link"), AllowRadarLink);
    ADD_ENTITY_TWEAK(tr("tweak-text", "Owner:"), AllowRadarLink, owner);

    // ShareShortRangeRadar component, entity shares its short-range radar data
    ADD_PAGE(tr("tweak-tab", "Share short-range radar"), ShareShortRangeRadar);

    ADD_PAGE(tr("tweak-tab", "Hacking"), HackingDevice);
    ADD_NUM_SLIDER_TWEAK(tr("tweak-text", "Effectiveness:"), HackingDevice, 0.0f, 1.0f, effectiveness);

    ADD_PAGE(tr("tweak-tab", "Self-destruct"), SelfDestruct);
    ADD_BOOL_TWEAK(tr("tweak-text", "Active"), SelfDestruct, active);
    ADD_NUM_BAR_TWEAK(tr("tweak-text", "Countdown:"), SelfDestruct, 0.0f, 10.0f, countdown);
    ADD_NUM_SLIDER_TWEAK(tr("tweak-text", "Blast damage:"), SelfDestruct, 0.0f, 1000.0f, damage);
    ADD_NUM_SLIDER_TWEAK(tr("tweak-text", "Blast radius:"), SelfDestruct, 0.0f, 10000.0f, size);
    for (int i = 0; i < SelfDestruct::max_codes; i++)
    {
        auto add_code = [this, i, new_page](const string& label) {
            auto row = new GuiElement(new_page->tweaks, "");
            row
                ->setSize(GuiElement::GuiSizeMax, 30.0f)
                ->setAttribute("layout", "horizontal");
            auto label_ui = new GuiLabel(row, "", label, 20.0f);
            label_ui
                ->setAlignment(sp::Alignment::CenterRight)
                ->setSize(GuiElement::GuiSizeMax, 30.0f);
            auto ui = new GuiTextTweak(row);
            ui->update_func = [this, i]() -> string { auto v = entity.getComponent<SelfDestruct>(); if (v) return string(v->code[i]); return ""; };
            ui->callback([this, i](string text) { if (auto v = entity.getComponent<SelfDestruct>()) v->code[i] = text.toInt(); });
        };
        auto add_confirmed = [this, i, new_page](const string& label) {
            auto row = new GuiElement(new_page->tweaks, "");
            row
                ->setSize(GuiElement::GuiSizeMax, 30.0f)
                ->setAttribute("layout", "horizontal");
            auto ui = new GuiToggleTweak(row, label, [this, i](bool value) { if (auto v = entity.getComponent<SelfDestruct>()) v->confirmed[i] = value; });
            ui->update_func = [this, i]() -> bool { auto v = entity.getComponent<SelfDestruct>(); return v && v->confirmed[i]; };
        };
        auto add_position = [this, i, new_page](const string& label, bool entry) {
            auto row = new GuiElement(new_page->tweaks, "");
            row
                ->setSize(GuiElement::GuiSizeMax, 30.0f)
                ->setAttribute("layout", "horizontal");
            auto label_ui = new GuiLabel(row, "", label, 20.0f);
            label_ui
                ->setAlignment(sp::Alignment::CenterRight)
                ->setSize(GuiElement::GuiSizeMax, 30.0f);
            auto ui = new GuiSelectorTweak(row, "SELFDESTRUCT_POSITION", [this, i, entry](int index, string value) {
                if (auto v = entity.getComponent<SelfDestruct>())
                {
                    if (entry) v->entry_position[i] = static_cast<CrewPosition>(index);
                    else v->show_position[i] = static_cast<CrewPosition>(index);
                }
            });
            for (int p = 0; p < static_cast<int>(CrewPosition::MAX); p++)
                ui->addEntry(crewPositionToString(static_cast<CrewPosition>(p)), string(p));
            ui->update_func = [this, i, entry]() -> int {
                auto v = entity.getComponent<SelfDestruct>();
                if (!v) return 0;
                return static_cast<int>(entry ? v->entry_position[i] : v->show_position[i]);
            };
        };
        string index = string(i + 1);
        add_code(tr("tweak-text", "Code {index}:").replace("{index}", index));
        add_confirmed(tr("tweak-text", "Confirmed {index}:").replace("{index}", index));
        add_position(tr("tweak-text", "Entry position {index}:").replace("{index}", index), true);
        add_position(tr("tweak-text", "Show position {index}:").replace("{index}", index), false);
    }

    ADD_PAGE(tr("tweak-tab", "Radar obstruction"), RadarBlock);
    ADD_NUM_SLIDER_TWEAK_SCALED(tr("tweak-text", "Radius (U):"), RadarBlock, 0.0f, 50000.0f, range, 0.001f, 3);
    ADD_BOOL_TWEAK(tr("tweak-text", "Casts obstruction shadow"), RadarBlock, behind);

    ADD_PAGE(tr("tweak-tab", "Gravity"), Gravity);
    ADD_NUM_SLIDER_TWEAK_SCALED(tr("tweak-text", "Radius (U):"), Gravity, 0.0f, 50000.0f, range, 0.001f, 3);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Attraction force:"), Gravity, force);
    ADD_BOOL_TWEAK(tr("tweak-text", "Damages affected hulls within radius"), Gravity, damage);
    ADD_VECTOR2_TWEAK(tr("tweak-text", "Wormhole target:"), Gravity, wormhole_target);

    // RadarTrace component, radar display settings for this entity
    ADD_PAGE(tr("tweak-tab", "Radar trace"), RadarTrace);
    ADD_TEXT_TWEAK(tr("tweak-text", "Icon:"), RadarTrace, icon);
    ADD_VALUE_MAX_TWEAK(tr("tweak-text", "Size:"), RadarTrace, min_size, max_size);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Radius:"), RadarTrace, radius);
    ADD_COLOR_TWEAK(tr("tweak-text", "Color:"), RadarTrace, color);
    ADD_LABEL(tr("tweak-text", "Flags:"));
    {
        auto row = new GuiElement(new_page->tweaks, "");
        row
            ->setSize(GuiElement::GuiSizeMax, 30.0f)
            ->setAttribute("layout", "horizontal");
        auto ui = new GuiToggleTweak(row, tr("tweak-text", "Rotate"), [this](bool value)
            {
                if (auto v = entity.getComponent<RadarTrace>())
                {
                    if (value) v->flags |= RadarTrace::Rotate;
                    else v->flags &= ~RadarTrace::Rotate;
                }
            }
        );
        ui->update_func = [this]() -> bool {
            auto v = entity.getComponent<RadarTrace>();
            return v && (v->flags & RadarTrace::Rotate);
        };
    }
    {
        auto row = new GuiElement(new_page->tweaks, "");
        row
            ->setSize(GuiElement::GuiSizeMax, 30.0f)
            ->setAttribute("layout", "horizontal");
        auto ui = new GuiToggleTweak(row, tr("tweak-text", "Color by faction"), [this](bool value)
            {
                if (auto v = entity.getComponent<RadarTrace>())
                {
                    if (value) v->flags |= RadarTrace::ColorByFaction;
                    else v->flags &= ~RadarTrace::ColorByFaction;
                }
            }
        );
        ui->update_func = [this]() -> bool {
            auto v = entity.getComponent<RadarTrace>();
            return v && (v->flags & RadarTrace::ColorByFaction);
        };
    }
    {
        auto row = new GuiElement(new_page->tweaks, "");
        row
            ->setSize(GuiElement::GuiSizeMax, 30.0f)
            ->setAttribute("layout", "horizontal");
        auto ui = new GuiToggleTweak(row, tr("tweak-text", "Arrow if not scanned"), [this](bool value)
            {
                if (auto v = entity.getComponent<RadarTrace>())
                {
                    if (value) v->flags |= RadarTrace::ArrowIfNotScanned;
                    else v->flags &= ~RadarTrace::ArrowIfNotScanned;
                }
            }
        );
        ui->update_func = [this]() -> bool {
            auto v = entity.getComponent<RadarTrace>();
            return v && (v->flags & RadarTrace::ArrowIfNotScanned);
        };
    }
    {
        auto row = new GuiElement(new_page->tweaks, "");
        row
            ->setSize(GuiElement::GuiSizeMax, 30.0f)
            ->setAttribute("layout", "horizontal");
        auto ui = new GuiToggleTweak(row, tr("tweak-text", "Blend add"), [this](bool value)
            {
                if (auto v = entity.getComponent<RadarTrace>())
                {
                    if (value) v->flags |= RadarTrace::BlendAdd;
                    else v->flags &= ~RadarTrace::BlendAdd;
                }
            }
        );
        ui->update_func = [this]() -> bool {
            auto v = entity.getComponent<RadarTrace>();
            return v && (v->flags & RadarTrace::BlendAdd);
        };
    }
    {
        auto row = new GuiElement(new_page->tweaks, "");
        row
            ->setSize(GuiElement::GuiSizeMax, 30.0f)
            ->setAttribute("layout", "horizontal");
        auto ui = new GuiToggleTweak(row, tr("tweak-text", "Long range"), [this](bool value)
            {
                if (auto v = entity.getComponent<RadarTrace>())
                {
                    if (value) v->flags |= RadarTrace::LongRange;
                    else v->flags &= ~RadarTrace::LongRange;
                }
            }
        );
        ui->update_func = [this]() -> bool {
            auto v = entity.getComponent<RadarTrace>();
            return v && (v->flags & RadarTrace::LongRange);
        };
    }

    // RawRadarSignatureInfo component, raw radar signature values
    ADD_PAGE(tr("tweak-tab", "Raw radar signature"), RawRadarSignatureInfo);
    ADD_NUM_SLIDER_TWEAK(tr("tweak-text", "Gravity:"), RawRadarSignatureInfo, 0.0f, 1.0f, gravity);
    ADD_NUM_SLIDER_TWEAK(tr("tweak-text", "Electrical:"), RawRadarSignatureInfo, 0.0f, 1.0f, electrical);
    ADD_NUM_SLIDER_TWEAK(tr("tweak-text", "Biological:"), RawRadarSignatureInfo, 0.0f, 1.0f, biological);

    // DynamicRadarSignatureInfo component, live radar signature values
    ADD_PAGE(tr("tweak-tab", "Dynamic radar signature"), DynamicRadarSignatureInfo);
    ADD_NUM_BAR_TWEAK(tr("tweak-text", "Gravity:"), DynamicRadarSignatureInfo, 0.0f, 1.0f, gravity);
    ADD_NUM_BAR_TWEAK(tr("tweak-text", "Electrical:"), DynamicRadarSignatureInfo, 0.0f, 1.0f, electrical);
    ADD_NUM_BAR_TWEAK(tr("tweak-text", "Biological:"), DynamicRadarSignatureInfo, 0.0f, 1.0f, biological);

    // RadarLink component, entity is linked via radar probe
    ADD_PAGE(tr("tweak-tab", "Radar link"), RadarLink);
    ADD_ENTITY_TWEAK(tr("tweak-text", "Linked entity:"), RadarLink, linked_entity);

    // MissileFlight component, in-flight missile parameters
    ADD_PAGE(tr("tweak-tab", "Missile flight"), MissileFlight);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Speed:"), MissileFlight, speed);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Timeout:"), MissileFlight, timeout);

    // MissileHoming component, homing guidance parameters
    ADD_PAGE(tr("tweak-tab", "Missile homing"), MissileHoming);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Turn rate:"), MissileHoming, turn_rate);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Range:"), MissileHoming, range);
    ADD_ENTITY_TWEAK(tr("tweak-text", "Target:"), MissileHoming, target);
    ADD_READONLY_LABEL_TWEAK(tr("tweak-text", "Target angle:"), MissileHoming, target_angle);

    // ExplodeOnTouch component, explosion triggered on collision
    ADD_PAGE(tr("tweak-tab", "Explode on touch"), ExplodeOnTouch);
    ADD_NUM_SLIDER_TWEAK(tr("tweak-text", "Blast damage:"), ExplodeOnTouch, 0.0f, 1000.0f, damage_at_center);
    ADD_NUM_SLIDER_TWEAK(tr("tweak-text", "Damage at edge:"), ExplodeOnTouch, 0.0f, 1000.0f, damage_at_edge);
    ADD_NUM_SLIDER_TWEAK(tr("tweak-text", "Blast radius:"), ExplodeOnTouch, 0.0f, 10000.0f, blast_range);
    ADD_ENTITY_TWEAK(tr("tweak-text", "Owner:"), ExplodeOnTouch, owner);
    ADD_ENUM_TWEAK(tr("tweak-text", "Damage type:"), ExplodeOnTouch, damage_type,
        static_cast<int>(DamageType::Energy), static_cast<int>(DamageType::EMP), damageTypeToString);
    ADD_TEXT_TWEAK(tr("tweak-text", "Explosion SFX:"), ExplodeOnTouch, explosion_sfx);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Full damage after:"), ExplodeOnTouch, full_damage_after);

    // ExplodeOnTimeout component, marker only, no properties
    ADD_PAGE(tr("tweak-tab", "Explode on timeout"), ExplodeOnTimeout);

    // DelayedExplodeOnTouch component, delayed explosion on collision
    ADD_PAGE(tr("tweak-tab", "Delayed explode on touch"), DelayedExplodeOnTouch);
    ADD_NUM_SLIDER_TWEAK(tr("tweak-text", "Blast damage:"), DelayedExplodeOnTouch, 0.0f, 1000.0f, damage_at_center);
    ADD_NUM_SLIDER_TWEAK(tr("tweak-text", "Damage at edge:"), DelayedExplodeOnTouch, 0.0f, 1000.0f, damage_at_edge);
    ADD_NUM_SLIDER_TWEAK(tr("tweak-text", "Blast radius:"), DelayedExplodeOnTouch, 0.0f, 10000.0f, blast_range);
    ADD_ENTITY_TWEAK(tr("tweak-text", "Owner:"), DelayedExplodeOnTouch, owner);
    ADD_ENUM_TWEAK(tr("tweak-text", "Damage type:"), DelayedExplodeOnTouch, damage_type,
        static_cast<int>(DamageType::Energy), static_cast<int>(DamageType::EMP), damageTypeToString);
    ADD_TEXT_TWEAK(tr("tweak-text", "Explosion SFX:"), DelayedExplodeOnTouch, explosion_sfx);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Full damage after:"), DelayedExplodeOnTouch, full_damage_after);
    ADD_VALUE_MAX_TWEAK(tr("tweak-text", "Holdoff/delay:"), DelayedExplodeOnTouch, trigger_holdoff_delay, delay);
    ADD_BOOL_TWEAK(tr("tweak-text", "Triggered"), DelayedExplodeOnTouch, triggered);

    // ConstantParticleEmitter component, continuous particle emission
    ADD_PAGE(tr("tweak-tab", "Particle emitter"), ConstantParticleEmitter);
    ADD_VALUE_MAX_TWEAK(tr("tweak-text", "Delay/Interval:"), ConstantParticleEmitter, delay, interval);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Travel random range:"), ConstantParticleEmitter, travel_random_range);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Start size:"), ConstantParticleEmitter, start_size);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "End size:"), ConstantParticleEmitter, end_size);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Lifetime:"), ConstantParticleEmitter, life_time);
    ADD_VEC3_COLOR_TWEAK(tr("tweak-text", "Start color:"), ConstantParticleEmitter, start_color);
    ADD_VEC3_COLOR_TWEAK(tr("tweak-text", "End color:"), ConstantParticleEmitter, end_color);

    // MeshRenderComponent, 3D mesh rendering
    ADD_PAGE(tr("tweak-tab", "Mesh render"), MeshRenderComponent);
    {
        auto row = new GuiElement(new_page->tweaks, "");
        row
            ->setSize(GuiElement::GuiSizeMax, 30.0f)
            ->setAttribute("layout", "horizontal");
        auto label = new GuiLabel(row, "", tr("tweak-text", "Mesh:"), 20.0f);
        label
            ->setAlignment(sp::Alignment::CenterRight)
            ->setSize(GuiElement::GuiSizeMax, 30.0f);
        auto ui = new GuiTextTweak(row);
        ui->update_func = [this]() -> string {
            if (auto v = entity.getComponent<MeshRenderComponent>())
                return v->mesh.name;

            return "";
        };
        ui->callback([this](string text)
            {
                if (auto v = entity.getComponent<MeshRenderComponent>())
                    v->mesh.name = text;
            }
        );
    }
    {
        auto row = new GuiElement(new_page->tweaks, "");
        row
            ->setSize(GuiElement::GuiSizeMax, 30.0f)
            ->setAttribute("layout", "horizontal");
        auto label = new GuiLabel(row, "", tr("tweak-text", "Texture:"), 20.0f);
        label
            ->setAlignment(sp::Alignment::CenterRight)
            ->setSize(GuiElement::GuiSizeMax, 30.0f);
        auto ui = new GuiTextTweak(row);
        ui->update_func = [this]() -> string {
            if (auto v = entity.getComponent<MeshRenderComponent>())
                return v->texture.name;

            return "";
        };
        ui->callback([this](string text)
            {
                if (auto v = entity.getComponent<MeshRenderComponent>())
                    v->texture.name = text;
            }
        );
    }
    {
        auto row = new GuiElement(new_page->tweaks, "");
        row
            ->setSize(GuiElement::GuiSizeMax, 30.0f)
            ->setAttribute("layout", "horizontal");
        auto label = new GuiLabel(row, "", tr("tweak-text", "Specular texture:"), 20.0f);
        label
            ->setAlignment(sp::Alignment::CenterRight)
            ->setSize(GuiElement::GuiSizeMax, 30.0f);
        auto ui = new GuiTextTweak(row);
        ui->update_func = [this]() -> string {
            if (auto v = entity.getComponent<MeshRenderComponent>())
                return v->specular_texture.name;

            return "";
        };
        ui->callback([this](string text)
            {
                if (auto v = entity.getComponent<MeshRenderComponent>())
                    v->specular_texture.name = text;
            }
        );
    }
    {
        auto row = new GuiElement(new_page->tweaks, "");
        row
            ->setSize(GuiElement::GuiSizeMax, 30.0f)
            ->setAttribute("layout", "horizontal");
        auto label = new GuiLabel(row, "", tr("tweak-text", "Illumination texture:"), 20.0f);
        label
            ->setAlignment(sp::Alignment::CenterRight)
            ->setSize(GuiElement::GuiSizeMax, 30.0f);
        auto ui = new GuiTextTweak(row);
        ui->update_func = [this]() -> string {
            if (auto v = entity.getComponent<MeshRenderComponent>())
                return v->illumination_texture.name;

            return "";
        };
        ui->callback([this](string text)
            {
                if (auto v = entity.getComponent<MeshRenderComponent>())
                    v->illumination_texture.name = text;
            }
        );
    }
    {
        auto row = new GuiElement(new_page->tweaks, "");
        row
            ->setSize(GuiElement::GuiSizeMax, 30.0f)
            ->setAttribute("layout", "horizontal");
        auto label = new GuiLabel(row, "", tr("tweak-text", "Normal texture:"), 20.0f);
        label
            ->setAlignment(sp::Alignment::CenterRight)
            ->setSize(GuiElement::GuiSizeMax, 30.0f);
        auto ui = new GuiTextTweak(row);
        ui->update_func = [this]() -> string {
            if (auto v = entity.getComponent<MeshRenderComponent>())
                return v->normal_texture.name;

            return "";
        };
        ui->callback([this](string text)
            { auto v = entity.getComponent<MeshRenderComponent>(); if (v) v->normal_texture.name = text; });
    }
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Scale:"), MeshRenderComponent, scale);
    {
        auto row = new GuiElement(new_page->tweaks, "");
        row
            ->setSize(GuiElement::GuiSizeMax, 30.0f)
            ->setAttribute("layout", "horizontal");
        auto label = new GuiLabel(row, "", tr("tweak-text", "Mesh offset:"), 20);
        label
            ->setAlignment(sp::Alignment::CenterRight)
            ->setSize(GuiElement::GuiSizeMax, 30.0f);
        auto x_ui = new GuiTextTweak(row);
        x_ui->update_func = [this]() -> string { auto v = entity.getComponent<MeshRenderComponent>(); if (v) return string(v->mesh_offset.x, 1); return ""; };
        x_ui->callback([this](string t) { auto v = entity.getComponent<MeshRenderComponent>(); if (v) v->mesh_offset.x = t.toFloat(); });
        auto y_ui = new GuiTextTweak(row);
        y_ui->update_func = [this]() -> string { auto v = entity.getComponent<MeshRenderComponent>(); if (v) return string(v->mesh_offset.y, 1); return ""; };
        y_ui->callback([this](string t) { auto v = entity.getComponent<MeshRenderComponent>(); if (v) v->mesh_offset.y = t.toFloat(); });
        auto z_ui = new GuiTextTweak(row);
        z_ui->update_func = [this]() -> string { auto v = entity.getComponent<MeshRenderComponent>(); if (v) return string(v->mesh_offset.z, 1); return ""; };
        z_ui->callback([this](string t) { auto v = entity.getComponent<MeshRenderComponent>(); if (v) v->mesh_offset.z = t.toFloat(); });
    }

    // BillboardRenderer component, billboard sprite rendering
    ADD_PAGE(tr("tweak-tab", "Billboard renderer"), BillboardRenderer);
    ADD_TEXT_TWEAK(tr("tweak-text", "Texture:"), BillboardRenderer, texture);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Size:"), BillboardRenderer, size);

    // NebulaRenderer component, nebula cloud rendering
    ADD_PAGE(tr("tweak-tab", "Nebula renderer"), NebulaRenderer);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Render range:"), NebulaRenderer, render_range);
    // Determine whether individual cloud editing is useful or desired. Probably not

    // PlanetRender component, planet rendering
    ADD_PAGE(tr("tweak-tab", "Planet renderer"), PlanetRender);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Size:"), PlanetRender, size);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Cloud size:"), PlanetRender, cloud_size);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Atmosphere size:"), PlanetRender, atmosphere_size);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Distance from movement plane:"), PlanetRender, distance_from_movement_plane);
    ADD_TEXT_TWEAK(tr("tweak-text", "Texture:"), PlanetRender, texture);
    ADD_TEXT_TWEAK(tr("tweak-text", "Cloud texture:"), PlanetRender, cloud_texture);
    ADD_TEXT_TWEAK(tr("tweak-text", "Atmosphere texture:"), PlanetRender, atmosphere_texture);
    ADD_VEC3_COLOR_TWEAK(tr("tweak-text", "Atmosphere color:"), PlanetRender, atmosphere_color);

    // ExplosionEffect component, in-progress explosion visual
    ADD_PAGE(tr("tweak-tab", "Explosion effect"), ExplosionEffect);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Lifetime:"), ExplosionEffect, lifetime);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Size:"), ExplosionEffect, size);
    ADD_BOOL_TWEAK(tr("tweak-text", "Radar"), ExplosionEffect, radar);
    ADD_BOOL_TWEAK(tr("tweak-text", "Electrical"), ExplosionEffect, electrical);

    // FactionInfo component, faction presentation and relationships
    ADD_PAGE(tr("tweak-tab", "Faction info"), FactionInfo);
    ADD_TEXT_TWEAK(tr("tweak-text", "Internal name:"), FactionInfo, name);
    ADD_TEXT_TWEAK(tr("tweak-text", "Display name:"), FactionInfo, locale_name);
    ADD_COLOR_TWEAK(tr("tweak-text", "GM color:"), FactionInfo, gm_color);
    ADD_MULTILINE_TEXT_TWEAK(tr("tweak-text", "Description:"), FactionInfo, description);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Reputation points:"), FactionInfo, reputation_points);
    ADD_LABEL(tr("tweak-text", "Relationships"));
    {
        auto ui = new GuiFactionRelationListTweak(new_page->tweaks);
        ui->faction_getter = [this]() { return entity; };
    }

    // DestroyedByAreaDamage component, destruction from area explosions
    ADD_PAGE(tr("tweak-tab", "Destroyed by area damage"), DestroyedByAreaDamage);
    ADD_LABEL(tr("tweak-text", "Triggering damage type"));
    ADD_TOGGLE_MASK_TWEAK(tr("tweak-text", "Energy damage"), DestroyedByAreaDamage, damaged_by_flags, (1 << static_cast<int>(DamageType::Energy)));
    ADD_TOGGLE_MASK_TWEAK(tr("tweak-text", "Kinetic damage"), DestroyedByAreaDamage, damaged_by_flags, (1 << static_cast<int>(DamageType::Kinetic)));
    ADD_TOGGLE_MASK_TWEAK(tr("tweak-text", "EMP damage"), DestroyedByAreaDamage, damaged_by_flags, (1 << static_cast<int>(DamageType::EMP)));

    // BeamEffect component, visual beam effect
    ADD_PAGE(tr("tweak-tab", "Beam effect"), BeamEffect);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Lifetime:"), BeamEffect, lifetime);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Fade speed:"), BeamEffect, fade_speed);
    ADD_ENTITY_TWEAK(tr("tweak-text", "Source:"), BeamEffect, source);
    ADD_ENTITY_TWEAK(tr("tweak-text", "Target:"), BeamEffect, target);
    ADD_VEC3_TWEAK(tr("tweak-text", "Source offset:"), BeamEffect, source_offset);
    ADD_VEC3_TWEAK(tr("tweak-text", "Target offset:"), BeamEffect, target_offset);
    ADD_VECTOR2_TWEAK(tr("tweak-text", "Target location:"), BeamEffect, target_location);
    ADD_VEC3_TWEAK(tr("tweak-text", "Hit normal:"), BeamEffect, hit_normal);
    ADD_BOOL_TWEAK(tr("tweak-text", "Fire ring:"), BeamEffect, fire_ring);
    ADD_TEXT_TWEAK(tr("tweak-text", "Beam texture:"), BeamEffect, beam_texture);
    ADD_COLOR_TWEAK(tr("tweak-text", "Beam color:"), BeamEffect, beam_color);

    // CustomShipFunctions component, custom buttons and messages
    ADD_PAGE(tr("tweak-tab", "Custom ship functions"), CustomShipFunctions);
    new_page->mark_dirty = [this]() { if (auto v = entity.getComponent<CustomShipFunctions>()) v->functions_dirty = true; };
    {
        auto row = new GuiElement(new_page->tweaks, "");
        row
            ->setSize(GuiElement::GuiSizeMax, 30.0f)
            ->setAttribute("layout", "horizontal");
        auto label = new GuiLabel(row, "", tr("tweak-text", "Functions:"), 20.0f);
        label
            ->setAlignment(sp::Alignment::CenterRight)
            ->setSize(GuiElement::GuiSizeMax, 30.0f);
        vector_selector = new GuiVectorTweak(row, "VECTOR_SELECTOR");
        vector_selector->update_func = [this]() -> size_t { auto v = entity.getComponent<CustomShipFunctions>(); return v ? v->functions.size() : 0; };
        auto add = new GuiButton(row, "", tr("tweak-button", "Add"), [this, vector_selector]() {
            if (auto v = entity.getComponent<CustomShipFunctions>())
            {
                CustomShipFunctions::Function function;
                function.type = CustomShipFunctions::Function::Type::Info;
                function.order = 0;
                v->functions.push_back(function);
                v->functions_dirty = true;
                vector_selector->setSelectionIndex(static_cast<int>(v->functions.size()) - 1);
            }
        });
        add
            ->setTextSize(20.0f)
            ->setSize(50.0f, 30.0f);
        auto del = new GuiButton(row, "", tr("tweak-button", "Delete"), [this, vector_selector]() {
            if (auto v = entity.getComponent<CustomShipFunctions>())
            {
                int index = vector_selector->getSelectionIndex();
                if (index >= 0 && index < static_cast<int>(v->functions.size()))
                {
                    v->functions.erase(v->functions.begin() + index);
                    v->functions_dirty = true;
                }
            }
        });
        del
            ->setTextSize(20.0f)
            ->setSize(60.0f, 30.0f);
        ADD_VECTOR_ENUM_TWEAK_FIXED(tr("tweak-text", "Type:"), CustomShipFunctions, functions, type, 0, 2, [](CustomShipFunctions::Function::Type type) {
            switch (type)
            {
            case CustomShipFunctions::Function::Type::Info: return tr("tweak-text", "Info");
            case CustomShipFunctions::Function::Type::Button: return tr("tweak-text", "Button");
            case CustomShipFunctions::Function::Type::Message: return tr("tweak-text", "Message");
            }
            return string("?");
        });
        ADD_VECTOR_TEXT_TWEAK(tr("tweak-text", "Name:"), CustomShipFunctions, functions, name);
        ADD_VECTOR_TEXT_TWEAK(tr("tweak-text", "Caption:"), CustomShipFunctions, functions, caption);
        {
            auto order_row = new GuiElement(new_page->tweaks, "");
            order_row
                ->setSize(GuiElement::GuiSizeMax, 30.0f)
                ->setAttribute("layout", "horizontal");
            auto order_label = new GuiLabel(order_row, "", tr("tweak-text", "Order:"), 20.0f);
            order_label
                ->setAlignment(sp::Alignment::CenterRight)
                ->setSize(GuiElement::GuiSizeMax, 30.0f);
            auto order_ui = new GuiSliderTweak(order_row, "", 0.0f, 0.0f, 0.0f, [this, vector_selector](float value) {
                auto v = entity.getComponent<CustomShipFunctions>();
                int index = vector_selector->getSelectionIndex();
                if (v && index >= 0 && index < static_cast<int>(v->functions.size()))
                {
                    v->functions[index].order = static_cast<int>(std::round(value));
                    v->functions_dirty = true;
                }
            });
            order_ui->setDisplayScale(1.0f, 0);
            order_ui->update_func = [this, vector_selector, order_ui]() -> float {
                auto v = entity.getComponent<CustomShipFunctions>();
                int count = v ? static_cast<int>(v->functions.size()) : 0;
                float max_value = std::max(0, count - 1);
                if (order_ui->slider->getRangeMax() != max_value)
                {
                    order_ui->slider->setRange(0.0f, max_value);
                    order_ui->slider->clearSnapValues();
                    for (int i = 0; i <= static_cast<int>(max_value); i++)
                        order_ui->slider->addSnapValue(static_cast<float>(i), 0.5f);
                }
                int index = vector_selector->getSelectionIndex();
                if (v && index >= 0 && index < static_cast<int>(v->functions.size())) return static_cast<float>(v->functions[index].order);
                return 0.0f;
            };
        }
        ADD_LABEL(tr("tweak-text", "Crew positions"));
        auto crew_ui = new GuiCrewPositionsTweak(new_page->tweaks);
        crew_ui->getter = [this, vector_selector]() -> CrewPositions {
            auto v = entity.getComponent<CustomShipFunctions>();
            int index = vector_selector->getSelectionIndex();
            if (v && index >= 0 && index < static_cast<int>(v->functions.size())) return v->functions[index].crew_positions;
            return CrewPositions{};
        };
        crew_ui->setter = [this, vector_selector](CrewPositions positions) {
            auto v = entity.getComponent<CustomShipFunctions>();
            int index = vector_selector->getSelectionIndex();
            if (v && index >= 0 && index < static_cast<int>(v->functions.size()))
            {
                v->functions[index].crew_positions = positions;
                v->functions_dirty = true;
            }
        };
    }

    // ShipLog component, read-only log contents and clear action
    ADD_PAGE(tr("tweak-tab", "Ship log"), ShipLog);
    {
        auto row = new GuiElement(new_page->tweaks, "");
        row
            ->setSize(GuiElement::GuiSizeMax, 30.0f)
            ->setAttribute("layout", "horizontal");
        auto label = new GuiLabel(row, "", tr("tweak-text", "Entry count:"), 20.0f);
        label
            ->setAlignment(sp::Alignment::CenterRight)
            ->setSize(GuiElement::GuiSizeMax, 30.0f);
        auto value = new GuiReadOnlyLabel(row);
        value->update_func = [this]() -> string { auto v = entity.getComponent<ShipLog>(); return v ? string(static_cast<int>(v->size())) : ""; };
    }
    {
        auto row = new GuiElement(new_page->tweaks, "");
        row
            ->setSize(GuiElement::GuiSizeMax, 30.0f)
            ->setAttribute("layout", "horizontal");
        auto label = new GuiLabel(row, "", tr("tweak-text", "New entry count:"), 20.0f);
        label
            ->setAlignment(sp::Alignment::CenterRight)
            ->setSize(GuiElement::GuiSizeMax, 30.0f);
        auto value = new GuiReadOnlyLabel(row);
        value->update_func = [this]() -> string { auto v = entity.getComponent<ShipLog>(); return v ? string(static_cast<int>(v->new_entry_count)) : ""; };
    }
    {
        auto row = new GuiElement(new_page->tweaks, "");
        row
            ->setSize(GuiElement::GuiSizeMax, 30.0f)
            ->setAttribute("layout", "horizontal");
        (new GuiButton(row, "", tr("tweak-button", "Clear log"), [this]() {
            if (auto v = entity.getComponent<ShipLog>()) v->clear();
        }))
            ->setTextSize(20.0f)
            ->setSize(GuiElement::GuiSizeMax, 30.0f);
    }

    // Waypoints component, player waypoint list
    ADD_PAGE(tr("tweak-tab", "Waypoints"), Waypoints);
    {
        auto row = new GuiElement(new_page->tweaks, "");
        row
            ->setSize(GuiElement::GuiSizeMax, 150.0f)
            ->setAttribute("layout", "horizontal");
        auto label = new GuiLabel(row, "", tr("tweak-text", "Points:"), 20.0f);
        label
            ->setAlignment(sp::Alignment::CenterRight)
            ->setSize(GuiElement::GuiSizeMax, 150.0f);
        auto ui = new GuiVec2VectorTweak(row);
        ui->update_func = [this]() -> std::vector<glm::vec2>
        {
            std::vector<glm::vec2> result;

            if (auto v = entity.getComponent<Waypoints>())
            {
                for (const auto& point : v->waypoints)
                    result.push_back(point.position);
            }

            return result;
        };
        ui->on_add = [this](const glm::vec2& point) {
            if (auto v = entity.getComponent<Waypoints>()) v->addNew(point);
        };
        ui->on_remove = [this](int index)
        {
            if (auto v = entity.getComponent<Waypoints>())
            {
                if (index >= 0 && index < static_cast<int>(v->waypoints.size()))
                    v->remove(v->waypoints[index].id);
            }
        };
    }

    // NeverRadarBlocked component, radar obstruction immunity marker
    ADD_PAGE(tr("tweak-tab", "Never radar blocked"), NeverRadarBlocked);
    ADD_LABEL(tr("tweak-text", "An entity with this component can't be blocked by radar obstructions"));

    //Science Description component
    ADD_PAGE(tr("tweak-tab", "Science description"), ScienceDescription);
    ADD_LABEL(tr("tweak-text", "Entity will be fully scanned from the start, unless a Scan State component is added"));
    ADD_MULTILINE_TEXT_TWEAK(tr("tweak-text", "Not scanned:"), ScienceDescription, not_scanned);
    ADD_MULTILINE_TEXT_TWEAK(tr("tweak-text", "Friend or Foe identified:"), ScienceDescription, friend_or_foe_identified);
    ADD_MULTILINE_TEXT_TWEAK(tr("tweak-text", "Simple scan:"), ScienceDescription, simple_scan);
    ADD_MULTILINE_TEXT_TWEAK(tr("tweak-text", "Fully scanned:"), ScienceDescription, full_scan);

    // ScanState component, scanning configuration
    ADD_PAGE(tr("tweak-tab", "Scan state"), ScanState);
    ADD_BOOL_TWEAK(tr("tweak-text", "Allow simple scan:"), ScanState, allow_simple_scan);
    ADD_INT_SLIDER_TWEAK(tr("tweak-text", "Custom complexity:"), ScanState, -1, 4, complexity);
    ADD_INT_SLIDER_TWEAK(tr("tweak-text", "Custom depth:"), ScanState, -1, 10, depth);
    ADD_LABEL(tr("tweak-text", "Value of -1 uses server defaults"));
    ADD_LABEL(tr("tweak-text", "Per-faction scan states"));
    ADD_LABEL(tr("tweak-text", "List can remain empty until scan state has changed"));
    {
        auto row = new GuiElement(new_page->tweaks, "");
        row
            ->setSize(GuiElement::GuiSizeMax, 30.0f)
            ->setAttribute("layout", "horizontal");
        auto label = new GuiLabel(row, "", tr("tweak-text", "Entries:"), 20.0f);
        label
            ->setAlignment(sp::Alignment::CenterRight)
            ->setSize(GuiElement::GuiSizeMax, 30.0f);
        vector_selector = new GuiVectorTweak(row, "VECTOR_SELECTOR");
        vector_selector->update_func = [this]() -> size_t
        {
            auto v = entity.getComponent<ScanState>();
            return v ? v->per_faction.size() : 0;
        };
    }
    {
        auto row = new GuiElement(new_page->tweaks, "");
        row
            ->setSize(GuiElement::GuiSizeMax, 30.0f)
            ->setAttribute("layout", "horizontal");
        auto label = new GuiLabel(row, "", tr("tweak-text", "Faction:"), 20.0f);
        label
            ->setAlignment(sp::Alignment::CenterRight)
            ->setSize(GuiElement::GuiSizeMax, 30.0f);
        // No-op selector
        auto ui = new GuiFactionSelectorTweak(row, "FACTION_SELECTOR", [](int index, string value) {} );
        ui->update_func = [this, vector_selector]() -> sp::ecs::Entity
        {
            auto v = entity.getComponent<ScanState>();
            int selected = vector_selector->getSelectionIndex();
            if (v && selected >= 0 && selected < static_cast<int>(v->per_faction.size()))
                return v->per_faction[selected].faction;

            return sp::ecs::Entity();
        };
        ui->disable();
    }
    {
        auto row = new GuiElement(new_page->tweaks, "");
        row
            ->setSize(GuiElement::GuiSizeMax, 30.0f)
            ->setAttribute("layout", "horizontal");
        auto label = new GuiLabel(row, "", tr("tweak-text", "State:"), 20.0f);
        label
            ->setAlignment(sp::Alignment::CenterRight)
            ->setSize(GuiElement::GuiSizeMax, 30.0f);
        auto ui = new GuiSelectorTweak(row, "SCAN_STATE", [this, vector_selector](int index, string value) {
            if (auto v = entity.getComponent<ScanState>())
            {
                int selected = vector_selector->getSelectionIndex();
                if (selected >= 0 && selected < static_cast<int>(v->per_faction.size()))
                {
                    v->per_faction[selected].state = static_cast<ScanState::State>(index);
                    v->per_faction_dirty = true;
                }
            }
        });
        ui->addEntry(tr("tweak-text", "Not scanned"), "0");
        ui->addEntry(tr("tweak-text", "Friend or foe identified"), "1");
        ui->addEntry(tr("tweak-text", "Simple scan"), "2");
        ui->addEntry(tr("tweak-text", "Full scan"), "3");
        ui->update_func = [this, vector_selector]() -> int {
            auto v = entity.getComponent<ScanState>();
            int selected = vector_selector->getSelectionIndex();
            if (v && selected >= 0 && selected < static_cast<int>(v->per_faction.size())) return static_cast<int>(v->per_faction[selected].state);
            return 0;
        };
    }

    for(GuiTweakPage* page : pages)
    {
        page
            ->setSize(GuiElement::GuiSizeMax, GuiElement::GuiSizeMax)
            ->hide();
    }

    pages[0]->show();
    list->setSelectionIndex(0);

    (new GuiButton(this, "CLOSE_BUTTON", tr("button", "Close"), [this]() {
        hide();
    }))
        ->setTextSize(20.0f)
        ->setPosition(10.0f, -20.0f, sp::Alignment::TopRight)
        ->setSize(70.0f, 30.0f);
}

void GuiEntityTweak::open(sp::ecs::Entity e)
{
    entity = e;
    for(auto page : pages)
        page->open(e);
    show();
}

GuiTweakPage::GuiTweakPage(GuiContainer* owner)
: GuiElement(owner, "")
{
    add_remove_button = new GuiButton(this, "ADD_REMOVE", "", [this](){
        if (has_component(entity)) remove_component(entity);
        else add_component(entity);
    });
    add_remove_button
        ->setSize(300.0f, 50.0f)
        ->setAttribute("alignment", "topcenter");

    tweaks = new GuiTweakScrollArea(this, "TWEAKS");
    tweaks
        ->setPosition(0.0f, 75.0f, sp::Alignment::TopLeft)
        ->setSize(GuiElement::GuiSizeMax, GuiElement::GuiSizeMax)
        ->setMargins(20.0f, 0.0f, 0.0f, 0.0f);
}

void GuiTweakPage::open(sp::ecs::Entity e)
{
    entity = e;
}

void GuiTweakPage::onDraw(sp::RenderTarget& target)
{
    if (has_component(entity)) {
        add_remove_button->setText(tr("tweak-button", "Remove component"));
        tweaks->show();
    } else {
        add_remove_button->setText(tr("tweak-button", "Create component"));
        tweaks->hide();
    }
}
