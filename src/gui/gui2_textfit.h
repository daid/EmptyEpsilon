#pragma once

#include "stringImproved.h"
#include "rect.h"

namespace sp { class Font; }

namespace gui_text_fit
{
    // Get the width of a 9-seg HV's middle segment.
    sp::Rect getMiddleRect(sp::Rect rect, float corner_size);
    // Constrain a text rect to a 9-seg HV's middle segment.
    sp::Rect constrainToMiddleSegment(sp::Rect text_rect, sp::Rect background_rect, float corner_size, bool vertical);

    // Truncate a string to a given maximum width, if necessary.
    string truncateToWidth(sp::Font* font, const string& text, float text_size, float max_width);

    // Format text into a button.
    struct ButtonTextLayout
    {
        string text;
        float text_size;
    };
    ButtonTextLayout layoutButtonText(sp::Font* font, const string& text, float text_size, float max_width);
}
