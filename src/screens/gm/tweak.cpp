#include "tweak.h"
#include <i18n.h>
#include "logging.h"
#include "playerInfo.h"

#include "components/ai.h"
#include "components/avoidobject.h"
#include "components/beamweapon.h"
#include "components/collision.h"
#include "components/comms.h"
#include "components/coolant.h"
#include "components/docking.h"
#include "components/faction.h"
#include "components/gravity.h"
#include "components/hacking.h"
#include "components/hull.h"
#include "components/impulse.h"
#include "components/jumpdrive.h"
#include "components/lifetime.h"
#include "components/maneuveringthrusters.h"
#include "components/missile.h"
#include "components/missiletubes.h"
#include "components/name.h"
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
#include "components/shields.h"
#include "components/spin.h"
#include "components/warpdrive.h"
#include "systems/beamweapon.h"
#include "tween.h"

#include "gui/gui2_keyvaluedisplay.h"
#include "gui/gui2_label.h"
#include "gui/gui2_listbox.h"
#include "gui/gui2_progressbar.h"
#include "gui/gui2_scrollbar.h"
#include "gui/gui2_selector.h"
#include "gui/gui2_slider.h"
#include "gui/gui2_rotationdial.h"
#include "gui/gui2_textentry.h"
#include "gui/gui2_togglebutton.h"
#include "gui/theme.h"

// Normalize angles to 0-360 (#2990)
static float normalizeAngle(float angle)
{
    angle = fmodf(angle, 360.0f);
    if (angle < 0.0f) angle += 360.0f;
    return angle;
}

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
// GuiElement for tweaking 2D vector coordinate (X, Y) values.
class GuiVec2Tweak : public GuiElement
{
public:
    GuiVec2Tweak(GuiContainer* owner) : GuiElement(owner, "")
    {
        setSize(GuiElement::GuiSizeMax, 30.0f);
        setAttribute("layout", "horizontal");

        (new GuiLabel(this, "", "X:", 20.0f))
            ->setSize(20.0f, GuiElement::GuiSizeMax);

        x_input = new GuiTextEntry(this, "", "");
        x_input
            ->setTextSize(20.0f)
            ->callback(
                [this](string text)
                {
                    if (callback)
                    {
                        glm::vec2 value = update_func
                            ? update_func()
                            : glm::vec2(0.0f, 0.0f);
                        value.x = text.toFloat();
                        callback(value);
                    }
                }
            )
            ->setSize(GuiElement::GuiSizeMax, 30.0f);

        (new GuiLabel(this, "", "Y:", 20.0f))
            ->setSize(20.0f, GuiElement::GuiSizeMax);

        y_input = new GuiTextEntry(this, "", "");
        y_input
            ->setTextSize(20.0f)
            ->callback(
                [this](string text)
                {
                    if (callback)
                    {
                        glm::vec2 value = update_func
                            ? update_func()
                            : glm::vec2(0.0f, 0.0f);
                        value.y = text.toFloat();
                        callback(value);
                    }
                }
            )
            ->setSize(GuiElement::GuiSizeMax, GuiElement::GuiSizeMax);
    }

    virtual void onDraw(sp::RenderTarget& target) override
    {
        // Update only if text hasn't been manually changed.
        if (update_func)
        {
            glm::vec2 value = update_func();

            if (x_input->getText().toFloat() != value.x)
                x_input->setText(string(value.x, display_precision));
            if (y_input->getText().toFloat() != value.y)
                y_input->setText(string(value.y, display_precision));
        }

        GuiElement::onDraw(target);
    }

    GuiVec2Tweak* setDisplayPrecision(int precision)
    {
        display_precision = precision;
        return this;
    }

    std::function<glm::vec2()> update_func;
    std::function<void(glm::vec2)> callback;
    GuiTextEntry* x_input;
    GuiTextEntry* y_input;
private:
    int display_precision = 1;
};
// Tweak a float value and its corresponding maximum value on a single row.
// Validates that the value doesn't exceed the maximum.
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
            ->setSize(GuiElement::GuiSizeMax, GuiElement::GuiSizeMax);

        (new GuiLabel(this, "", "/", 20.0f))
            ->setSize(20.0f, GuiElement::GuiSizeMax);

        max_input = new GuiTextEntry(this, "", "");
        max_input
            ->setTextSize(20.0f)
            ->callback(
                [this](string text)
                {
                    if (max_callback) max_callback(text.toFloat());
                }
            )
            ->setSize(GuiElement::GuiSizeMax, GuiElement::GuiSizeMax);
    }

    virtual void onDraw(sp::RenderTarget& target) override
    {
        if (val_update_func)
        {
            float val = val_update_func();
            if (val_input->getText().toFloat() != val)
                val_input->setText(string(val, display_precision));
        }
        if (max_update_func)
        {
            float max = max_update_func();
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
    int display_precision = 1;
};
class GuiSliderTweak : public GuiSlider {
public:
    GuiSliderTweak(GuiContainer* owner, const string& label, float min_value, float max_value, float start_value, GuiSlider::func_t callback)
    : GuiSlider(owner, "", min_value, max_value, start_value, callback)
    {
        setSize(GuiElement::GuiSizeMax, 30.0f);
    }
    virtual void onDraw(sp::RenderTarget& target) override {
        if (update_func) setValue(update_func());
        GuiSlider::onDraw(target);
    }
    std::function<float()> update_func;
};
class GuiToggleTweak : public GuiToggleButton {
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
// A GuiElement that tweaks a float value between 0-360 using a rotation dial.
// Unlike most tweak elements, this takes up two row heights.
class GuiRotationDialTweak : public GuiElement
{
public:
    GuiRotationDialTweak(GuiContainer* owner)
    : GuiElement(owner, "")
    {
        setSize(GuiElement::GuiSizeMax, 60.0f);
        setAttribute("layout", "horizontal");

        dial = new GuiRotationDial(this, "", 0.0f, 360.0f, 0.0f, 0.0f, 20.0f,
            [this](float value)
            {
                value_entry->setText(string(value, 1));
                if (callback) callback(value);
            }
        );
        dial
            ->setSize(60.0f, GuiElement::GuiSizeMax);

        value_entry = new GuiTextEntry(this, "", "");
        value_entry
            ->setTextSize(18.0f)
            ->callback(
                [this](string text)
                {
                    float val = fmodf(text.toFloat() + 360.0f, 360.0f);
                    dial->setValue(val);
                    if (callback) callback(val);
                }
            )
            ->setSize(GuiElement::GuiSizeMax, 30.0f);
    }

    virtual void onDraw(sp::RenderTarget& target) override
    {
        if (update_func)
        {
            float val = fmodf(update_func() + 360.0f, 360.0f);
            if (val != last_value)
            {
                last_value = val;
                dial->setValue(val);
                value_entry->setText(string(val, 1));
            }
        }

        GuiElement::onDraw(target);
    }

    std::function<float()> update_func;
    std::function<void(float)> callback;
    GuiRotationDial* dial;
    GuiTextEntry* value_entry;
private:
    float last_value = std::numeric_limits<float>::quiet_NaN();
};

// Preview an entity's radar trace, beam arcs, and/or missile tubes.
class GuiEntityTweakPreview : public GuiElement
{
public:
    enum class ShowDetails
    {
        None = 0,
        BeamArcs = 1 << 0,
        MissileTubes = 1 << 1,
    } show_options = ShowDetails::None;

    GuiEntityTweakPreview(GuiContainer* owner)
    : GuiElement(owner, "")
    {
    }

    bool has(ShowDetails detail) const
    {
        return (static_cast<uint32_t>(show_options) & static_cast<uint32_t>(detail)) != 0;
    }

    std::function<sp::ecs::Entity()> getEntity;

    virtual void onDraw(sp::RenderTarget& target) override
    {
        // Don't bother if we don't have an entity or a radar trace.
        auto preview_entity = getEntity ? getEntity() : sp::ecs::Entity();
        auto trace = preview_entity.getComponent<RadarTrace>();
        if (!trace) return;

        // Default heading is pointing up (east is rotation 0).
        float rotation = 270.0f;
        if (auto transform = preview_entity.getComponent<sp::Transform>())
            rotation = transform->getRotation();

        auto beams = preview_entity.getComponent<BeamWeaponSys>();
        auto tubes = preview_entity.getComponent<MissileTubes>();
        bool draw_beams = beams && has(ShowDetails::BeamArcs);
        bool draw_tubes = tubes && has(ShowDetails::MissileTubes);

        // Set camera distance.
        float range = 1500.0f;

        // If the trace is big, expand the distance.
        if (trace)
            range = std::max(range, trace->radius * 2.0f);

        // If drawing beam arcs and they're big, expand the distance.
        if (draw_beams)
        {
            for (auto& mount : beams->mounts)
                range = std::max(range, mount.getRange());
        }

        float preview_radius = std::min(rect.size.x, rect.size.y) * 0.5f - 10.0f;
        if (preview_radius <= 0.0f) return;

        float scale = preview_radius / range;
        glm::vec2 center = rect.center();

        // Draw the radar trace.
        if (trace)
        {
            glm::u8vec4 color = (trace->flags & RadarTrace::ColorByFaction)
                ? Faction::getInfo(preview_entity).gm_color
                : trace->color;
            float size = std::clamp(trace->radius * scale * 2.0f, trace->min_size, trace->max_size);

            if ((trace->flags & RadarTrace::BlendAdd) && (trace->flags & RadarTrace::Rotate))
                target.drawRotatedSpriteBlendAdd(trace->icon, center, size, rotation);
            else if (trace->flags & RadarTrace::BlendAdd)
                target.drawRotatedSpriteBlendAdd(trace->icon, center, size, 0);
            else if (trace->flags & RadarTrace::Rotate)
                target.drawRotatedSprite(trace->icon, center, size, rotation, color);
            else
                target.drawSprite(trace->icon, center, size, color);
        }

        // Draw beam arcs just like Weapons does.
        if (draw_beams)
        {
            for (auto& mount : beams->mounts)
            {
                // If the beam has no range, don't bother.
                if (mount.getRange() == 0.0f) continue;

                // Draw the arc just like we do on Weapons.
                glm::u8vec4 color = Tween<glm::u8vec4>::linear(std::max(0.0f, mount.getCooldown()), 0, mount.getCycleTime(), mount.getArcColor(), mount.getArcColorFire());

                auto arc_center = center + rotateVec2(glm::vec2(mount.getPosition().x, mount.getPosition().y) * scale, rotation);

                drawBeamArc(target, arc_center, rotation + (mount.getDirection() - mount.getArc() * 0.5f), mount.getArc(), mount.getRange() * scale, color);

                // Draw the turret arc only if it has one.
                if (mount.getTurretArc() == 0.0f) continue;

                // Draw the beam arc.
                color.a /= 4;
                drawBeamArc(target, arc_center, rotation + (mount.getTurretDirection() - mount.getTurretArc() * 0.5f), mount.getTurretArc(), mount.getRange() * scale, color);
            }
        }

        // Draw missile tubes just like Helms does.
        if (draw_tubes)
        {
            const auto& color = theme->getStyle("radar.missile_tubes")->get(getState()).color;
            for (auto& mount : tubes->mounts)
            {
                auto fire_position = center + rotateVec2(glm::vec2(mount.position.x, mount.position.y) * scale, rotation);

                float fire_angle = rotation + mount.direction;

                // Draw the missile tube indicator.
                target.drawLine(fire_position, fire_position + vec2FromAngle(fire_angle) * 1000.0f * scale, color, glm::u8vec4{color.r, color.g, color.b, 0});
            }
        }
    }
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

// A GuiElement that displays a read-only float value as a progress bar.
class GuiProgressbarTweak : public GuiProgressbar
{
public:
    GuiProgressbarTweak(GuiContainer* owner, string id, float min_value, float max_value, float start_value)
    : GuiProgressbar(owner, id, min_value, max_value, start_value)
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

    GuiProgressbarTweak* setValue(float value)
    {
        GuiProgressbar::setValue(value);
        return this;
    }

    GuiProgressbarTweak* setDisplayScale(float scale, int precision = 2)
    {
        display_scale = scale;
        display_precision = precision;
        return this;
    }

    float getRangeMax() const { return max_value; }

    std::function<float()> update_func;
private:
    float display_scale = 1.0f;
    int display_precision = 2;
};

#define ADD_PAGE(LABEL, COMPONENT) \
    new_page = new GuiTweakPage(content); \
    new_page->has_component = [](sp::ecs::Entity e) { return e.hasComponent<COMPONENT>(); }; \
    new_page->add_component = [](sp::ecs::Entity e) { e.addComponent<COMPONENT>(); }; \
    new_page->remove_component = [](sp::ecs::Entity e) { e.removeComponent<COMPONENT>(); }; \
    pages.push_back(new_page); \
    page_labels.push_back(LABEL);
#define ADD_LABEL(LABEL) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row->setSize(GuiElement::GuiSizeMax, 30)->setAttribute("layout", "horizontal"); \
        auto label = new GuiLabel(row, "", LABEL, 20); \
        label->setAlignment(sp::Alignment::CenterRight)->setSize(GuiElement::GuiSizeMax, 30); \
    } while(0)
// Label with background and centered text, for section headings.
#define ADD_LABEL_BG(LABEL) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row->setSize(GuiElement::GuiSizeMax, 30)->setAttribute("layout", "horizontal"); \
        auto label = new GuiLabel(row, "", LABEL, 20); \
        label->addBackground()->setAlignment(sp::Alignment::Center)->setSize(GuiElement::GuiSizeMax, 30); \
    } while(0)
#define ADD_TEXT_TWEAK(LABEL, COMPONENT, VALUE) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row->setSize(GuiElement::GuiSizeMax, 30)->setAttribute("layout", "horizontal"); \
        auto label = new GuiLabel(row, "", LABEL, 20); \
        label->setAlignment(sp::Alignment::CenterRight)->setSize(GuiElement::GuiSizeMax, 30); \
        auto ui = new GuiTextTweak(row); \
        ui->update_func = [this]() -> string { auto v = entity.getComponent<COMPONENT>(); if (v) return v->VALUE; return ""; }; \
        ui->callback([this](string text) { auto v = entity.getComponent<COMPONENT>(); if (v) v->VALUE = text; }); \
    } while(0)
