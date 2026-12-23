#include <math.h>

#include "gui2_slider.h"
#include "preferenceManager.h"
#include "theme.h"


GuiBasicSlider::GuiBasicSlider(GuiContainer* owner, string id, float min_value, float max_value, float start_value, func_t func)
: GuiElement(owner, id), min_value(min_value), max_value(max_value), value(start_value), func(func)
{
    intercepts_pointer = true;
    front_style = theme->getStyle("slider.front");
    back_style = theme->getStyle("slider.back");
}

void GuiBasicSlider::onDraw(sp::RenderTarget& renderer)
{
    const auto& back = back_style->get(getState());
    const auto& front = front_style->get(getState());

    renderer.drawStretched(rect, back.texture, back.color);

    if (rect.size.x > rect.size.y)
    {
        float x;
        x = rect.position.x + (rect.size.x - rect.size.y) * (value - min_value) / (max_value - min_value);

        renderer.drawSprite(front.texture, glm::vec2(x + rect.size.y * 0.5f, rect.position.y + rect.size.y * 0.5f), rect.size.y, front.color);
    }else{
        float y;
        y = rect.position.y + (rect.size.y - rect.size.x) * (value - min_value) / (max_value - min_value);

        renderer.drawSprite(front.texture, glm::vec2(rect.position.x + rect.size.x * 0.5f, y + rect.size.x * 0.5f), rect.size.x, front.color);
    }
}

bool GuiBasicSlider::onMouseDown(sp::io::Pointer::Button button, glm::vec2 position, sp::io::Pointer::ID id)
{
    dragging = true;
    onMouseDrag(position, id);
    return true;
}

void GuiBasicSlider::onMouseDrag(glm::vec2 position, sp::io::Pointer::ID id)
{
    float new_value;
    if (rect.size.x > rect.size.y)
        new_value = (position.x - rect.position.x - (rect.size.y / 2.0f)) / (rect.size.x - rect.size.y);
    else
        new_value = (position.y - rect.position.y - (rect.size.x / 2.0f)) / (rect.size.y - rect.size.x);
    new_value = min_value + (max_value - min_value) * new_value;
    if (min_value < max_value)
    {
        if (new_value < min_value)
            new_value = min_value;
        if (new_value > max_value)
            new_value = max_value;
    }else{
        if (new_value > min_value)
            new_value = min_value;
        if (new_value < max_value)
            new_value = max_value;
    }
    if (value != new_value)
    {
        value = new_value;
        if (func)
        {
            func_t f = func;
            // Allow the callback itself to adjust the value (e.g. snap or round it) while dragging.
            bool was_dragging = dragging;
            dragging = false;
            f(value);
            dragging = was_dragging;
        }
    }
}

void GuiBasicSlider::onMouseUp(glm::vec2 position, sp::io::Pointer::ID id)
{
    dragging = false;
}

void GuiBasicSlider::onFocusLost()
{
    dragging = false;
}

GuiBasicSlider* GuiBasicSlider::setValue(float value)
{
    // Don't update while dragging.
    if (dragging) return this;

    if (min_value < max_value)
    {
        if (value < min_value)
            value = min_value;
        if (value > max_value)
            value = max_value;
    }else{
        if (value > min_value)
            value = min_value;
        if (value < max_value)
            value = max_value;
    }
    this->value = value;
    return this;
}

GuiBasicSlider* GuiBasicSlider::setRange(float min, float max)
{
    this->min_value = min;
    this->max_value = max;
    setValue(this->value);
    return this;
}

float GuiBasicSlider::getValue() const
{
    return value;
}

GuiSlider::GuiSlider(GuiContainer* owner, string id, float min_value, float max_value, float start_value, func_t func)
: GuiBasicSlider(owner, id, min_value, max_value, start_value, func)
{
    tick_style = theme->getStyle("slider.tick");
}

