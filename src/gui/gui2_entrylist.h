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
        string icon_name = "";
        GuiEntry(string name, string value) : name(name), value(value) {}
    };

protected:
    std::vector<GuiEntry> entries;
    int selection_index;
    func_t func;
    typedef std::function<bool(const GuiEntry&, const GuiEntry&)> sort_func;
    void sortEntries(sort_func func);
public:
    GuiEntryList(GuiContainer* owner, string id, func_t func);

    GuiEntryList* setOptions(const std::vector<string>& options);
    GuiEntryList* setOptions(const std::vector<string>& options, const std::vector<string>& values);

    void setEntryName(int index, string name);
    void setEntryValue(int index, string value);
    void setEntryIcon(int index, string icon_name);
    void setEntry(int index, string name, string value);

    int addEntry(string name, string value);
    int indexByValue(string value) const;
    void removeEntry(int index);
    void sortByName();
    void sortByValue();
    void clear();
    int entryCount() const;
    string getEntryName(int index) const;
    string getEntryValue(int index) const;
    string getEntryIcon(int index) const;

    int getSelectionIndex() const;
    GuiEntryList* setSelectionIndex(int index);
    string getSelectionValue() const;
protected:
    void callback();
private:
    virtual void entriesChanged();

};