#define ADD_UPPER_TEXT_TWEAK(LABEL, COMPONENT, VALUE) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row->setSize(GuiElement::GuiSizeMax, 30)->setAttribute("layout", "horizontal"); \
        auto label = new GuiLabel(row, "", LABEL, 20); \
        label->setAlignment(sp::Alignment::CenterRight)->setSize(GuiElement::GuiSizeMax, 30); \
        auto ui = new GuiTextTweak(row); \
        ui->update_func = [this]() -> string { auto v = entity.getComponent<COMPONENT>(); if (v) return v->VALUE; return ""; }; \
        ui->callback([this](string text) { auto v = entity.getComponent<COMPONENT>(); if (v) v->VALUE = text.upper(); }); \
    } while(0)
#define ADD_MULTILINE_TEXT_TWEAK(LABEL, COMPONENT, VALUE) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row->setSize(GuiElement::GuiSizeMax, 120)->setAttribute("layout", "horizontal"); \
        auto label = new GuiLabel(row, "", LABEL, 20); \
        label->setAlignment(sp::Alignment::CenterRight)->setSize(GuiElement::GuiSizeMax, 30); \
        auto ui = new GuiTextTweak(row); \
        ui->setMultiline()->setSize(GuiElement::GuiSizeMax, GuiElement::GuiSizeMax); \
        ui->update_func = [this]() -> string { auto v = entity.getComponent<COMPONENT>(); if (v) return v->VALUE; return ""; }; \
        ui->callback([this](string text) { auto v = entity.getComponent<COMPONENT>(); if (v) v->VALUE = text; }); \
    } while(0)
#define ADD_NUM_TEXT_TWEAK(LABEL, COMPONENT, VALUE) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row->setSize(GuiElement::GuiSizeMax, 30)->setAttribute("layout", "horizontal"); \
        auto label = new GuiLabel(row, "", LABEL, 20); \
        label->setAlignment(sp::Alignment::CenterRight)->setSize(GuiElement::GuiSizeMax, 30); \
        auto ui = new GuiTextTweak(row); \
        ui->update_func = [this]() -> string { auto v = entity.getComponent<COMPONENT>(); if (v) return string(v->VALUE); return ""; }; \
        ui->callback([this](string text) { auto v = entity.getComponent<COMPONENT>(); if (v) v->VALUE = text.toFloat(); }); \
    } while(0)
// Use getter/setter functions to set a numeric text tweak.
#define ADD_NUM_TEXT_TWEAK_GS(LABEL, COMPONENT, GET, SET) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row->setSize(GuiElement::GuiSizeMax, 30)->setAttribute("layout", "horizontal"); \
        auto label = new GuiLabel(row, "", LABEL, 20); \
        label->setAlignment(sp::Alignment::CenterRight)->setSize(GuiElement::GuiSizeMax, 30); \
        auto ui = new GuiTextTweak(row); \
        ui->update_func = [this]() -> string { auto v = entity.getComponent<COMPONENT>(); if (v) return string(v->GET()); return ""; }; \
        ui->callback([this](string text) { auto v = entity.getComponent<COMPONENT>(); if (v) v->SET(text.toFloat()); }); \
    } while(0)
#define ADD_NUM_PRECISION_TEXT_TWEAK(LABEL, COMPONENT, VALUE) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row->setSize(GuiElement::GuiSizeMax, 30)->setAttribute("layout", "horizontal"); \
        auto label = new GuiLabel(row, "", LABEL, 20); \
        label->setAlignment(sp::Alignment::CenterRight)->setSize(GuiElement::GuiSizeMax, 30); \
        auto ui = new GuiTextTweak(row); \
        ui->update_func = [this]() -> string { auto v = entity.getComponent<COMPONENT>(); if (v) return string(v->VALUE, 3); return ""; }; \
        ui->callback([this](string text) { auto v = entity.getComponent<COMPONENT>(); if (v) v->VALUE = text.toFloat(); }); \
    } while(0)
#define ADD_NUM_SLIDER_TWEAK(LABEL, COMPONENT, MIN_VALUE, MAX_VALUE, VALUE) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row->setSize(GuiElement::GuiSizeMax, 30)->setAttribute("layout", "horizontal"); \
        auto label = new GuiLabel(row, "", LABEL, 20); \
        label->setAlignment(sp::Alignment::CenterRight)->setSize(GuiElement::GuiSizeMax, 30); \
        auto ui = new GuiSliderTweak(row, "", MIN_VALUE, MAX_VALUE, 0.0f, [this](float number) { auto v = entity.getComponent<COMPONENT>(); if (v) v->VALUE = number; }); \
        ui->addOverlay(2u, 20.0f); \
        ui->update_func = [this]() -> float { auto v = entity.getComponent<COMPONENT>(); if (v) return v->VALUE; return 0.0f; }; \
    } while(0)
#define ADD_NUM_SLIDER_TWEAK_GS(LABEL, COMPONENT, MIN_VALUE, MAX_VALUE, GET, SET) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row->setSize(GuiElement::GuiSizeMax, 30)->setAttribute("layout", "horizontal"); \
        auto label = new GuiLabel(row, "", LABEL, 20); \
        label->setAlignment(sp::Alignment::CenterRight)->setSize(GuiElement::GuiSizeMax, 30); \
        auto ui = new GuiSliderTweak(row, "", MIN_VALUE, MAX_VALUE, 0.0f, [this](float number) { auto v = entity.getComponent<COMPONENT>(); if (v) v->SET(number); }); \
        ui->addOverlay(2u, 20.0f); \
        ui->update_func = [this]() -> float { auto v = entity.getComponent<COMPONENT>(); if (v) return v->GET(); return 0.0f; }; \
    } while(0)
#define ADD_INT_SLIDER_TWEAK(LABEL, COMPONENT, MIN_VALUE, MAX_VALUE, VALUE) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row->setSize(GuiElement::GuiSizeMax, 30)->setAttribute("layout", "horizontal"); \
        auto label = new GuiLabel(row, "", LABEL, 20); \
        label->setAlignment(sp::Alignment::CenterRight)->setSize(GuiElement::GuiSizeMax, 30); \
        auto ui = new GuiSliderTweak(row, "", MIN_VALUE, MAX_VALUE, 0u, [this](float number) { auto v = entity.getComponent<COMPONENT>(); if (v) v->VALUE = number; }); \
        for (float i = MIN_VALUE; i <= MAX_VALUE; i++) \
            ui->addSnapValue(i, 0.5f); \
        ui->addOverlay(0u, 20.0f); \
        ui->update_func = [this]() -> float { auto v = entity.getComponent<COMPONENT>(); if (v) return v->VALUE; return 0u; }; \
    } while(0)
