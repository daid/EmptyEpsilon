#pragma once

#include "gui2_element.h"
#include "gui2_scrollbar.h"

class GuiEntryList : public GuiElement
{
public:
    typedef std::function<void(int index, string value)> func_t;

private:
    class GuiEntry
    {
    public:
        string name;
        string value;
        glm::u8vec4 color{};
        string icon_name = "";
        glm::u8vec4 icon_color{};
        GuiEntry(string name, string value) : name(name), value(value) {}
    };

protected:
    std::vector<GuiEntry> entries;
    int selection_index;
    func_t func;
public:
    GuiEntryList(GuiContainer* owner, string id, func_t func);

    GuiEntryList* setOptions(const std::vector<string>& options);
    GuiEntryList* setOptions(const std::vector<string>& options, const std::vector<string>& values);

    void setEntryName(int index, string name);
    void setEntryValue(int index, string value);
    void setEntryColor(int index, glm::u8vec4 color);
    void setEntryIcon(int index, string icon_name);
    void setEntryIconColor(int index, glm::u8vec4 color);
    void setEntry(int index, string name, string value);

    int addEntry(string name, string value);
    void removeEntry(int index);
    int indexByValue(string value) const;
    void clear();
    int entryCount() const;

    string getEntryName(int index) const;
    string getEntryValue(int index) const;
    string getEntryIcon(int index) const;
    int getSelectionIndex() const;
    GuiEntryList* setSelectionIndex(int index);
    bool isValidIndex(int index) const;
    string getSelectionValue() const;
protected:
    void callback();
private:
    virtual void entriesChanged();
};