void GuiSlider::onDraw(sp::RenderTarget& renderer)
{
    const auto& back = back_style->get(getState());
    const auto& tick = tick_style->get(getState());
    const auto& front = front_style->get(getState());

    renderer.drawStretched(rect, back.texture, back.color);

    if (rect.size.x > rect.size.y)
    {
        float x;

        for(TSnapPoint& point : snap_points)
        {
            x = rect.position.x + (rect.size.x - rect.size.y) * (point.value - min_value) / (max_value - min_value);

            renderer.drawRotatedSprite(tick.texture, glm::vec2(x + rect.size.y * 0.5f, rect.position.y + rect.size.y * 0.5f), rect.size.y, 90, tick.color);
        }
        x = rect.position.x + (rect.size.x - rect.size.y) * (value - min_value) / (max_value - min_value);

        renderer.drawSprite(front.texture, glm::vec2(x + rect.size.y * 0.5f, rect.position.y + rect.size.y * 0.5f), rect.size.y, front.color);
    }else{
        float y;
        for(TSnapPoint& point : snap_points)
        {
            y = rect.position.y + (rect.size.y - rect.size.x) * (point.value - min_value) / (max_value - min_value);

            renderer.drawSprite(tick.texture, glm::vec2(rect.position.x + rect.size.x * 0.5f, y + rect.size.x * 0.5f), rect.size.x, tick.color);
        }
        y = rect.position.y + (rect.size.y - rect.size.x) * (value - min_value) / (max_value - min_value);

        renderer.drawSprite(front.texture, glm::vec2(rect.position.x + rect.size.x * 0.5f, y + rect.size.x * 0.5f), rect.size.x, front.color);
    }

    // Modify the overlay label's presentation if necessary.
    if (overlay_label && value != overlay_label_properties.old_value)
    {
        if (overlay_label_properties.show_value)
        {
            float displayed_value = value * overlay_label_properties.scale;
            if (overlay_label_properties.inverted && value != 0.0f)
                displayed_value = overlay_label_properties.scale / value;
            overlay_label->setText(
                overlay_label_properties.prefix
                + string(
                    overlay_label_properties.offset + displayed_value,
                    static_cast<int>(overlay_label_properties.precision)
                )
                + overlay_label_properties.suffix
            );
        }
        else
        {
            overlay_label->setText(overlay_label_properties.prefix + overlay_label_properties.suffix);
        }
        overlay_label_properties.old_value = value;
    }
}

bool GuiSlider::onMouseDown(sp::io::Pointer::Button button, glm::vec2 position, sp::io::Pointer::ID id)
{
    dragging = true;
    onMouseDrag(position, id);
    return true;
}

void GuiSlider::onMouseDrag(glm::vec2 position, sp::io::Pointer::ID id)
{
    float new_value;
    if (rect.size.x > rect.size.y)
        new_value = (position.x - rect.position.x - (rect.size.y / 2.0f)) / (rect.size.x - rect.size.y);
    else
        new_value = (position.y - rect.position.y - (rect.size.x / 2.0f)) / (rect.size.y - rect.size.x);
    new_value = min_value + (max_value - min_value) * new_value;
    for(TSnapPoint& point : snap_points)
    {
        if (fabs(new_value - point.value) < point.range)
            new_value = point.value;
    }
    if (min_value < max_value)
    {
        if (new_value < min_value)
            new_value = min_value;
        if (new_value > max_value)
            new_value = max_value;
    }else{
        if (new_value > min_value)
            new_value = min_value;
        if (new_value < max_value)
            new_value = max_value;
    }
    if (value != new_value)
    {
        value = new_value;
        if (func)
        {
            func_t f = func;
            // Allow the callback to override dragging.
            bool was_dragging = dragging;
            dragging = false;
            f(value);
            dragging = was_dragging;
        }
    }
}

void GuiSlider::onMouseUp(glm::vec2 position, sp::io::Pointer::ID id)
{
    dragging = false;
}

GuiSlider* GuiSlider::clearSnapValues()
{
    snap_points.clear();
    return this;
}

GuiSlider* GuiSlider::addSnapValue(float value, float range)
{
    snap_points.emplace_back();
    snap_points.back().value = value;
    snap_points.back().range = range;
    return this;
}

GuiSlider* GuiSlider::setOverlayPrecision(unsigned int precision)
{
    overlay_label_properties.precision = precision;
    overlay_label_properties.old_value = std::numeric_limits<float>::max();
    return this;
}

GuiSlider* GuiSlider::setOverlayOffset(float offset)
{
    overlay_label_properties.offset = std::max(0.0f, offset);
    overlay_label_properties.old_value = std::numeric_limits<float>::max();
    return this;
}

GuiSlider* GuiSlider::setOverlayScale(float scale)
{
    overlay_label_properties.scale = std::max(0.001f, scale);
    overlay_label_properties.old_value = std::numeric_limits<float>::max();
    return this;
}

GuiSlider* GuiSlider::setOverlayInvertedScale(bool inverted)
{
    overlay_label_properties.inverted = inverted;
    overlay_label_properties.old_value = std::numeric_limits<float>::max();
    return this;
}

GuiSlider* GuiSlider::setOverlayShowValue(bool show_value)
{
    overlay_label_properties.show_value = show_value;
    overlay_label_properties.old_value = std::numeric_limits<float>::max();
    return this;
}

GuiSlider* GuiSlider::setOverlayPrefix(string prefix)
{
    overlay_label_properties.prefix = prefix;
    overlay_label_properties.old_value = std::numeric_limits<float>::max();
    return this;
}

