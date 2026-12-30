#pragma once

#include <string>
#include <vector>

namespace LunaRmlTooltipWrap
{
    // Character boundary for an explicitly UTF-8 data source.
    // Malformed input still advances by one byte instead of looping.
    inline std::size_t NextUtf8(const std::string& text, std::size_t pos)
    {
        if (pos >= text.size())
            return text.size();
        const auto first = static_cast<unsigned char>(text[pos]);
        std::size_t count = 1;
        if (first >= 0xc2 && first <= 0xdf) count = 2;
        else if (first >= 0xe0 && first <= 0xef) count = 3;
        else if (first >= 0xf0 && first <= 0xf4) count = 4;
        if (count > text.size() - pos)
            return pos + 1;
        for (std::size_t i = 1; i < count; ++i)
            if ((static_cast<unsigned char>(text[pos + i]) & 0xc0) != 0x80)
                return pos + 1;
        return pos + count;
    }

    // Wrap at whole words using the caller's actual font measurement.
    // Only a word too wide to fit alone may be broken, at a complete
    // character boundary. Explicit paragraph breaks are retained.
    template<class Measure, class NextCharacter>
    std::vector<std::string> Wrap(const std::string& text, int limit,
        Measure measure, NextCharacter nextCharacter)
    {
        std::vector<std::string> lines;
        if (text.empty() || limit <= 0)
            return lines;

        std::size_t paragraphStart = 0;
        for (;;)
        {
            const std::size_t newline = text.find_first_of("\r\n", paragraphStart);
            const std::size_t end = newline == std::string::npos ? text.size() : newline;
            std::string line;
            std::size_t pos = paragraphStart;
            while (pos < end)
            {
                // Soft horizontal whitespace is normalized between words.
                while (pos < end && (text[pos] == ' ' || text[pos] == '\t'))
                    ++pos;
                if (pos == end)
                    break;

                const std::size_t space = text.find_first_of(" \t", pos);
                const std::size_t wordEnd =
                    (space == std::string::npos || space > end) ? end : space;
                const std::string word = text.substr(pos, wordEnd - pos);
                pos = wordEnd;

                if (!line.empty())
                {
                    const std::string candidate = line + " " + word;
                    if (measure(candidate) <= limit)
                    {
                        line = candidate;
                        continue;
                    }
                    lines.push_back(line);
                    line.clear();
                }

                if (measure(word) <= limit)
                {
                    line = word;
                    continue;
                }

                // A long unbroken token (e.g. CJK text or an item-code)
                // is the only case where a mid-word break is necessary.
                std::size_t begin = 0;
                std::size_t cursor = 0;
                while (cursor < word.size())
                {
                    std::size_t next = nextCharacter(word, cursor);
                    if (next <= cursor || next > word.size())
                        next = cursor + 1;
                    if (cursor > begin &&
                        measure(word.substr(begin, next - begin)) > limit)
                    {
                        lines.push_back(word.substr(begin, cursor - begin));
                        begin = cursor;
                    }
                    cursor = next;
                }
                line = word.substr(begin);
            }

            lines.push_back(line);
            if (newline == std::string::npos)
                break;
            paragraphStart = newline + 1;
            if (text[newline] == '\r' && paragraphStart < text.size() &&
                text[paragraphStart] == '\n')
                ++paragraphStart;
        }

        // Do not create a tooltip section from empty/whitespace-only text.
        std::size_t first = 0;
        while (first < lines.size() && lines[first].empty())
            ++first;
        while (lines.size() > first && lines.back().empty())
            lines.pop_back();
        lines.erase(lines.begin(), lines.begin() + first);
        return lines;
    }
}
