#pragma once

#include "gui2_element.h"
#include "gui2_label.h"

class GuiThemeStyle;

class GuiBasicSlider : public GuiElement
{
public:
    typedef std::function<void(float value)> func_t;
protected:
    float min_value;
    float max_value;
    float value;
    bool dragging = false;
    func_t func;

    const GuiThemeStyle* front_style;
    const GuiThemeStyle* back_style;
public:
    GuiBasicSlider(GuiContainer* owner, string id, float min_value, float max_value, float start_value, func_t func);

    virtual void onDraw(sp::RenderTarget& renderer) override;
    virtual bool onMouseDown(sp::io::Pointer::Button button, glm::vec2 position, sp::io::Pointer::ID id) override;
    virtual void onMouseDrag(glm::vec2 position, sp::io::Pointer::ID id) override;
    virtual void onMouseUp(glm::vec2 position, sp::io::Pointer::ID id) override;
    virtual void onFocusLost() override;

    GuiBasicSlider* setValue(float value);
    // Detect drag state to prevent user interaction from being overridden by
    // replication or other external value changes.
    bool isDragging() const { return dragging; }
    GuiBasicSlider* setRange(float min, float max);
    float getValue() const;
    float getRangeMin() const { return min_value; }
    float getRangeMax() const { return max_value; }
};

class GuiSlider : public GuiBasicSlider
{
public:
    typedef std::function<void(float value)> func_t;
protected:
    struct TSnapPoint
    {
        float value;
        float range;
    };
    std::vector<TSnapPoint> snap_points;

    // Label displaying the value, with any optional properties applied
    GuiLabel* overlay_label = nullptr;
    // Overlay label properties
    struct OverlayLabel
    {
        // Cached previous value
        float old_value = std::numeric_limits<float>::max();
        // Value's scale factor/denominator, for display only
        float scale = 1.0f;
        // If true, scale is a denominator instead of a factor
        bool inverted = false;
        // If false, show only prefix/suffix without the value
        bool show_value = true;
        // Value's offset, added to the value for display only
        float offset = 0.0f;
        // Text displayed before the value
        string prefix = "";
        // Text displayed after the value
        string suffix = "";
        // Value's precision in number of decimals
        unsigned int precision = 0;
        // Label's font size
        float font_size = 30.0f;
        // Label's alignment relative to the slider
        sp::Alignment alignment = sp::Alignment::Center;
    };
    OverlayLabel overlay_label_properties;

    // Apply the overlay label's alignment relative to the slider.
    void applyOverlayAlignment();

    const GuiThemeStyle* tick_style;
public:
    GuiSlider(GuiContainer* owner, string id, float min_value, float max_value, float start_value, func_t func);

    virtual void onDraw(sp::RenderTarget& renderer) override;
    virtual void onUpdate() override;
    virtual bool onMouseDown(sp::io::Pointer::Button button, glm::vec2 position, sp::io::Pointer::ID id) override;
    virtual void onMouseDrag(glm::vec2 position, sp::io::Pointer::ID id) override;
    virtual void onMouseUp(glm::vec2 position, sp::io::Pointer::ID id) override;

    // Clear all detents.
    GuiSlider* clearSnapValues();
    // Add a detent that snaps the handle within a range to the value.
    GuiSlider* addSnapValue(float value, float range);
    // Set the value's precision in number of decimals.
    GuiSlider* setOverlayPrecision(unsigned int precision);
    // Set an offset (value + offset) for the overlay value.
    GuiSlider* setOverlayOffset(float offset);
    // Set a scale factor (value * scale) for the overlay value.
    // Scale is applied after any offset.
    // Use setOverlayInvertedScale(true) to use scale / value instead.
    GuiSlider* setOverlayScale(float scale);
    // Use scale / value instead of value * scale to scale the overlay label.
    GuiSlider* setOverlayInvertedScale(bool inverted);
    // If false, show only the overlay prefix and suffix without the value.
    GuiSlider* setOverlayShowValue(bool show_value);
    // Set a string prefix to the value in the overlay label.
    GuiSlider* setOverlayPrefix(string prefix);
    // Set a string suffix to the value in the overlay label.
    GuiSlider* setOverlaySuffix(string suffix);
    // Align the overlay label relative to the slider. On a vertical slider,
    // top is left of the slider.
    GuiSlider* setOverlayAlignment(sp::Alignment alignment);
    // Add an overlay label to the slider displaying its value.
    GuiSlider* addOverlay(unsigned int precision = 0u, float font_size = 30.0f, float offset = 0.0f, float scale = 1.0f, string prefix = "", string suffix = "", sp::Alignment alignment = sp::Alignment::Center);
};

class GuiSlider2D : public GuiElement
{
public:
    typedef std::function<void(glm::vec2 value)> func_t;
protected:
    struct TSnapPoint
    {
        glm::vec2 value;
        glm::vec2 range;
    };
    glm::vec2 min_value;
    glm::vec2 max_value;
    glm::vec2 value;
    std::vector<TSnapPoint> snap_points;
    func_t func;

    const GuiThemeStyle* front_style;
    const GuiThemeStyle* back_style;
public:
    GuiSlider2D(GuiContainer* owner, string id, glm::vec2 min_value, glm::vec2 max_value, glm::vec2 start_value, func_t func);

    virtual void onDraw(sp::RenderTarget& renderer) override;
    virtual bool onMouseDown(sp::io::Pointer::Button button, glm::vec2 position, sp::io::Pointer::ID id) override;
    virtual void onMouseDrag(glm::vec2 position, sp::io::Pointer::ID id) override;
    virtual void onMouseUp(glm::vec2 position, sp::io::Pointer::ID id) override;

    GuiSlider2D* clearSnapValues();
    GuiSlider2D* addSnapValue(glm::vec2 value, glm::vec2 range);
    GuiSlider2D* setValue(glm::vec2 value);
    glm::vec2 getValue();
};