GuiSlider* GuiSlider::setOverlaySuffix(string suffix)
{
    overlay_label_properties.suffix = suffix;
    overlay_label_properties.old_value = std::numeric_limits<float>::max();
    return this;
}

GuiSlider* GuiSlider::setOverlayAlignment(sp::Alignment alignment)
{
    overlay_label_properties.alignment = alignment;
    applyOverlayAlignment();
    return this;
}

void GuiSlider::onUpdate()
{
    // Re-apply the overlay alignment before layout so the label follows the
    // slider's orientation if it is resized between horizontal and vertical.
    applyOverlayAlignment();
}

void GuiSlider::applyOverlayAlignment()
{
    // If no overlay, don't bother.
    if (!overlay_label) return;

    const auto alignment = overlay_label_properties.alignment;
    const float label_height = overlay_label_properties.font_size;

    // A slider's rotated when it's taller than its width.
    glm::vec2 size = rect.size;
    if (size.x <= 0.0f && size.y <= 0.0f) size = getSize();
    const bool rotated = !(size.x > size.y);

    sp::Alignment text_alignment = alignment;
    if (rotated)
    {
        // Translate slider-local text alignment to vertical (Left = bottom).
        switch (alignment)
        {
            case sp::Alignment::TopLeft:
            case sp::Alignment::CenterLeft:
            case sp::Alignment::BottomLeft:
                text_alignment = sp::Alignment::BottomCenter;
                break;
            case sp::Alignment::TopRight:
            case sp::Alignment::CenterRight:
            case sp::Alignment::BottomRight:
                text_alignment = sp::Alignment::TopCenter;
                break;
            case sp::Alignment::TopCenter:
            case sp::Alignment::Center:
            case sp::Alignment::BottomCenter:
            default:
                text_alignment = sp::Alignment::Center;
                break;
        }
    }
    overlay_label->setAlignment(text_alignment);

    if (rotated)
    {
        // Translate slider-local anchor alignment to vertical (Left = top).
        overlay_label->setVertical();
        switch (alignment)
        {
            // Anchor to slider's left edge, offset left by label width.
            case sp::Alignment::TopLeft:
            case sp::Alignment::TopCenter:
            case sp::Alignment::TopRight:
                overlay_label->layout.fill_width = false;
                overlay_label
                    ->setSize(label_height, GuiElement::GuiSizeMax)
                    ->setPosition(-label_height, 0.0f, sp::Alignment::TopLeft);
                break;
            // Anchored to slider's right edge, offset right by label width.
            case sp::Alignment::BottomLeft:
            case sp::Alignment::BottomCenter:
            case sp::Alignment::BottomRight:
                overlay_label->layout.fill_width = false;
                overlay_label
                    ->setSize(label_height, GuiElement::GuiSizeMax)
                    ->setPosition(label_height, 0.0f, sp::Alignment::TopRight);
                break;
            // Centered to slider.
            case sp::Alignment::Center:
            case sp::Alignment::CenterLeft:
            case sp::Alignment::CenterRight:
            default:
                overlay_label
                    ->setSize(GuiElement::GuiSizeMax, GuiElement::GuiSizeMax)
                    ->setPosition(0.0f, 0.0f, alignment);
                break;
        }
        return;
    }

    // We aren't vertical, so ensure the label isn't.
    overlay_label->setHorizontal();

    // Move label above or below the slider according to the alignment.
    switch (alignment)
    {
        // Anchored to slider's top edge, offset up by label height.
        case sp::Alignment::TopLeft:
        case sp::Alignment::TopCenter:
        case sp::Alignment::TopRight:
            overlay_label->layout.fill_height = false;
            overlay_label
                ->setSize(GuiElement::GuiSizeMax, label_height)
                ->setPosition(0.0f, -label_height, alignment);
            break;
        // Anchored to slider's bottom edge, offset down by label height.
        case sp::Alignment::BottomLeft:
        case sp::Alignment::BottomCenter:
        case sp::Alignment::BottomRight:
            overlay_label->layout.fill_height = false;
            overlay_label
                ->setSize(GuiElement::GuiSizeMax, label_height)
                ->setPosition(0.0f, label_height, alignment);
            break;
        // Centered to slider.
        case sp::Alignment::Center:
        case sp::Alignment::CenterLeft:
        case sp::Alignment::CenterRight:
        default:
            overlay_label
                ->setSize(GuiElement::GuiSizeMax, GuiElement::GuiSizeMax)
                ->setPosition(0.0f, 0.0f, alignment);
            break;
    }
}