#define ADD_INT_SLIDER_TWEAK_GS(LABEL, COMPONENT, MIN_VALUE, MAX_VALUE, GET, SET) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row->setSize(GuiElement::GuiSizeMax, 30)->setAttribute("layout", "horizontal"); \
        auto label = new GuiLabel(row, "", LABEL, 20); \
        label->setAlignment(sp::Alignment::CenterRight)->setSize(GuiElement::GuiSizeMax, 30); \
        auto ui = new GuiSliderTweak(row, "", MIN_VALUE, MAX_VALUE, 0u, [this](float number) { auto v = entity.getComponent<COMPONENT>(); if (v) v->SET(number); }); \
        for (float i = MIN_VALUE; i <= MAX_VALUE; i++) \
            ui->addSnapValue(i, 0.5f); \
        ui->addOverlay(0u, 20.0f); \
        ui->update_func = [this]() -> float { auto v = entity.getComponent<COMPONENT>(); if (v) return v->GET(); return 0u; }; \
    } while(0)
#define ADD_INT_SLIDER_OVERLAY_TWEAK(LABEL, COMPONENT, MIN_VALUE, MAX_VALUE, VALUE, OFFSET, SCALE, PREFIX, SUFFIX, ALIGNMENT) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row->setSize(GuiElement::GuiSizeMax, 30)->setAttribute("layout", "horizontal"); \
        auto label = new GuiLabel(row, "", LABEL, 20); \
        label->setAlignment(sp::Alignment::CenterRight)->setSize(GuiElement::GuiSizeMax, 30); \
        auto ui = new GuiSliderTweak(row, "", MIN_VALUE, MAX_VALUE, 0u, [this](float number) { auto v = entity.getComponent<COMPONENT>(); if (v) v->VALUE = number; }); \
        for (float i = MIN_VALUE; i <= MAX_VALUE; i++) \
            ui->addSnapValue(i, 0.5f); \
        ui->addOverlay(0u, 20.0f, OFFSET, SCALE, PREFIX, SUFFIX, ALIGNMENT); \
        ui->update_func = [this]() -> float { auto v = entity.getComponent<COMPONENT>(); if (v) return v->VALUE; return 0u; }; \
    } while(0)
#define ADD_INT_SLIDER_OVERLAY_TWEAK_GS(LABEL, COMPONENT, MIN_VALUE, MAX_VALUE, GET, SET, OFFSET, SCALE, PREFIX, SUFFIX, ALIGNMENT) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row->setSize(GuiElement::GuiSizeMax, 30)->setAttribute("layout", "horizontal"); \
        auto label = new GuiLabel(row, "", LABEL, 20); \
        label->setAlignment(sp::Alignment::CenterRight)->setSize(GuiElement::GuiSizeMax, 30); \
        auto ui = new GuiSliderTweak(row, "", MIN_VALUE, MAX_VALUE, 0u, [this](float number) { auto v = entity.getComponent<COMPONENT>(); if (v) v->SET(number); }); \
        for (float i = MIN_VALUE; i <= MAX_VALUE; i++) \
            ui->addSnapValue(i, 0.5f); \
        ui->addOverlay(0u, 20.0f, OFFSET, SCALE, PREFIX, SUFFIX, ALIGNMENT); \
        ui->update_func = [this]() -> float { auto v = entity.getComponent<COMPONENT>(); if (v) return v->GET(); return 0u; }; \
    } while(0)
// Add a read-only progress bar to display a float runtime value for the given
// component.
#define ADD_NUM_BAR_TWEAK(LABEL, COMPONENT, MIN_VALUE, MAX_VALUE, VALUE) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row->setSize(GuiElement::GuiSizeMax, 30.0f)->setAttribute("layout", "horizontal"); \
        (new GuiLabel(row, "", LABEL, 20.0f))->setAlignment(sp::Alignment::CenterRight)->setSize(GuiElement::GuiSizeMax, GuiElement::GuiSizeMax); \
        auto ui = new GuiProgressbarTweak(row, "", MIN_VALUE, MAX_VALUE, 0.0f); \
        ui->update_func = [this]() -> float { \
            if (auto v = entity.getComponent<COMPONENT>()) return v->VALUE; \
            return 0.0f; \
        }; \
    } while(0)
// Use a getter function for a read-only progress bar displaying a float value.
#define ADD_NUM_BAR_TWEAK_GS(LABEL, COMPONENT, MIN_VALUE, MAX_VALUE, GET) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row->setSize(GuiElement::GuiSizeMax, 30.0f)->setAttribute("layout", "horizontal"); \
        (new GuiLabel(row, "", LABEL, 20.0f))->setAlignment(sp::Alignment::CenterRight)->setSize(GuiElement::GuiSizeMax, GuiElement::GuiSizeMax); \
        auto ui = new GuiProgressbarTweak(row, "", MIN_VALUE, MAX_VALUE, 0.0f); \
        ui->update_func = [this]() -> float { \
            if (auto v = entity.getComponent<COMPONENT>()) return v->GET(); \
            return 0.0f; \
        }; \
    } while(0)
#define ADD_BOOL_TWEAK(LABEL, COMPONENT, VALUE) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row->setSize(GuiElement::GuiSizeMax, 30)->setAttribute("layout", "horizontal"); \
        auto label = new GuiLabel(row, "", LABEL, 20); \
        label->setAlignment(sp::Alignment::CenterRight)->setSize(GuiElement::GuiSizeMax, 30); \
        auto ui = new GuiToggleTweak(row, "", [this](bool value) { auto v = entity.getComponent<COMPONENT>(); if (v) v->VALUE = value; }); \
        ui->update_func = [this]() -> bool { auto v = entity.getComponent<COMPONENT>(); if (v) return v->VALUE; return false; }; \
    } while(0)
// Use getter/setter functions to set a boolean tweak.
#define ADD_BOOL_TWEAK_GS(LABEL, COMPONENT, GET, SET) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row->setSize(GuiElement::GuiSizeMax, 30)->setAttribute("layout", "horizontal"); \
        auto label = new GuiLabel(row, "", LABEL, 20); \
        label->setAlignment(sp::Alignment::CenterRight)->setSize(GuiElement::GuiSizeMax, 30); \
        auto ui = new GuiToggleTweak(row, "", [this](bool value) { auto v = entity.getComponent<COMPONENT>(); if (v) v->SET(value); }); \
        ui->update_func = [this]() -> bool { auto v = entity.getComponent<COMPONENT>(); if (v) return v->GET(); return false; }; \
    } while(0)
// Add fields to tweak a float X/Y-coordinate value for the given component.
#define ADD_VEC2_TWEAK(LABEL, COMPONENT, VALUE, PRECISION) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row->setSize(GuiElement::GuiSizeMax, 30.0f)->setAttribute("layout", "horizontal"); \
        (new GuiLabel(row, "", LABEL, 20.0f))->setAlignment(sp::Alignment::CenterRight)->setSize(GuiElement::GuiSizeMax, GuiElement::GuiSizeMax); \
        auto ui = new GuiVec2Tweak(row); \
        ui->setDisplayPrecision(PRECISION); \
        ui->update_func = [this, ui]() -> glm::vec2 { \
            if (auto v = entity.getComponent<COMPONENT>()) return v->VALUE; \
            return glm::vec2(ui->x_input->getText().toFloat(), ui->y_input->getText().toFloat()); \
        }; \
        ui->callback = [this](glm::vec2 val) { \
            if (auto v = entity.getComponent<COMPONENT>()) v->VALUE = val; \
        }; \
    } while(0)
#define ADD_VEC2_TWEAK_GS(LABEL, COMPONENT, GET, SET, PRECISION) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row->setSize(GuiElement::GuiSizeMax, 30.0f)->setAttribute("layout", "horizontal"); \
        (new GuiLabel(row, "", LABEL, 20.0f))->setAlignment(sp::Alignment::CenterRight)->setSize(GuiElement::GuiSizeMax, GuiElement::GuiSizeMax); \
        auto ui = new GuiVec2Tweak(row); \
        ui->setDisplayPrecision(PRECISION); \
        ui->update_func = [this, ui]() -> glm::vec2 { \
            if (auto v = entity.getComponent<COMPONENT>()) return v->GET(); \
            return glm::vec2(ui->x_input->getText().toFloat(), ui->y_input->getText().toFloat()); \
        }; \
        ui->callback = [this](glm::vec2 val) { \
            if (auto v = entity.getComponent<COMPONENT>()) v->SET(val); \
        }; \
    } while(0)
// Add fields to tweak a float value and its corresponding maximum value.
#define ADD_VALUE_MAX_TWEAK(LABEL, COMPONENT, VALUE, MAX_VALUE, PRECISION) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row->setSize(GuiElement::GuiSizeMax, 30.0f)->setAttribute("layout", "horizontal"); \
        (new GuiLabel(row, "", LABEL, 20.0f))->setAlignment(sp::Alignment::CenterRight)->setSize(GuiElement::GuiSizeMax, GuiElement::GuiSizeMax); \
        auto ui = new GuiValueMaxTweak(row); \
        ui->setDisplayPrecision(PRECISION); \
        ui->val_update_func = [this, ui]() -> float { if (auto v = entity.getComponent<COMPONENT>()) return static_cast<float>(v->VALUE); return ui->val_input->getText().toFloat(); }; \
        ui->max_update_func = [this, ui]() -> float { if (auto v = entity.getComponent<COMPONENT>()) return static_cast<float>(v->MAX_VALUE); return ui->max_input->getText().toFloat(); }; \
        ui->val_callback = [this](float val) { if (auto v = entity.getComponent<COMPONENT>()) { val = std::min(val, static_cast<float>(v->MAX_VALUE)); v->VALUE = static_cast<std::remove_reference_t<decltype(v->VALUE)>>(val); } }; \
        ui->max_callback = [this](float val) { if (auto v = entity.getComponent<COMPONENT>()) v->MAX_VALUE = static_cast<std::remove_reference_t<decltype(v->MAX_VALUE)>>(val); }; \
    } while(0)
