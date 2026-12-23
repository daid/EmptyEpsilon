#pragma once

#include "gui2_element.h"

class GuiScrollbar;
class GuiThemeStyle;

class GuiScrollText : public GuiElement
{
protected:
    GuiScrollbar* scrollbar;
    string text;
    float text_size = 30.0f;
    bool auto_scroll_down = false;
    const GuiThemeStyle* text_theme;

    bool has_pending_scroll_position = false;
    float pending_scroll_position = 0.0f;
    void applyPendingScrollPosition();

public:
    GuiScrollText(GuiContainer* owner, string id, string text);

    GuiScrollText* enableAutoScrollDown() { auto_scroll_down = true; return this; }
    GuiScrollText* disableAutoScrollDown() { auto_scroll_down = false; return this; }

    GuiScrollText* setText(string text);
    string getText() const;
    GuiScrollText* setTextSize(float text_size) { this->text_size = text_size; return this; }

    GuiScrollText* setScrollbarWidth(float width);
    // Sets the vertical scroll position as a fraction, 0.0 top, 1.0 bottom.
    GuiScrollText* setScrollPosition(float position);

    virtual void onDraw(sp::RenderTarget& renderer) override;
    virtual bool onMouseWheelScroll(glm::vec2 position, float value) override;
};

class GuiScrollFormattedText : public GuiScrollText
{
public:
    GuiScrollFormattedText(GuiContainer* owner, string id, string text);

    virtual void onDraw(sp::RenderTarget& renderer) override;
    virtual bool onMouseWheelScroll(glm::vec2 position, float value) override;
};
