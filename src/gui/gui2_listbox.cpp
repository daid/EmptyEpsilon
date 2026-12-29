#include "gui2_listbox.h"
#include "soundManager.h"
#include "theme.h"

#include "gui2_scrollbar.h"
#include "gui2_textfit.h"

GuiListbox::GuiListbox(GuiContainer* owner, string id, func_t func)
: GuiEntryList(owner, id, func), text_size(30), button_height(50), text_alignment(sp::Alignment::Center)
{
    scroll = new GuiScrollbar(this, id + "_SCROLL", 0, 0, 0, [](int value) {});
    scroll
        ->setClickChange(button_height)
        ->setPosition(0.0f, 0.0f, sp::Alignment::TopRight)
        ->setSize(button_height, GuiSizeMax)
        ->hide();

    back_style = theme->getStyle("listbox.back");
    front_style = theme->getStyle("listbox.front");
    back_selected_style = theme->getStyle("listbox.selected.back");
    front_selected_style = theme->getStyle("listbox.selected.front");
}

GuiListbox* GuiListbox::setTextSize(float size)
{
    text_size = size;
    return this;
}

GuiListbox* GuiListbox::setButtonHeight(float height)
{
    button_height = height;
    scroll
        ->setClickChange(button_height)
        ->setSize(button_height, GuiElement::GuiSizeMax);
    return this;
}

GuiListbox* GuiListbox::scrollTo(int index)
{
    scroll->setValue(index * button_height);
    return this;
}

void GuiListbox::onDraw(sp::RenderTarget& renderer)
{
    hover = false;
    const auto& back = back_style->get(getState());
    const auto& back_hover = back_style->get(State::Hover);
    const auto& front = front_style->get(getState());
    const auto& back_selected = back_selected_style->get(getState());
    const auto& back_selected_hover = back_selected_style->get(State::Hover);
    const auto& front_selected = front_selected_style->get(getState());

    scroll
        ->setValueSize(rect.size.y)
        ->setRange(0, entries.size() * button_height)
        // Determine whether to show the scrollbar based on the total height of
        // all items in the list.
        ->setVisible(static_cast<int>(entries.size()) > rect.size.y / button_height);
    
    // Draw the button. If the scrollbar is visible, make room.
    sp::Rect button_rect{rect.position, {rect.size.x, button_height}};

    if (scroll->isVisible())
        button_rect.size.x -= scroll->getRect().size.x;

    button_rect.position.y -= scroll->getValue();

    // For each entry, draw a button.
    int index = 0;

    for(auto& e : entries) {
        // Draw the button only if it will visible within the container.
        if (button_rect.position.y + button_rect.size.y >= rect.position.y
            && button_rect.position.y <= rect.position.y + rect.size.y)
        {
            auto* b = button_rect.contains(hover_coordinates) ? &back_hover : &back;
            auto* f = &front;

            // If this is the selected button, change the back and foreground.
            if (index == selection_index)
            {
                b = button_rect.contains(hover_coordinates) ? &back_selected_hover : &back_selected;
                f = &front_selected;
            }

            // Draw the background texture.
            renderer.drawStretchedHVClipped(button_rect, rect, button_height * 0.5f, b->texture, b->color);

            // Draw the icon, if one's defined.
            // 60% button height and aligned left.
            if (e.icon_name != "")
            {
                renderer.drawSpriteClipped(
                    e.icon_name,               // icon
                    glm::vec2(                 // center position
                        button_rect.position.x + button_rect.size.y * 0.8f,
                        button_rect.position.y + button_rect.size.y * 0.5f
                    ),
                    button_rect.size.y * 0.6f, // size
                    rect,                      // clipping rectangle
                    f->color                   // color
                );
            }

            // Prepare the foreground text style.
            sp::Rect text_rect = button_rect;
            if (e.icon_name != "")
            {
                const float icon_space = button_rect.size.y * 1.1f;
                text_rect.position.x += icon_space;
                text_rect.size.x = std::max(0.0f, text_rect.size.x - icon_space);
            }
            sp::Font* font = f->font ? f->font : sp::RenderTarget::getDefaultFont();
            const auto layout = gui_text_fit::layoutButtonText(font, e.name, text_size, text_rect.size.x);
            if (!layout.text.empty())
            {
                auto prepared = font->prepare(layout.text, 32, layout.text_size, f->color, text_rect.size, sp::Alignment::Center, sp::Font::FlagClip);
                for(auto& c : prepared.data)
                    c.position += text_rect.position - rect.position;

                // Draw the text.
                renderer.drawText(rect, prepared, sp::Font::FlagClip);
            }
        }

        // Prepare to draw the next button below this one.
        button_rect.position.y += button_height;
        index += 1;
    }
}

bool GuiListbox::onMouseDown(sp::io::Pointer::Button button, glm::vec2 position, sp::io::Pointer::ID id)
{
    int offset = (position.y - rect.position.y + scroll->getValue()) / button_height;
    return offset >= 0 && offset < int(entries.size());
}

void GuiListbox::onMouseUp(glm::vec2 position, sp::io::Pointer::ID id)
{
    int offset = (position.y - rect.position.y + scroll->getValue()) / button_height;
    if (offset >= 0 && offset < int(entries.size())) {
        soundManager->playSound("sfx/button.wav");
        setSelectionIndex(offset);
        callback();
    }
}

bool GuiListbox::onMouseWheelScroll(glm::vec2 position, float value)
{
    scroll->setValue(scroll->getValue() - value * button_height);
    return true;
}
