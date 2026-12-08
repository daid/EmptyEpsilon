#include "mineSweeper.h"
#include "i18n.h"
#include "random.h"
#include "miniGame.h"
#include "hackingDialog.h"
#include "gui/theme.h"
#include "gui/gui2_togglebutton.h"
#include "gui/gui2_label.h"
#include "gui/gui2_progressbar.h"
#include "gui/gui2_panel.h"

MineSweeper::MineSweeper(GuiPanel* owner, GuiHackingDialog* parent, int difficulty)
: MiniGame(owner, parent, difficulty)
{
    field_size = difficulty * 2 + 6;
    bomb_count = difficulty * 2 + 6;

    // Theme elements
    string flag_texture = GuiTheme::getImage("minesweeper.flag");
    glm::u8vec4 flag_color = GuiTheme::getColor("minesweeper.flag");
    string uncleared_back = GuiTheme::getImage("minesweeper.uncleared.back");
    glm::u8vec4 uncleared_back_color = GuiTheme::getColor("minesweeper.uncleared.back");
    glm::u8vec4 uncleared_front_color = GuiTheme::getColor("minesweeper.uncleared.front");
    string cleared_back = GuiTheme::getImage("minesweeper.cleared.back");
    glm::u8vec4 cleared_back_color = GuiTheme::getColor("minesweeper.cleared.back");
    glm::u8vec4 cleared_front_color = GuiTheme::getColor("minesweeper.cleared.front");

    // Create attempts remaining label
    attempts_label = new GuiLabel(owner, "MINESWEEPER_ATTEMPTS_COUNT", "", 25.0f);
    attempts_label
        ->setAlignment(sp::Alignment::CenterRight)
        ->setPosition(-185.0f, -25.0f, sp::Alignment::BottomRight)
        ->setSize(150.0f, 50.0f);

    // Create flag mode toggle button for touch/no right click
    flag_mode_toggle = new GuiToggleButton(owner, "MINESWEEPER_FLAG_MODE", "",
        [this](bool value)
        {
            flag_mode = value;
        }
    );
    flag_mode_toggle
        ->setIcon(flag_texture, sp::Alignment::Center)
        ->setIconColor(flag_color)
        ->setPosition(185.0f, -25.0f, sp::Alignment::BottomLeft)
        ->setSize(50.0f, 50.0f);

    for(int x=0; x<field_size; x++)
    {
        for(int y=0; y<field_size; y++)
        {
            FieldItem* item = new FieldItem(
                owner, "", "", flag_texture, flag_color,
                uncleared_back, uncleared_back_color, uncleared_front_color,
                cleared_back, cleared_back_color, cleared_front_color,
                [this, x, y](bool value)
                {
                    if (flag_mode) onFieldRightClick(x, y);
                    else onFieldClick(x, y);
                },
                [this, x, y](bool value)
                {
                    onFieldRightClick(x, y);
                }
            );

            item
                ->setSize(50, 50)
                ->setPosition(x * 50 - field_size * 25, 25 + y * 50 - field_size * 25, sp::Alignment::Center);
            board.emplace_back(item);
        }
    }
    reset();
}

MineSweeper::~MineSweeper()
{
    // Explicitly destroy GUI controls
    if (attempts_label) attempts_label->destroy();
    if (flag_mode_toggle) flag_mode_toggle->destroy();
}

void MineSweeper::disable()
{
    MiniGame::disable();
    for(int x=0; x < field_size; x++)
    {
        for(int y=0; y < field_size; y++)
        {
            FieldItem* item = getFieldItem(x, y);
            item->setFlagged(false);
            item
                ->setValue(false)
                ->setText("")
                ->disable();
        }
    }
    attempts_label->hide();
    flag_mode_toggle->hide();
}

void MineSweeper::reset()
{
    MiniGame::reset();
    for(int x=0; x < field_size; x++)
    {
        for(int y=0; y < field_size; y++)
        {
            FieldItem* item = getFieldItem(x, y);
            item->setFlagged(false);
            item
                ->setValue(false)
                ->setText("")
                ->enable();
            item->bomb = false;
        }
    }
    for(int n=0; n < bomb_count; n++)
    {
        int x = irandom(0, field_size - 1);
        int y = irandom(0, field_size - 1);

        if (getFieldItem(x, y)->bomb)
        {
            n--;
            continue;
        }
        getFieldItem(x, y)->bomb = true;
    }
    error_count = 0;
    correct_count = 0;
    flag_mode = false;
    flag_mode_toggle->setValue(false);
    attempts_label->show();
    flag_mode_toggle->show();
    updateAttemptsLabel();
}

float MineSweeper::getProgress()
{
    return (float)correct_count / (float)(field_size * field_size - bomb_count);
}

void MineSweeper::gameComplete()
{
    bool success = correct_count == (field_size * field_size) - bomb_count;
    parent->onMiniGameComplete(success);
    game_complete = true;
}

glm::vec2 MineSweeper::getBoardSize()
{
    return glm::vec2(field_size*50, field_size*50);
}