#define ADD_VECTOR(LABEL, COMPONENT, VECTOR) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row->setSize(GuiElement::GuiSizeMax, 30)->setAttribute("layout", "horizontal"); \
        auto label = new GuiLabel(row, "", LABEL, 20); \
        label->setAlignment(sp::Alignment::CenterRight)->setSize(GuiElement::GuiSizeMax, 30); \
        vector_selector = new GuiVectorTweak(row, "VECTOR_SELECTOR"); \
        vector_selector->update_func = [this]() -> size_t { auto v = entity.getComponent<COMPONENT>(); if (v) return v->VECTOR.size(); return 0; }; \
        auto add = new GuiButton(row, "", "Add", [this, vector_selector](){ auto v = entity.getComponent<COMPONENT>(); if (v) { v->VECTOR.emplace_back(); vector_selector->setSelectionIndex(v->VECTOR.size()); } }); \
        add->setTextSize(20)->setSize(50, 30); \
        auto del = new GuiButton(row, "", "Del", [this](){ auto v = entity.getComponent<COMPONENT>(); if (v && v->VECTOR.size() > 0) v->VECTOR.pop_back(); }); \
        del->setTextSize(20)->setSize(50, 30); \
    } while(0)
#define ADD_VECTOR_NUM_TEXT_TWEAK(LABEL, COMPONENT, VECTOR, VALUE) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row->setSize(GuiElement::GuiSizeMax, 30)->setAttribute("layout", "horizontal"); \
        auto label = new GuiLabel(row, "", LABEL, 20); \
        label->setAlignment(sp::Alignment::CenterRight)->setSize(GuiElement::GuiSizeMax, 30); \
        auto ui = new GuiTextTweak(row); \
        ui->update_func = [this, vector_selector]() -> string { auto v = entity.getComponent<COMPONENT>(); \
            if (v && vector_selector->getSelectionIndex() >= 0 && vector_selector->getSelectionIndex() < int(v->VECTOR.size())) \
                return string(v->VECTOR[vector_selector->getSelectionIndex()].VALUE); \
            return ""; \
        }; \
        ui->callback([this, vector_selector](string text) { auto v = entity.getComponent<COMPONENT>(); \
            if (v && vector_selector->getSelectionIndex() >= 0 && vector_selector->getSelectionIndex() < int(v->VECTOR.size())) \
                v->VECTOR[vector_selector->getSelectionIndex()].VALUE = text.toFloat(); \
        }); \
    } while(0)
// Use getter/setter functions to set a numeric text tweak for a vector member.
#define ADD_VECTOR_NUM_TEXT_TWEAK_GS(LABEL, COMPONENT, VECTOR, GET, SET) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row->setSize(GuiElement::GuiSizeMax, 30)->setAttribute("layout", "horizontal"); \
        auto label = new GuiLabel(row, "", LABEL, 20); \
        label->setAlignment(sp::Alignment::CenterRight)->setSize(GuiElement::GuiSizeMax, 30); \
        auto ui = new GuiTextTweak(row); \
        ui->update_func = [this, vector_selector]() -> string { auto v = entity.getComponent<COMPONENT>(); \
            if (v && vector_selector->getSelectionIndex() >= 0 && vector_selector->getSelectionIndex() < int(v->VECTOR.size())) \
                return string(v->VECTOR[vector_selector->getSelectionIndex()].GET()); \
            return ""; \
        }; \
        ui->callback([this, vector_selector](string text) { auto v = entity.getComponent<COMPONENT>(); \
            if (v && vector_selector->getSelectionIndex() >= 0 && vector_selector->getSelectionIndex() < int(v->VECTOR.size())) \
                v->VECTOR[vector_selector->getSelectionIndex()].SET(text.toFloat()); \
        }); \
    } while(0)
#define ADD_VECTOR_BOOL_TWEAK(LABEL, COMPONENT, VECTOR, VALUE) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row->setSize(GuiElement::GuiSizeMax, 30)->setAttribute("layout", "horizontal"); \
        auto label = new GuiLabel(row, "", LABEL, 20); \
        label->setAlignment(sp::Alignment::CenterRight)->setSize(GuiElement::GuiSizeMax, 30); \
        auto ui = new GuiToggleTweak(row, "", [this, vector_selector](bool value) { auto v = entity.getComponent<COMPONENT>(); \
            if (v && vector_selector->getSelectionIndex() >= 0 && vector_selector->getSelectionIndex() < int(v->VECTOR.size())) \
                v->VECTOR[vector_selector->getSelectionIndex()].VALUE = value; }); \
        ui->update_func = [this, vector_selector]() -> bool { auto v = entity.getComponent<COMPONENT>(); \
            if (v && vector_selector->getSelectionIndex() >= 0 && vector_selector->getSelectionIndex() < int(v->VECTOR.size())) \
                return v->VECTOR[vector_selector->getSelectionIndex()]->VALUE; \
            return false; }; \
    } while(0)
// Add text fields to tweak a float value and its corresponding maximum value
// in a vector of the given component.
#define ADD_VECTOR_VALUE_MAX_TWEAK(LABEL, COMPONENT, VECTOR, VALUE, MAX_VALUE, PRECISION) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row->setSize(GuiElement::GuiSizeMax, 30.0f)->setAttribute("layout", "horizontal"); \
        (new GuiLabel(row, "", LABEL, 20.0f))->setAlignment(sp::Alignment::CenterRight)->setSize(GuiElement::GuiSizeMax, GuiElement::GuiSizeMax); \
        auto ui = new GuiValueMaxTweak(row); \
        ui->setDisplayPrecision(PRECISION); \
        ui->val_update_func = [this, vector_selector, ui]() -> float { auto v = entity.getComponent<COMPONENT>(); \
            if (v && vector_selector->getSelectionIndex() >= 0 && vector_selector->getSelectionIndex() < static_cast<int>(v->VECTOR.size())) \
                return static_cast<float>(v->VECTOR[vector_selector->getSelectionIndex()].VALUE); \
            return ui->val_input->getText().toFloat(); }; \
        ui->max_update_func = [this, vector_selector, ui]() -> float { auto v = entity.getComponent<COMPONENT>(); \
            if (v && vector_selector->getSelectionIndex() >= 0 && vector_selector->getSelectionIndex() < static_cast<int>(v->VECTOR.size())) \
                return static_cast<float>(v->VECTOR[vector_selector->getSelectionIndex()].MAX_VALUE); \
            return ui->max_input->getText().toFloat(); }; \
        ui->val_callback = [this, vector_selector](float val) { auto v = entity.getComponent<COMPONENT>(); \
            if (v && vector_selector->getSelectionIndex() >= 0 && vector_selector->getSelectionIndex() < static_cast<int>(v->VECTOR.size())) \
                v->VECTOR[vector_selector->getSelectionIndex()].VALUE = static_cast<std::remove_reference_t<decltype(v->VECTOR[0].VALUE)>>(val); }; \
        ui->max_callback = [this, vector_selector](float val) { auto v = entity.getComponent<COMPONENT>(); \
            if (v && vector_selector->getSelectionIndex() >= 0 && vector_selector->getSelectionIndex() < static_cast<int>(v->VECTOR.size())) \
                v->VECTOR[vector_selector->getSelectionIndex()].MAX_VALUE = static_cast<std::remove_reference_t<decltype(v->VECTOR[0].MAX_VALUE)>>(val); }; \
    } while(0)
#define ADD_VECTOR_TOGGLE_MASK_TWEAK(LABEL, COMPONENT, VECTOR, VALUE, MASK) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row->setSize(GuiElement::GuiSizeMax, 30)->setAttribute("layout", "horizontal"); \
        auto label = new GuiLabel(row, "", LABEL, 20); \
        label->setAlignment(sp::Alignment::CenterRight)->setSize(GuiElement::GuiSizeMax, 30); \
        auto ui = new GuiToggleTweak(row, "", [this, vector_selector](bool value) { auto v = entity.getComponent<COMPONENT>(); \
            if (v && vector_selector->getSelectionIndex() >= 0 && vector_selector->getSelectionIndex() < int(v->VECTOR.size())) { \
                if (value) v->VECTOR[vector_selector->getSelectionIndex()].VALUE |= (MASK); else v->VECTOR[vector_selector->getSelectionIndex()].VALUE &=~(MASK); } \
            }); \
        ui->update_func = [this, vector_selector]() -> bool { auto v = entity.getComponent<COMPONENT>(); \
            if (v && vector_selector->getSelectionIndex() >= 0 && vector_selector->getSelectionIndex() < int(v->VECTOR.size())) \
                return v->VECTOR[vector_selector->getSelectionIndex()].VALUE & (MASK); \
            return false; }; \
    } while(0)
#define ADD_VECTOR_NUM_SLIDER_TWEAK(LABEL, COMPONENT, VECTOR, MIN_VALUE, MAX_VALUE, VALUE) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row->setSize(GuiElement::GuiSizeMax, 30)->setAttribute("layout", "horizontal"); \
        auto label = new GuiLabel(row, "", LABEL, 20); \
        label->setAlignment(sp::Alignment::CenterRight)->setSize(GuiElement::GuiSizeMax, 30); \
        auto ui = new GuiSliderTweak(row, "", MIN_VALUE, MAX_VALUE, 0.0f, [this, vector_selector](float number) { \
            auto v = entity.getComponent<COMPONENT>(); \
            if (v && vector_selector->getSelectionIndex() >= 0 && vector_selector->getSelectionIndex() < int(v->VECTOR.size())) \
                v->VECTOR[vector_selector->getSelectionIndex()].VALUE = number; \
        }); \
        ui->addOverlay(2u, 20.0f); \
        ui->update_func = [this, vector_selector]() -> float { auto v = entity.getComponent<COMPONENT>(); \
            if (v && vector_selector->getSelectionIndex() >= 0 && vector_selector->getSelectionIndex() < int(v->VECTOR.size())) \
                return v->VECTOR[vector_selector->getSelectionIndex()].VALUE; \
            return 0.0f; \
        }; \
    } while(0)
