#include "gui2_entrylist.h"

GuiEntryList::GuiEntryList(GuiContainer* owner, string id, func_t func)
: GuiElement(owner, id), selection_index(-1), func(func)
{
}

GuiEntryList* GuiEntryList::setOptions(const std::vector<string>& options)
{
    entries.clear();
    entries.reserve(options.size());
    for(const auto& option : options)
    {
        entries.emplace_back(option, option);
    }
    entriesChanged();
    return this;
}

GuiEntryList* GuiEntryList::setOptions(const std::vector<string>& options, const std::vector<string>& values)
{
    auto count = std::min(options.size(), values.size());
    entries.clear();
    entries.reserve(entries.size() + count);
    for(unsigned int n=0; n<count; n++)
    {
        entries.emplace_back(options[n], values[n]);
    }
    entriesChanged();
    return this;
}

void GuiEntryList::setEntryName(int index, string name)
{
    if (!isValidIndex(index)) return;
    entries[index].name = name;
    entriesChanged();
}

void GuiEntryList::setEntryValue(int index, string value)
{
    if (!isValidIndex(index)) return;
    entries[index].value = value;
    entriesChanged();
}

void GuiEntryList::setEntryColor(int index, glm::u8vec4 color)
{
    if (!isValidIndex(index)) return;
    entries[index].color = color;
    entriesChanged();
}

void GuiEntryList::setEntryIcon(int index, string icon_name)
{
    if (!isValidIndex(index)) return;
    entries[index].icon_name = icon_name;
    entriesChanged();
}

void GuiEntryList::setEntryIconColor(int index, glm::u8vec4 color)
{
    if (!isValidIndex(index)) return;
    entries[index].icon_color = color;
    entriesChanged();
}

void GuiEntryList::setEntry(int index, string name, string value)
{
    if (!isValidIndex(index)) return;
    entries[index].value = value;
    entries[index].name = name;
    entriesChanged();
}

int GuiEntryList::addEntry(string name, string value)
{
    entries.emplace_back(name, value);
    entriesChanged();
    return entries.size() - 1;
}

int GuiEntryList::indexByValue(string value) const
{
    for(unsigned int n=0; n<entries.size(); n++)
        if (entries[n].value == value)
            return n;
    return -1;
}

void GuiEntryList::removeEntry(int index)
{
    if (!isValidIndex(index)) return;
    entries.erase(entries.begin() + index);
    if (selection_index == index)
        setSelectionIndex(-1);
    if (selection_index > index)
        setSelectionIndex(selection_index - 1);
    entriesChanged();
}

void GuiEntryList::clear()
{
    entries.clear();
    setSelectionIndex(-1);
    entriesChanged();
}

int GuiEntryList::entryCount() const
{
    return entries.size();
}

string GuiEntryList::getEntryName(int index) const
{
    if (!isValidIndex(index)) return "";
    return entries[index].name;
}

string GuiEntryList::getEntryValue(int index) const
{
    if (!isValidIndex(index)) return "";
    return entries[index].value;
}

string GuiEntryList::getEntryIcon(int index) const
{
    if (!isValidIndex(index)) return "";
    return entries[index].icon_name;
}

int GuiEntryList::getSelectionIndex() const
{
    return selection_index;
}

GuiEntryList* GuiEntryList::setSelectionIndex(int index)
{
    selection_index = index;
    entriesChanged();
    return this;
}

bool GuiEntryList::isValidIndex(int index) const
{
    return index >= 0 && index < static_cast<int>(entries.size());
}

string GuiEntryList::getSelectionValue() const
{
    if (!isValidIndex(selection_index)) return "";
    return entries[selection_index].value;
}

void GuiEntryList::entriesChanged()
{
}

void GuiEntryList::callback()
{
    if (func)
    {
        func_t f = func;
        if (isValidIndex(selection_index))
            f(selection_index, entries[selection_index].value);
        else
            f(selection_index, "");
    }
}
