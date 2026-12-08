#pragma once

#include "miniGame.h"
#include "gui/gui2_togglebutton.h"

class GuiLabel;
class GuiToggleButton;

/** An implementation of mineSweeper for use as a hacking minigame.
 *  Original implementation by https://github.com/daid
 */
class MineSweeper : public MiniGame {
  public:
    MineSweeper(GuiPanel* owner, GuiHackingDialog* parent, int difficulty);
    virtual ~MineSweeper();
    virtual void reset() override;
    virtual void disable() override;
    virtual float getProgress() override;
    virtual glm::vec2 getBoardSize() override;
  protected:
    virtual void gameComplete() override;
  private:
    static constexpr int MAX_ATTEMPTS = 2;

    void onFieldClick(int x, int y);
    void onFieldRightClick(int x, int y);
    void updateAttemptsLabel();

    int error_count = 0;
    int correct_count = 0;
    int field_size;
    int bomb_count;
    bool flag_mode = false;

    GuiLabel* attempts_label;
    GuiToggleButton* flag_mode_toggle;

    class FieldItem : public GuiToggleButton
    {
    public:
        FieldItem(GuiContainer* owner, string id, string text, string flag_texture, glm::u8vec4 flag_color, string uncleared_back, glm::u8vec4 uncleared_back_color, glm::u8vec4 uncleared_front_color, string cleared_back, glm::u8vec4 cleared_back_color, glm::u8vec4 cleared_front_color, func_t left_func, func_t right_func);

        virtual void onDraw(sp::RenderTarget& renderer) override;
        virtual bool onMouseDown(sp::io::Pointer::Button button, glm::vec2 position, sp::io::Pointer::ID id) override;
        virtual void onMouseUp(glm::vec2 position, sp::io::Pointer::ID id) override;

        void setFlagged(bool flagged);
        bool isFlagged() const { return flagged; }

        bool bomb = false;

    private:
        string flag_texture;
        string uncleared_back;
        glm::u8vec4 uncleared_back_color;
        glm::u8vec4 uncleared_front_color;
        string cleared_back;
        glm::u8vec4 cleared_back_color;
        glm::u8vec4 cleared_front_color;
        bool flagged = false;
        func_t left_click_func;
        func_t right_click_func;
        sp::io::Pointer::Button last_button;
    };
    FieldItem* getFieldItem(int x, int y);
};