// Use getter/setter functions to set a float slider tweak.
#define ADD_VECTOR_NUM_SLIDER_TWEAK_GS(LABEL, COMPONENT, VECTOR, MIN_VALUE, MAX_VALUE, GET, SET) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row->setSize(GuiElement::GuiSizeMax, 30)->setAttribute("layout", "horizontal"); \
        auto label = new GuiLabel(row, "", LABEL, 20); \
        label->setAlignment(sp::Alignment::CenterRight)->setSize(GuiElement::GuiSizeMax, 30); \
        auto ui = new GuiSliderTweak(row, "", MIN_VALUE, MAX_VALUE, 0.0f, [this, vector_selector](float number) { \
            auto v = entity.getComponent<COMPONENT>(); \
            if (v && vector_selector->getSelectionIndex() >= 0 && vector_selector->getSelectionIndex() < int(v->VECTOR.size())) \
                v->VECTOR[vector_selector->getSelectionIndex()].SET(number); \
        }); \
        ui->addOverlay(2u, 20.0f); \
        ui->update_func = [this, vector_selector]() -> float { auto v = entity.getComponent<COMPONENT>(); \
            if (v && vector_selector->getSelectionIndex() >= 0 && vector_selector->getSelectionIndex() < int(v->VECTOR.size())) \
                return v->VECTOR[vector_selector->getSelectionIndex()].GET(); \
            return 0.0f; \
        }; \
    } while(0)
// Add a rotation dial to tweak a 0-360 float value in a vector of the given
// component.
#define ADD_VECTOR_ROTATION_TWEAK(LABEL, COMPONENT, VECTOR, VALUE) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row->setSize(GuiElement::GuiSizeMax, 60.0f)->setAttribute("layout", "horizontal"); \
        (new GuiLabel(row, "", LABEL, 20.0f))->setAlignment(sp::Alignment::CenterRight)->setSize(GuiElement::GuiSizeMax, GuiElement::GuiSizeMax); \
        auto ui = new GuiRotationDialTweak(row); \
        ui->update_func = [this, vector_selector, ui]() -> float { auto v = entity.getComponent<COMPONENT>(); \
            if (v && vector_selector->getSelectionIndex() >= 0 && vector_selector->getSelectionIndex() < static_cast<int>(v->VECTOR.size())) { \
                auto& value = v->VECTOR[vector_selector->getSelectionIndex()].VALUE; \
                float normalized = normalizeAngle(value); \
                if (normalized != value) value = static_cast<std::remove_reference_t<decltype(v->VECTOR[0].VALUE)>>(normalized); \
                return normalized; \
            } \
            return normalizeAngle(ui->value_entry->getText().toFloat()); }; \
        ui->callback = [this, vector_selector](float val) { auto v = entity.getComponent<COMPONENT>(); \
            if (v && vector_selector->getSelectionIndex() >= 0 && vector_selector->getSelectionIndex() < static_cast<int>(v->VECTOR.size())) \
                v->VECTOR[vector_selector->getSelectionIndex()].VALUE = static_cast<std::remove_reference_t<decltype(v->VECTOR[0].VALUE)>>(normalizeAngle(val)); }; \
    } while(0)
#define ADD_VECTOR_ROTATION_TWEAK_GS(LABEL, COMPONENT, VECTOR, GET, SET) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row->setSize(GuiElement::GuiSizeMax, 60.0f)->setAttribute("layout", "horizontal"); \
        (new GuiLabel(row, "", LABEL, 20.0f))->setAlignment(sp::Alignment::CenterRight)->setSize(GuiElement::GuiSizeMax, GuiElement::GuiSizeMax); \
        auto ui = new GuiRotationDialTweak(row); \
        ui->update_func = [this, vector_selector, ui]() -> float { auto v = entity.getComponent<COMPONENT>(); \
            if (v && vector_selector->getSelectionIndex() >= 0 && vector_selector->getSelectionIndex() < static_cast<int>(v->VECTOR.size())) { \
                auto value = v->VECTOR[vector_selector->getSelectionIndex()].GET(); \
                float normalized = normalizeAngle(value); \
                if (normalized != value) v->VECTOR[vector_selector->getSelectionIndex()].SET(static_cast<std::remove_reference_t<decltype(v->VECTOR[0].GET())>>(normalized)); \
                return normalized; \
            } \
            return normalizeAngle(ui->value_entry->getText().toFloat()); }; \
        ui->callback = [this, vector_selector](float val) { auto v = entity.getComponent<COMPONENT>(); \
            if (v && vector_selector->getSelectionIndex() >= 0 && vector_selector->getSelectionIndex() < static_cast<int>(v->VECTOR.size())) \
                v->VECTOR[vector_selector->getSelectionIndex()].SET(static_cast<std::remove_reference_t<decltype(v->VECTOR[0].GET())>>(normalizeAngle(val))); }; \
    } while(0)
#define ADD_VECTOR_ENUM_TWEAK(LABEL, COMPONENT, VECTOR, VALUE, MIN_VALUE, MAX_VALUE, STRING_CONVERT_FUNCTION) do { \
        auto row = new GuiElement(new_page->tweaks, ""); \
        row->setSize(GuiElement::GuiSizeMax, 30)->setAttribute("layout", "horizontal"); \
        auto label = new GuiLabel(row, "", LABEL, 20); \
        label->setAlignment(sp::Alignment::CenterRight)->setSize(GuiElement::GuiSizeMax, 30); \
        auto ui = new GuiSelectorTweak(row, "", [this, vector_selector](int index, string value) { auto v = entity.getComponent<COMPONENT>(); \
            if (v && vector_selector->getSelectionIndex() >= 0 && vector_selector->getSelectionIndex() < int(v->VECTOR.size())) \
                v->VECTOR[vector_selector->getSelectionIndex()].VALUE = static_cast<decltype(decltype(COMPONENT::VECTOR)::value_type::VALUE)>(index + MIN_VALUE); \
        }); \
        for(int enum_value=MIN_VALUE; enum_value<=MAX_VALUE; enum_value++) \
            ui->addEntry(STRING_CONVERT_FUNCTION(static_cast<decltype(decltype(COMPONENT::VECTOR)::value_type::VALUE)>(enum_value)), string(enum_value)); \
        ui->update_func = [this, vector_selector]() -> float { auto v = entity.getComponent<COMPONENT>(); \
            if (v && vector_selector->getSelectionIndex() >= 0 && vector_selector->getSelectionIndex() < int(v->VECTOR.size())) \
                return int(v->VECTOR[vector_selector->getSelectionIndex()].VALUE) - int(MIN_VALUE); \
            return -1; \
        }; \
    } while(0)
#define ADD_SHIP_SYSTEM_TWEAK(COMPONENT) \
      ADD_VALUE_MAX_TWEAK(tr("tweak-text", "Health:"), COMPONENT, health, health_max, 1); \
      ADD_NUM_SLIDER_TWEAK(tr("tweak-text", "Heat:"), COMPONENT, 0.0f, 1.0f, heat_level); \
      ADD_BOOL_TWEAK(tr("tweak-text", "Can be hacked"), COMPONENT, can_be_hacked); \
      ADD_NUM_BAR_TWEAK(tr("tweak-text", "Power level:"), COMPONENT, 0.0f, 3.0f, power_level); \
      ADD_NUM_SLIDER_TWEAK(tr("tweak-text", "Power request:"), COMPONENT, 0.0f, 3.0f, power_request); \
      ADD_NUM_BAR_TWEAK(tr("tweak-text", "Coolant level:"), COMPONENT, 0.0f, 10.0f, coolant_level); \
      ADD_NUM_SLIDER_TWEAK(tr("tweak-text", "Coolant request:"), COMPONENT, 0.0f, 10.0f, coolant_request); \
      ADD_NUM_SLIDER_TWEAK(tr("tweak-text", "Hacked:"), COMPONENT, 0.0f, 1.0f, hacked_level); \
      ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Energy rate factor:"), COMPONENT, power_factor); \
      { \
          auto row = new GuiElement(new_page->tweaks, ""); \
          row->setSize(GuiElement::GuiSizeMax, 30.0f)->setAttribute("layout", "horizontal"); \
          (new GuiLabel(row, "", tr("tweak-text", "Value x power level x 0.08 = energy drained/sec"), 20.0f))->setAlignment(sp::Alignment::CenterRight)->setSize(GuiElement::GuiSizeMax, GuiElement::GuiSizeMax); \
      } \
      ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Heat added/sec:"), COMPONENT, heat_add_rate_per_second); \
      ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Coolant change/sec:"), COMPONENT, coolant_change_rate_per_second); \
      ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Power change/sec:"), COMPONENT, power_change_rate_per_second); \
      ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Auto repair/sec:"), COMPONENT, auto_repair_per_second); \
      ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Overheat damage/sec:"), COMPONENT, damage_per_second_on_overheat);
// As ADD_SHIP_SYSTEM_TWEAK, but for a ShipSystem that is a member of another
// component (i.e. front/rear shields as ship systems of the Shields component)
#define ADD_SHIP_SUBSYSTEM_TWEAK(COMPONENT, SUBSYSTEM) \
      ADD_VALUE_MAX_TWEAK(tr("tweak-text", "Health:"), COMPONENT, SUBSYSTEM.health, SUBSYSTEM.health_max, 1); \
      ADD_NUM_SLIDER_TWEAK(tr("tweak-text", "Heat:"), COMPONENT, 0.0f, 1.0f, SUBSYSTEM.heat_level); \
      ADD_BOOL_TWEAK(tr("tweak-text", "Can be hacked"), COMPONENT, SUBSYSTEM.can_be_hacked); \
      ADD_NUM_BAR_TWEAK(tr("tweak-text", "Power level:"), COMPONENT, 0.0f, 3.0f, SUBSYSTEM.power_level); \
      ADD_NUM_SLIDER_TWEAK(tr("tweak-text", "Power request:"), COMPONENT, 0.0f, 3.0f, SUBSYSTEM.power_request); \
      ADD_NUM_BAR_TWEAK(tr("tweak-text", "Coolant level:"), COMPONENT, 0.0f, 10.0f, SUBSYSTEM.coolant_level); \
      ADD_NUM_SLIDER_TWEAK(tr("tweak-text", "Coolant request:"), COMPONENT, 0.0f, 10.0f, SUBSYSTEM.coolant_request); \
      ADD_NUM_SLIDER_TWEAK(tr("tweak-text", "Hacked:"), COMPONENT, 0.0f, 1.0f, SUBSYSTEM.hacked_level); \
      ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Energy rate factor:"), COMPONENT, SUBSYSTEM.power_factor); \
      { \
          auto row = new GuiElement(new_page->tweaks, ""); \
          row->setSize(GuiElement::GuiSizeMax, 30.0f)->setAttribute("layout", "horizontal"); \
          (new GuiLabel(row, "", tr("tweak-text", "Value x power level x 0.08 = energy drained/sec"), 20.0f))->setAlignment(sp::Alignment::CenterRight)->setSize(GuiElement::GuiSizeMax, GuiElement::GuiSizeMax); \
      } \
      ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Heat added/sec:"), COMPONENT, SUBSYSTEM.heat_add_rate_per_second); \
      ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Coolant change/sec:"), COMPONENT, SUBSYSTEM.coolant_change_rate_per_second); \
      ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Power change/sec:"), COMPONENT, SUBSYSTEM.power_change_rate_per_second); \
      ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Auto repair/sec:"), COMPONENT, SUBSYSTEM.auto_repair_per_second); \
      ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Overheat damage/sec:"), COMPONENT, SUBSYSTEM.damage_per_second_on_overheat);