GuiSlider* GuiSlider::addOverlay(unsigned int precision, float font_size, float offset, float scale, string prefix, string suffix, sp::Alignment alignment)
{
    if (!overlay_label)
    {
        overlay_label = new GuiLabel(this, "", "", font_size);
        overlay_label_properties.precision = precision;
        overlay_label_properties.offset = offset;
        overlay_label_properties.scale = scale;
        overlay_label_properties.prefix = prefix;
        overlay_label_properties.suffix = suffix;
        overlay_label_properties.font_size = font_size;
        overlay_label_properties.alignment = alignment;
        applyOverlayAlignment();
    }

    return this;
}

GuiSlider2D::GuiSlider2D(GuiContainer* owner, string id, glm::vec2 min_value, glm::vec2 max_value, glm::vec2 start_value, func_t func)
: GuiElement(owner, id), min_value(min_value), max_value(max_value), value(start_value), func(func)
{
    intercepts_pointer = true;
    front_style = theme->getStyle("slider.front");
    back_style = theme->getStyle("slider.back");
}

void GuiSlider2D::onDraw(sp::RenderTarget& renderer)
{
    const auto& back = back_style->get(getState());
    const auto& front = front_style->get(getState());

    renderer.drawStretchedHV(rect, back.size, back.texture, back.color);

    float x = rect.position.x + (rect.size.x - 50.0f) * (value.x - min_value.x) / (max_value.x - min_value.x);
    float y = rect.position.y + (rect.size.y - 50.0f) * (value.y - min_value.y) / (max_value.y - min_value.y);

    renderer.drawSprite(front.texture, glm::vec2(x + 25, y + 25), 50, front.color);
}

bool GuiSlider2D::onMouseDown(sp::io::Pointer::Button button, glm::vec2 position, sp::io::Pointer::ID id)
{
    onMouseDrag(position, id);
    return true;
}

void GuiSlider2D::onMouseDrag(glm::vec2 position, sp::io::Pointer::ID id)
{
    glm::vec2 new_value;
    new_value.x = (position.x - rect.position.x - 25.0f) / (rect.size.x - 50.0f);
    new_value.y = (position.y - rect.position.y - 25.0f) / (rect.size.y - 50.0f);
    new_value.x = min_value.x + (max_value.x - min_value.x) * new_value.x;
    new_value.y = min_value.y + (max_value.y - min_value.y) * new_value.y;
    for(TSnapPoint& point : snap_points)
    {
        if (fabs(new_value.x - point.value.x) < point.range.x && fabs(new_value.y - point.value.y) < point.range.y)
            new_value = point.value;
    }
    if (min_value.x < max_value.x)
    {
        if (new_value.x < min_value.x)
            new_value.x = min_value.x;
        if (new_value.x > max_value.x)
            new_value.x = max_value.x;
    }else{
        if (new_value.x > min_value.x)
            new_value.x = min_value.x;
        if (new_value.x < max_value.x)
            new_value.x = max_value.x;
    }
    if (min_value.y < max_value.y)
    {
        if (new_value.y < min_value.y)
            new_value.y = min_value.y;
        if (new_value.y > max_value.y)
            new_value.y = max_value.y;
    }else{
        if (new_value.y > min_value.y)
            new_value.y = min_value.y;
        if (new_value.y < max_value.y)
            new_value.y = max_value.y;
    }
    if (value != new_value)
    {
        value = new_value;
        if (func)
            func(value);
    }
}

void GuiSlider2D::onMouseUp(glm::vec2 position, sp::io::Pointer::ID id)
{
}

GuiSlider2D* GuiSlider2D::clearSnapValues()
{
    snap_points.clear();
    return this;
}

GuiSlider2D* GuiSlider2D::addSnapValue(glm::vec2 value, glm::vec2 range)
{
    snap_points.emplace_back();
    snap_points.back().value = value;
    snap_points.back().range = range;
    return this;
}

GuiSlider2D* GuiSlider2D::setValue(glm::vec2 value)
{
    if (min_value.x < max_value.x)
    {
        if (value.x < min_value.x)
            value.x = min_value.x;
        if (value.x > max_value.x)
            value.x = max_value.x;
    }else{
        if (value.x > min_value.x)
            value.x = min_value.x;
        if (value.x < max_value.x)
            value.x = max_value.x;
    }
    if (min_value.y < max_value.y)
    {
        if (value.y < min_value.y)
            value.y = min_value.y;
        if (value.y > max_value.y)
            value.y = max_value.y;
    }else{
        if (value.y > min_value.y)
            value.y = min_value.y;
        if (value.y < max_value.y)
            value.y = max_value.y;
    }
    this->value = value;
    return this;
}

glm::vec2 GuiSlider2D::getValue()
{
    return value;
}
