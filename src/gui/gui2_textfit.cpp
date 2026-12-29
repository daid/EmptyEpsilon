#include "gui2_textfit.h"
#include "graphics/font.h"

namespace gui_text_fit
{
    static constexpr float EPSILON = 0.001f;
    static const string ELLIPSIS = "...";

    // Returns true if the given width fits the given max with a small
    // floating-point tolerance.
    static bool fits(float width, float max_width)
    {
        return width <= max_width + EPSILON;
    }

    // Measures the width of a given string in the given font. Fancy front-end
    // to PreparedFontString::getUsedAreaSize().
    static glm::vec2 measure(sp::Font* font, std::string_view text, float text_size)
    {
        // No font or text, don't bother, return 0,0.
        if (!font || text.empty()) return {0.0f, 0.0f};

        auto prepared = font->prepare(
            text,
            32,
            text_size,
            {255, 255, 255, 255},
            {0.0f, 0.0f},
            sp::Alignment::TopLeft,
            0
        );

        return prepared.getUsedAreaSize();
    }

    // Returns byte offsets for start/end of UTF-8 characters in a string.
    static std::vector<size_t> getUtf8Boundaries(std::string_view text)
    {
        std::vector<size_t> boundaries;
        boundaries.push_back(0);

        for (size_t i = 1; i < text.size(); i++)
        {
            // Don't count continuations.
            if ((static_cast<unsigned char>(text[i]) & 0xC0) != 0x80)
                boundaries.push_back(i);
        }

        if (boundaries.back() != text.size()) boundaries.push_back(text.size());

        return boundaries;
    }

    // Returns the truncated string with an ellipses suffixed.
    static string makeEllipsized(std::string_view text, size_t length)
    {
        string result(text.substr(0, length));
        result += ELLIPSIS;
        return result;
    }

    sp::Rect getMiddleRect(sp::Rect rect, float corner_size)
    {
        corner_size = std::min(corner_size, rect.size.y * 0.5f);
        corner_size = std::min(corner_size, rect.size.x * 0.5f);

        return sp::Rect(
            rect.position.x + corner_size,
            rect.position.y + corner_size,
            std::max(0.0f, rect.size.x - corner_size * 2.0f),
            std::max(0.0f, rect.size.y - corner_size * 2.0f)
        );
    }

    // Constrain a text rect to a 9-seg HV's middle segment.
    sp::Rect constrainToMiddleSegment(sp::Rect text_rect, sp::Rect background_rect, float corner_size, bool vertical)
    {
        const sp::Rect middle = getMiddleRect(background_rect, corner_size);

        if (vertical)
        {
            const float top = std::max(text_rect.position.y, middle.position.y);
            const float bottom = std::min(text_rect.position.y + text_rect.size.y, middle.position.y + middle.size.y);
            text_rect.position.y = top;
            text_rect.size.y = std::max(0.0f, bottom - top);
        }
        else
        {
            const float left = std::max(text_rect.position.x, middle.position.x);
            const float right = std::min(text_rect.position.x + text_rect.size.x, middle.position.x + middle.size.x);
            text_rect.position.x = left;
            text_rect.size.x = std::max(0.0f, right - left);
        }

        return text_rect;
    }

    string truncateToWidth(sp::Font* font, const string& text, float text_size, float max_width)
    {
        // No text or font? Don't bother.
        if (text.empty() || !font) return text;

        // Fits already? Don't bother.
        if (fits(measure(font, text, text_size).x, max_width)) return text;

        // Not wide enough to fit even an ellipsis? Return blank.
        if (max_width <= 0.0f || !fits(measure(font, ELLIPSIS, text_size).x, max_width))
            return string();

        // Truncate the string and tack an ellipsis suffix.
        const auto boundaries = getUtf8Boundaries(text);
        size_t low = 0;
        size_t high = boundaries.size() - 1;
        while (low < high)
        {
            const size_t mid = low + (high - low + 1) / 2;
            const string candidate = makeEllipsized(text, boundaries[mid]);
            if (fits(measure(font, candidate, text_size).x, max_width))
                low = mid;
            else
                high = mid - 1;
        }

        return makeEllipsized(text, boundaries[low]);
    }

    // Format text into a button.
    ButtonTextLayout layoutButtonText(sp::Font* font, const string& text, float text_size, float max_width)
    {
        // No text/font/space? Don't bother.
        if (text.empty() || !font || text_size <= 0.0f) return {text, text_size};
        if (max_width <= 0.0f) return {string(), text_size};

        // If it fits, it sets.
        const float full_width = measure(font, text, text_size).x;
        if (fits(full_width, max_width)) return {text, text_size};

        // If it overflows, determine what to do about it.
        const float overflow = full_width - max_width;
        if (overflow < full_width * 0.2f)
        {
            float fitted_size = text_size * max_width / full_width;
            for (int attempt = 0; attempt < 4; attempt++)
            {
                const float width = measure(font, text, fitted_size).x;
                if (fits(width, max_width)) break;
                fitted_size *= max_width / width;
            }
            return {text, fitted_size};
        }

        return {truncateToWidth(font, text, text_size, max_width), text_size};
    }
}