// Add a tweak preview to the page for a given entity.
static void addEntityTweakPreview(GuiTweakPage* page, std::function<sp::ecs::Entity()> get_entity, GuiEntityTweakPreview::ShowDetails show_options)
{
    auto preview = new GuiEntityTweakPreview(page);
    preview
        ->setPosition(0.0f, 0.0f, sp::Alignment::BottomLeft)
        ->setSize(250.0f, 250.0f);
    preview->getEntity = get_entity;
    preview->show_options = show_options;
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

    GuiElement* component_column = new GuiElement(content, "COMPONENTS");
    component_column
        ->setSize(300.0f, GuiElement::GuiSizeMax)
        ->setAttribute("layout", "vertical");

    // Navigation groups for tweak pages.
    const string identity_group = tr("tweak-group", "Identity");
    const string position_movement_group = tr("tweak-group", "Position & movement");
    const string combat_group = tr("tweak-group", "Combat");
    const string ship_systems_group = tr("tweak-group", "Ship systems");
    const string player_group = tr("tweak-group", "Player");
    const string sensors_group = tr("tweak-group", "Sensors");
    const string comms_docking_group = tr("tweak-group", "Comms & docking");
    const string countermeasures_group = tr("tweak-group", "Countermeasures");
    const string world_group = tr("tweak-group", "World");

    component_groups = {
        {identity_group, {}},
        {position_movement_group, {}},
        {combat_group, {}},
        {ship_systems_group, {}},
        {player_group, {}},
        {sensors_group, {}},
        {comms_docking_group, {}},
        {countermeasures_group, {}},
        {world_group, {}}
    };

    search_filter = new GuiTextEntry(component_column, "COMPONENT_SEARCH", "");
    search_filter
        ->callback(
            [this](string value)
            {
                if (value.empty())
                    showGroups();
                else
                    showSearchResults(value);
            }
        )
        ->setTextSize(20.0f)
        ->setSize(GuiElement::GuiSizeMax, 30.0f);

    show_existing_toggle = new GuiButton(component_column, "SHOW_ASSIGNED_TOGGLE", tr("tweak-text", "Show only assigned components"),
        [this]()
        {
            show_only_existing = !show_only_existing;
            show_existing_toggle
                ->setStyle(show_only_existing ? "button.toggle.on" : "button.toggle.off");

            switch (nav_mode)
            {
            case NavMode::Search:
                showSearchResults(search_filter->getText());
                break;
            case NavMode::GroupComponents:
                showGroupComponents(current_group_index);
                break;
            case NavMode::Groups:
                showGroups();
                break;
            }
        }
    );
    show_existing_toggle
        ->setTextSize(20.0f)
        ->setStyle("button.toggle.off")
        ->setSize(GuiElement::GuiSizeMax, 30.0f);

    const string component_groups_text = tr("tweak-text", "Component groups");
    component_label = new GuiLabel(component_column, "", component_groups_text, 30.0f);
    component_label
        ->addBackground()
        ->setSize(GuiElement::GuiSizeMax, 50.0f);

    component_list = new GuiListbox(component_column, "",
        [this](int index, string value)
        {
            // Navigation is by group, then by group members, or directly
            // to a page from the search results.
            if (nav_mode == NavMode::Search)
            {
                if (index >= 0 && index < static_cast<int>(search_result_indices.size()))
                {
                    const int page_index = search_result_indices[index];
                    for (GuiTweakPage* page : pages) page->hide();
                    pages[page_index]->show();
                }
            }
            else if (nav_mode == NavMode::Groups)
            {
                if (index >= 0 && index < static_cast<int>(filtered_group_indices.size()))
                {
                    showGroupComponents(filtered_group_indices[index]);
                }
            }
            else if (index == 0)
            {
                showGroups();
            }
            else if (index >= 1 && index - 1 < static_cast<int>(filtered_indices.size()))
            {
                const int page_index = filtered_indices[index - 1];
                for (GuiTweakPage* page : pages) page->hide();
                pages[page_index]->show();
            }
        }
    );
    component_list
        ->setSize(GuiElement::GuiSizeMax, GuiElement::GuiSizeMax);

    GuiTweakPage* new_page;
    GuiVectorTweak* vector_selector;

    // Tag the most recently created tweak page with a group. Must be called
    // after the page's ADD_PAGE and before the next one. Can be called multiple
    // times on a page to add it to multiple groups.
    auto addPageToGroup = [this](const string& group_name)
    {
        const int page_index = static_cast<int>(pages.size()) - 1;
        if (page_index < 0)
        {
            LOG(Error, "[gm-tweak] Tried to tag a tweak page before any page was created: ", group_name);
            return;
        }
        for (auto& group : component_groups)
        {
            if (group.name == group_name)
            {
                if (std::find(group.page_indices.begin(), group.page_indices.end(), page_index) == group.page_indices.end())
                    group.page_indices.push_back(page_index);
                return;
            }
        }
        LOG(Error, "[gm-tweak] Unknown tweak page group: ", group_name);
    };

    //Science Description component
    ADD_PAGE(tr("tweak-tab", "Science Description"), ScienceDescription);
    ADD_LABEL(tr("tweak-text", "Entity will be fully scanned from the start, unless a Scan State component is added"));
    ADD_MULTILINE_TEXT_TWEAK(tr("tweak-text", "Not scanned:"), ScienceDescription, not_scanned);
    ADD_MULTILINE_TEXT_TWEAK(tr("tweak-text", "Friend or Foe identified:"), ScienceDescription, friend_or_foe_identified);
    ADD_MULTILINE_TEXT_TWEAK(tr("tweak-text", "Simple scan:"), ScienceDescription, simple_scan);
    ADD_MULTILINE_TEXT_TWEAK(tr("tweak-text", "Fully scanned:"), ScienceDescription, full_scan);
    addPageToGroup(sensors_group);

    //Scan State component
    ADD_PAGE(tr("tweak-tab", "Scan State"), ScanState);
    ADD_BOOL_TWEAK(tr("tweak-text", "Allow simple scan:"), ScanState, allow_simple_scan);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Scan Complexity:"), ScanState, complexity);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Scan Depth:"), ScanState, depth);
    addPageToGroup(sensors_group);

    // Transform component, custom implementation since it uses functions
    // instead of direct access to members
    ADD_PAGE(tr("tweak-tab", "Transform"), sp::Transform);
    addEntityTweakPreview(new_page, [this]() { return entity; }, GuiEntityTweakPreview::ShowDetails::None);
    ADD_VEC2_TWEAK_GS(tr("tweak-text", "Position:"), sp::Transform, getPosition, setPosition, 1);
    {
        // Heading dial. The transform stores rotation, where 0 points east,
        // while headings are measured with 0 pointing north. So display
        // rotation + 90 and convert back when writing the value.
        auto row = new GuiElement(new_page->tweaks, "");
        row
            ->setSize(GuiElement::GuiSizeMax, 60.0f)
            ->setAttribute("layout", "horizontal");
        auto label = new GuiLabel(row, "", tr("tweak-text", "Heading:"), 20.0f);
        label
            ->setAlignment(sp::Alignment::CenterRight)
            ->setSize(GuiElement::GuiSizeMax, 30.0f);
        auto ui = new GuiRotationDialTweak(row);
        ui->update_func = [this, ui]() -> float
        {
            if (auto t = entity.getComponent<sp::Transform>())
                return normalizeAngle(t->getRotation() + 90.0f);

            return normalizeAngle(ui->value_entry->getText().toFloat());
        };
        ui->callback = [this](float heading)
        {
            if (auto t = entity.getComponent<sp::Transform>())
                t->setRotation(normalizeAngle(heading - 90.0f));
        };
    }
    addPageToGroup(position_movement_group);

    // Physics component
    ADD_PAGE(tr("tweak-tab", "Physics"), sp::Physics);
    // TODO: Figure out how to set Physics values
    addPageToGroup(position_movement_group);

    ADD_PAGE(tr("tweak-tab", "Callsign"), CallSign);
    ADD_TEXT_TWEAK(tr("tweak-text", "Callsign:"), CallSign, callsign);
    addPageToGroup(identity_group);

    ADD_PAGE(tr("tweak-tab", "Type name"), TypeName);
    ADD_TEXT_TWEAK(tr("tweak-text", "Type name:"), TypeName, type_name);
    ADD_TEXT_TWEAK(tr("tweak-text", "Localized:"), TypeName, localized);
    addPageToGroup(identity_group);

    ADD_PAGE(tr("tweak-tab", "Coolant"), Coolant);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Max:"), Coolant, max);
    // Max coolant per system is a static constant and cannot be tweaked.
    ADD_BOOL_TWEAK(tr("tweak-text", "Auto levels:"), Coolant, auto_levels);
    addPageToGroup(ship_systems_group);

    ADD_PAGE(tr("tweak-tab", "Hull"), Hull);
    ADD_VALUE_MAX_TWEAK(tr("tweak-text", "Hull (current/max):"), Hull, current, max, 1);
    ADD_BOOL_TWEAK(tr("tweak-text", "Allow destruction:"), Hull, allow_destruction);
    ADD_NUM_BAR_TWEAK(tr("tweak-text", "Damage indicator:"), Hull, 0.0f, 1.5f, damage_indicator);
    addPageToGroup(combat_group);

    ADD_PAGE(tr("tweak-tab", "Impulse engine"), ImpulseEngine);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Speed forward:"), ImpulseEngine, max_speed_forward);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Speed reverse:"), ImpulseEngine, max_speed_reverse);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Acceleration forward:"), ImpulseEngine, acceleration_forward);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Acceleration reverse:"), ImpulseEngine, acceleration_reverse);
    ADD_LABEL(tr("tweak-text", "Impulse engine system"));
    ADD_SHIP_SYSTEM_TWEAK(ImpulseEngine);
    addPageToGroup(position_movement_group);
    addPageToGroup(ship_systems_group);

    ADD_PAGE(tr("tweak-tab", "Maneuvering thrusters"), ManeuveringThrusters);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Rotational speed:"), ManeuveringThrusters, speed);
    ADD_LABEL(tr("tweak-text", "Maneuvering thrusters system"));
    ADD_SHIP_SYSTEM_TWEAK(ManeuveringThrusters);
    addPageToGroup(position_movement_group);
    addPageToGroup(ship_systems_group);

    ADD_PAGE(tr("tweak-tab", "Combat thrusters"), CombatManeuveringThrusters);
    ADD_NUM_SLIDER_TWEAK(tr("tweak-text", "Charge available:"), CombatManeuveringThrusters, 0.0f, 1.0f, charge);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Recharge from 0 in sec.:"), CombatManeuveringThrusters, charge_time);
    ADD_LABEL_BG(tr("tweak-text", "Boost"));
    ADD_NUM_SLIDER_TWEAK(tr("tweak-text", "Boost request:"), CombatManeuveringThrusters, 0.0f, 1.0f, boost.request);
    ADD_NUM_BAR_TWEAK(tr("tweak-text", "Boost active:"), CombatManeuveringThrusters, 0.0f, 1.0f, boost.active);
    ADD_NUM_SLIDER_TWEAK(tr("tweak-text", "Boost speed:"), CombatManeuveringThrusters, 0.0f, 1000.0f, boost.speed);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Boost max time:"), CombatManeuveringThrusters, boost.max_time);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Boost heat/sec:"), CombatManeuveringThrusters, boost.heat_per_second);
    ADD_LABEL_BG(tr("tweak-text", "Strafe"));
    ADD_NUM_SLIDER_TWEAK(tr("tweak-text", "Strafe request:"), CombatManeuveringThrusters, -1.0f, 1.0f, strafe.request);
    ADD_NUM_BAR_TWEAK(tr("tweak-text", "Strafe active:"), CombatManeuveringThrusters, -1.0f, 1.0f, strafe.active);
    ADD_NUM_SLIDER_TWEAK(tr("tweak-text", "Strafe speed:"), CombatManeuveringThrusters, 0.0f, 1000.0f, strafe.speed);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Strafe max time:"), CombatManeuveringThrusters, strafe.max_time);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Strafe heat/sec:"), CombatManeuveringThrusters, strafe.heat_per_second);
    addPageToGroup(combat_group);
    addPageToGroup(position_movement_group);

    ADD_PAGE(tr("tweak-tab", "Beam system"), BeamWeaponSys);
    ADD_INT_SLIDER_TWEAK(tr("tweak-text", "Frequency:"), BeamWeaponSys, 0u, BeamWeaponSys::max_frequency, frequency);
    ADD_LABEL(tr("tweak-text", "Beam weapons system"));
    ADD_SHIP_SYSTEM_TWEAK(BeamWeaponSys);
    addPageToGroup(combat_group);
    addPageToGroup(ship_systems_group);

    ADD_PAGE(tr("tweak-tab", "Beam mounts"), BeamWeaponSys);
    addEntityTweakPreview(new_page, [this]() { return entity; }, GuiEntityTweakPreview::ShowDetails::BeamArcs);
    ADD_VECTOR(tr("tweak-vector", "Mounts"), BeamWeaponSys, mounts);
    ADD_VECTOR_NUM_SLIDER_TWEAK(tr("tweak-text", "Arc:"), BeamWeaponSys, mounts, 0.0f, 360.0f, arc);
    ADD_VECTOR_ROTATION_TWEAK(tr("tweak-text", "Direction:"), BeamWeaponSys, mounts, direction);
    ADD_VECTOR_NUM_TEXT_TWEAK(tr("tweak-text", "Range:"), BeamWeaponSys, mounts, range);
    ADD_VECTOR_NUM_TEXT_TWEAK(tr("tweak-text", "Cycle time:"), BeamWeaponSys, mounts, cycle_time);
    ADD_VECTOR_NUM_TEXT_TWEAK(tr("tweak-text", "Damage:"), BeamWeaponSys, mounts, damage);
    ADD_VECTOR_NUM_SLIDER_TWEAK(tr("tweak-text", "Turret arc:"), BeamWeaponSys, mounts, 0.0f, 360.0f, turret_arc);
    ADD_VECTOR_ROTATION_TWEAK_GS(tr("tweak-text", "Turret direction:"), BeamWeaponSys, mounts, getTurretDirection, setTurretDirection);
    ADD_VECTOR_NUM_TEXT_TWEAK(tr("tweak-text", "Turret rotation rate:"), BeamWeaponSys, mounts, turret_rotation_rate);
    addPageToGroup(combat_group);

    ADD_PAGE(tr("tweak-tab", "Missile system"), MissileTubes);
    ADD_VALUE_MAX_TWEAK(tr("tweak-text", "Homing missiles (current/max):"), MissileTubes, storage[MW_Homing], storage_max[MW_Homing], 0);
    ADD_VALUE_MAX_TWEAK(tr("tweak-text", "Nuke missiles (current/max):"), MissileTubes, storage[MW_Nuke], storage_max[MW_Nuke], 0);
    ADD_VALUE_MAX_TWEAK(tr("tweak-text", "EMP missiles (current/max):"), MissileTubes, storage[MW_EMP], storage_max[MW_EMP], 0);
    ADD_VALUE_MAX_TWEAK(tr("tweak-text", "HVLI missiles (current/max):"), MissileTubes, storage[MW_HVLI], storage_max[MW_HVLI], 0);
    ADD_VALUE_MAX_TWEAK(tr("tweak-text", "Mine missiles (current/max):"), MissileTubes, storage[MW_Mine], storage_max[MW_Mine], 0);
    ADD_LABEL(tr("tweak-text", "Missile weapons system"));
    ADD_SHIP_SYSTEM_TWEAK(MissileTubes);
    addPageToGroup(combat_group);
    addPageToGroup(ship_systems_group);

    ADD_PAGE(tr("tweak-tab", "Missile mounts"), MissileTubes);
    addEntityTweakPreview(new_page, [this]() { return entity; }, GuiEntityTweakPreview::ShowDetails::MissileTubes);
    ADD_VECTOR(tr("tweak-vector", "Mounts"), MissileTubes, mounts);
    ADD_VECTOR_ROTATION_TWEAK(tr("tweak-text", "Direction:"), MissileTubes, mounts, direction);
    ADD_VECTOR_NUM_TEXT_TWEAK(tr("tweak-text", "Load time:"), MissileTubes, mounts, load_time);
    ADD_VECTOR_ENUM_TWEAK(tr("tweak-text", "Size:"), MissileTubes, mounts, size, MS_Small, MS_Large, getMissileSizeString);
    ADD_VECTOR_TOGGLE_MASK_TWEAK(tr("tweak-text", "Allow homing:"), MissileTubes, mounts, type_allowed_mask, 1 << MW_Homing);
    ADD_VECTOR_TOGGLE_MASK_TWEAK(tr("tweak-text", "Allow nuke:"), MissileTubes, mounts, type_allowed_mask, 1 << MW_Nuke);
    ADD_VECTOR_TOGGLE_MASK_TWEAK(tr("tweak-text", "Allow mine:"), MissileTubes, mounts, type_allowed_mask, 1 << MW_Mine);
    ADD_VECTOR_TOGGLE_MASK_TWEAK(tr("tweak-text", "Allow EMP:"), MissileTubes, mounts, type_allowed_mask, 1 << MW_EMP);
    ADD_VECTOR_TOGGLE_MASK_TWEAK(tr("tweak-text", "Allow HVLI:"), MissileTubes, mounts, type_allowed_mask, 1 << MW_HVLI);
    addPageToGroup(combat_group);

    ADD_PAGE(tr("tweak-tab", "Shields"), Shields);
    ADD_BOOL_TWEAK(tr("tweak-text", "Active:"), Shields, active);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Seconds to recalibrate:"), Shields, calibration_time);
    ADD_INT_SLIDER_TWEAK(tr("tweak-text", "Frequency:"), Shields, 0u, 20u, frequency);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Energy use per second:"), Shields, energy_use_per_second);
    ADD_VECTOR(tr("tweak-vector", "Shields"), Shields, entries);
    ADD_VECTOR_VALUE_MAX_TWEAK(tr("tweak-text", "Level current/max:"), Shields, entries, level, max, 1);
    ADD_LABEL_BG(tr("tweak-text", "Front shields system"));
    ADD_SHIP_SUBSYSTEM_TWEAK(Shields, front_system);
    ADD_LABEL_BG(tr("tweak-text", "Rear shields system"));
    ADD_SHIP_SUBSYSTEM_TWEAK(Shields, rear_system);
    addPageToGroup(combat_group);
    addPageToGroup(ship_systems_group);

    ADD_PAGE(tr("tweak-tab", "Warp drive"), WarpDrive);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Max level:"), WarpDrive, max_level);
    ADD_NUM_BAR_TWEAK(tr("tweak-text", "Current level:"), WarpDrive, 0.0f, 4.0f, current);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Speed per level:"), WarpDrive, speed_per_level);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Energy per second:"), WarpDrive, energy_warp_per_second);
    ADD_LABEL(tr("tweak-text", "Warp drive system"));
    ADD_SHIP_SYSTEM_TWEAK(WarpDrive);
    addPageToGroup(position_movement_group);
    addPageToGroup(ship_systems_group);

    ADD_PAGE(tr("tweak-tab", "Jump drive"), JumpDrive);
    ADD_VALUE_MAX_TWEAK(tr("tweak-text", "Jump distance (min/max):"), JumpDrive, min_distance, max_distance, 0);
    ADD_NUM_BAR_TWEAK(tr("tweak-text", "Just jumped:"), JumpDrive, 0.0f, 10.0f, just_jumped);
    ADD_LABEL(tr("tweak-text", "Jump drive system"));
    ADD_SHIP_SYSTEM_TWEAK(JumpDrive);
    addPageToGroup(position_movement_group);
    addPageToGroup(ship_systems_group);

    // This fails, so there's no way to remove the AI component from a CPU ship,
    // which makes it difficult to convert a CPU ship to a player ship.
    // ADD_PAGE(tr("tweak-tab", "AI ship"), AIController);

    ADD_PAGE(tr("tweak-tab", "Player ship"), PlayerControl);
    ADD_UPPER_TEXT_TWEAK(tr("tweak-text", "Control code:"), PlayerControl, control_code);
    addPageToGroup(player_group);

    ADD_PAGE(tr("tweak-tab", "Reactor"), Reactor);
    ADD_VALUE_MAX_TWEAK(tr("tweak-text", "Energy (current/max):"), Reactor, energy, max_energy, 1);
    ADD_BOOL_TWEAK(tr("tweak-text", "Explode on overload:"), Reactor, overload_explode);
    ADD_LABEL(tr("tweak-text", "Reactor system"));
    ADD_SHIP_SYSTEM_TWEAK(Reactor);
    addPageToGroup(ship_systems_group);

    ADD_PAGE(tr("tweak-tab", "Radar"), LongRangeRadar);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Short-range radar range:"), LongRangeRadar, short_range);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Long-range radar range:"), LongRangeRadar, long_range);
    addPageToGroup(sensors_group);

    ADD_PAGE(tr("tweak-tab", "Scanner"), ScienceScanner);
    ADD_VALUE_MAX_TWEAK(tr("tweak-text", "Scan delay (remaining/max):"), ScienceScanner, delay, max_scanning_delay, 1);
    addPageToGroup(sensors_group);

    ADD_PAGE(tr("tweak-tab", "Comms receiver"), CommsReceiver);
    addPageToGroup(comms_docking_group);
    ADD_PAGE(tr("tweak-tab", "Comms transmitter"), CommsTransmitter);
    addPageToGroup(comms_docking_group);

    ADD_PAGE(tr("tweak-tab", "Scan probe launcher"), ScanProbeLauncher);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Stored probes:"), ScanProbeLauncher, stock);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Max probe storage:"), ScanProbeLauncher, max);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Probe restocking delay:"), ScanProbeLauncher, charge_time);
    addPageToGroup(sensors_group);

    ADD_PAGE(tr("tweak-tab", "Hacking"), HackingDevice);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Effectiveness:"), HackingDevice, effectiveness);
    addPageToGroup(combat_group);

    ADD_PAGE(tr("tweak-tab", "Self-destruct"), SelfDestruct);
    ADD_BOOL_TWEAK(tr("tweak-text", "Active:"), SelfDestruct, active);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Countdown:"), SelfDestruct, countdown);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Blast damage:"), SelfDestruct, damage);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Blast radius:"), SelfDestruct, size);
    addPageToGroup(countermeasures_group);

    ADD_PAGE(tr("tweak-tab", "Radar obstruction"), RadarBlock);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Radius:"), RadarBlock, range);
    ADD_BOOL_TWEAK(tr("tweak-text", "Obstructs radar behind:"), RadarBlock, behind);
    addPageToGroup(sensors_group);

    ADD_PAGE(tr("tweak-tab", "Gravity"), Gravity);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Radius:"), Gravity, range);
    ADD_NUM_TEXT_TWEAK(tr("tweak-text", "Force:"), Gravity, force);
    ADD_BOOL_TWEAK(tr("tweak-text", "Black hole damage:"), Gravity, damage);
    addPageToGroup(world_group);

    for (GuiTweakPage* page : pages)
    {
        page
            ->setSize(GuiElement::GuiSizeMax, GuiElement::GuiSizeMax)
            ->hide();
    }

    // If a page isn't tagged with at least one group, the tweaks panel won't
    // display it.
    for (size_t page_index = 0; page_index < pages.size(); page_index++)
    {
        bool tagged = false;

        for (const auto& group : component_groups)
        {
            if (std::find(group.page_indices.begin(), group.page_indices.end(), static_cast<int>(page_index)) != group.page_indices.end())
            {
                tagged = true;
                break;
            }
        }

        if (!tagged)
            LOG(Error, "[gm-tweak] Tweak page has no group: ", page_index < page_labels.size() ? page_labels[page_index] : string(static_cast<int>(page_index)));
    }

    showGroups();

    (new GuiButton(this, "CLOSE_BUTTON", tr("button", "Close"),
        [this]() { hide(); }
    ))
        ->setTextSize(20.0f)
        ->setPosition(10.0f, -20.0f, sp::Alignment::TopRight)
        ->setSize(70.0f, 30.0f);
}