void MineSweeper::onFieldClick(int x, int y)
{
    FieldItem* item = getFieldItem(x, y);

    if (item->getValue() || item->getText() == "X" || item->isFlagged() || error_count > 1 || correct_count == (field_size * field_size - bomb_count))
    {
        //Unpressing an already pressed button, or flagged tile, or game over.
        return;
    }

    item->setValue(true);

    if (item->bomb)
    {
        item
            ->setValue(false)
            ->setText("X");
        error_count++;
        updateAttemptsLabel();
    }
    else
    {
        correct_count++;
        int proximity = 0;
        if (x > 0 && y > 0 && getFieldItem(x - 1, y - 1)->bomb) proximity++;
        if (x > 0 && getFieldItem(x - 1, y)->bomb) proximity++;
        if (x > 0 && y < field_size - 1 && getFieldItem(x - 1, y + 1)->bomb) proximity++;

        if (y > 0 && getFieldItem(x, y - 1)->bomb) proximity++;
        if (y < field_size - 1 && getFieldItem(x, y + 1)->bomb) proximity++;

        if (x < field_size - 1 && y > 0 && getFieldItem(x + 1, y - 1)->bomb) proximity++;
        if (x < field_size - 1 && getFieldItem(x + 1, y)->bomb) proximity++;
        if (x < field_size - 1 && y < field_size - 1 && getFieldItem(x + 1, y + 1)->bomb) proximity++;

        if (proximity < 1)
            item->setText("");
        else
            item->setText(string(proximity));

        if (proximity < 1)
        {
            //if no bombs found in proximity, auto click on all surrounding tiles
            if (x > 0 && y > 0) onFieldClick(x - 1, y - 1);
            if (x > 0) onFieldClick(x - 1, y);
            if (x > 0 && y < field_size - 1) onFieldClick(x - 1, y + 1);

            if (y > 0) onFieldClick(x, y - 1);
            if (y < field_size - 1) onFieldClick(x, y + 1);

            if (x < field_size - 1 && y > 0) onFieldClick(x + 1, y - 1);
            if (x < field_size - 1) onFieldClick(x + 1, y);
            if (x < field_size - 1 && y < field_size - 1) onFieldClick(x + 1, y + 1);
        }
    }

    if (error_count > 1 || correct_count == (field_size * field_size - bomb_count))
    {
        gameComplete();
    }
}

void MineSweeper::onFieldRightClick(int x, int y)
{
    FieldItem* item = getFieldItem(x, y);

    // Don't allow flagging already revealed tiles or revealed bombs
    if (item->getValue() || item->getText() == "X") return;

    // Don't allow flagging after game is over
    if (error_count > 1 || correct_count == (field_size * field_size - bomb_count)) return;

    // Toggle flag
    item->setFlagged(!item->isFlagged());
}

void MineSweeper::updateAttemptsLabel()
{
    int attempts_remaining = MAX_ATTEMPTS - error_count;
    string attempts_text = static_cast<string>("{remaining}/{max}").format({{"remaining", attempts_remaining}, {"max", MAX_ATTEMPTS}});
    if (difficulty > 1) attempts_text = tr("minesweeper", "Attempts: ") + attempts_text;
    else attempts_text = "X: " + attempts_text;
    attempts_label->setText(attempts_text);
}

MineSweeper::FieldItem* MineSweeper::getFieldItem(int x, int y)
{
    return dynamic_cast<MineSweeper::FieldItem*>(board[x * field_size + y]);
}

MineSweeper::FieldItem::FieldItem(GuiContainer* owner, string id, string text, string flag_texture, glm::u8vec4 flag_color, string uncleared_back, glm::u8vec4 uncleared_back_color, glm::u8vec4 uncleared_front_color, string cleared_back, glm::u8vec4 cleared_back_color, glm::u8vec4 cleared_front_color, func_t left_func, func_t right_func)
: GuiToggleButton(owner, id, text, nullptr), bomb(false), flag_texture(flag_texture), uncleared_back(uncleared_back), uncleared_back_color(uncleared_back_color), uncleared_front_color(uncleared_front_color), cleared_back(cleared_back), cleared_back_color(cleared_back_color), cleared_front_color(cleared_front_color), left_click_func(left_func), right_click_func(right_func), last_button(sp::io::Pointer::Button::Unknown)
{
    back_style = theme->getStyle("minesweeper.uncleared.back");
    front_style = theme->getStyle("minesweeper.uncleared.front");
    back_on_style = theme->getStyle("minesweeper.cleared.back");
    front_on_style = theme->getStyle("minesweeper.cleared.front");
    setIconColor(flag_color);
}

void MineSweeper::FieldItem::onDraw(sp::RenderTarget& renderer)
{
    const auto& back = value ? back_on_style->get(getState()) : back_style->get(getState());
    const auto& front = value ? front_on_style->get(getState()) : front_style->get(getState());

    if (getState() == GuiElement::State::Normal)
        renderer.drawStretched(rect, value ? cleared_back : uncleared_back, value ? cleared_back_color : uncleared_back_color);
    else
        renderer.drawStretched(rect, back.texture, back.color);

    if (icon_name != "")
        renderer.drawRotatedSprite(icon_name, getCenterPoint(), rect.size.y * 0.8f, icon_rotation, icon_color_set ? icon_color : (front.icon_color_set ? front.icon_color : front.color));

    glm::u8vec4 text_color = front.color;
    if (getState() == GuiElement::State::Normal)
        text_color = value ? cleared_front_color : uncleared_front_color;
    renderer.drawText(rect, text, sp::Alignment::Center, text_size > 0 ? text_size : front.size, front.font, text_color);
}

void MineSweeper::FieldItem::setFlagged(bool flagged)
{
    this->flagged = flagged;
    setIcon(flagged ? flag_texture : "", sp::Alignment::Center);
}

bool MineSweeper::FieldItem::onMouseDown(sp::io::Pointer::Button button, glm::vec2 position, sp::io::Pointer::ID id)
{
    last_button = button;
    return true;
}

void MineSweeper::FieldItem::onMouseUp(glm::vec2 position, sp::io::Pointer::ID id)
{
    if (!rect.contains(position)) return;

    if ((last_button == sp::io::Pointer::Button::Left || last_button == sp::io::Pointer::Button::Touch ) && left_click_func)
    {
        func_t f = left_click_func;
        f(getValue());
    }
    else if (last_button == sp::io::Pointer::Button::Right && right_click_func)
    {
        func_t f = right_click_func;
        f(getValue());
    }
}