void GuiEntityTweak::open(sp::ecs::Entity e)
{
    entity = e;

    for (auto page : pages) page->open(e);

    // Reset the text filter on every open. The enabled-components toggle
    // intentionally keeps its last state.
    search_filter->setText("");

    showGroups();
    show();
}

void GuiEntityTweak::showGroups()
{
    nav_mode = NavMode::Groups;
    current_group_index = -1;
    component_label->setText(tr("tweak-text", "Component groups"));

    // Hide pages to start
    for (GuiTweakPage* page : pages) page->hide();

    // Clear and filter the listbox.
    component_list->clear();
    filtered_group_indices.clear();
    for (int group_index = 0; group_index < static_cast<int>(component_groups.size()); group_index++)
    {
        auto& group = component_groups[group_index];
        if (group.page_indices.empty()) continue;

        if (show_only_existing)
        {
            bool has_present_page = false;
            for (int page_index : group.page_indices)
            {
                if (page_index < 0 || page_index >= static_cast<int>(pages.size())) continue;
                if (pages[page_index]->has_component(entity))
                {
                    has_present_page = true;
                    break;
                }
            }
            if (!has_present_page) continue;
        }

        filtered_group_indices.push_back(group_index);
    }

    // List groups alphabetically.
    std::sort(filtered_group_indices.begin(), filtered_group_indices.end(),
        [this](int a, int b) { return component_groups[a].name.lower() < component_groups[b].name.lower(); });

    for (int group_index : filtered_group_indices)
        component_list->addEntry(component_groups[group_index].name, "");

    component_list->setSelectionIndex(-1);
}

void GuiEntityTweak::showGroupComponents(int group_index)
{
    if (group_index < 0 || group_index >= static_cast<int>(component_groups.size()))
    {
        LOG(Error, "[gm-tweak] Invalid tweak page group index: ", group_index);
        showGroups();
        return;
    }

    nav_mode = NavMode::GroupComponents;
    current_group_index = group_index;
    component_label->setText(component_groups[group_index].name);
    for (GuiTweakPage* page : pages) page->hide();

    // Back button at the top of each list.
    component_list->clear();
    component_list->addEntry(tr("tweak-button", "< Back"), "");

    filtered_indices.clear();
    for (int page_index : component_groups[group_index].page_indices)
    {
        if (page_index < 0 || page_index >= static_cast<int>(pages.size()) || page_index >= static_cast<int>(page_labels.size()))
        {
            LOG(Error, "[gm-tweak] Invalid tweak page index in group: ", page_index);
            continue;
        }
        if (show_only_existing && !pages[page_index]->has_component(entity)) continue;
        filtered_indices.push_back(page_index);
    }

    // List components alphabetically.
    std::sort(filtered_indices.begin(), filtered_indices.end(),
        [this](int a, int b) { return page_labels[a].lower() < page_labels[b].lower(); });

    for (int page_index : filtered_indices)
        component_list->addEntry(page_labels[page_index], "");

    if (!filtered_indices.empty())
    {
        component_list->setSelectionIndex(1);
        pages[filtered_indices[0]]->show();
    }
}

void GuiEntityTweak::showSearchResults(const string& query)
{
    if (query.empty())
    {
        showGroups();
        return;
    }

    nav_mode = NavMode::Search;
    current_group_index = -1;
    component_label->setText(tr("tweak-text", "Search results"));

    for (GuiTweakPage* page : pages) page->hide();

    search_result_indices.clear();
    component_list->clear();

    // Search tweak page labels only, case-insensitively.
    const string lower_query = query.lower();
    for (int page_index = 0; page_index < static_cast<int>(page_labels.size()); page_index++)
    {
        if (page_labels[page_index].lower().find(lower_query) == -1) continue;
        if (show_only_existing && !pages[page_index]->has_component(entity)) continue;

        search_result_indices.push_back(page_index);
    }

    // List search results alphabetically, like the other views.
    std::sort(search_result_indices.begin(), search_result_indices.end(),
        [this](int a, int b) { return page_labels[a].lower() < page_labels[b].lower(); });

    for (int page_index : search_result_indices)
        component_list->addEntry(page_labels[page_index], "");

    if (!search_result_indices.empty())
    {
        component_list->setSelectionIndex(0);
        pages[search_result_indices[0]]->show();
    }
}
void GuiEntityTweak::onDraw(sp::RenderTarget& renderer)
{
    GuiPanel::onDraw(renderer);

    if (!entity) hide();
}

GuiTweakPage::GuiTweakPage(GuiContainer* owner)
: GuiElement(owner, "")
{
    add_remove_button = new GuiButton(this, "ADD_REMOVE", "", [this](){
        if (has_component(entity))
            remove_component(entity);
        else
            add_component(entity);
    });
    add_remove_button->setSize(300, 50)->setAttribute("alignment", "topcenter");

    tweaks = new GuiTweakScrollArea(this, "TWEAKS");
    tweaks
        ->setPosition(0.0f, 75.0f, sp::Alignment::TopLeft)
        ->setSize(GuiElement::GuiSizeMax, GuiElement::GuiSizeMax);
    tweaks->setMargins(20.0f, 0.0f, 0.0f, 0.0f);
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
