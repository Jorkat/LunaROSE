#pragma once

#include <climits>

namespace LunaRmlNumberInput
{
    constexpr int Width = 220;
    constexpr int Height = 264;
    struct Box { int x,y,w,h; };
    struct Key { unsigned id; const char* element; Box rect; };

    // The control IDs are the original DlgNInput IDs, in display order.
    constexpr Key Keys[] = {
        {17, "key_7", {10,75,64,32}},
        {18, "key_8", {78,75,64,32}},
        {19, "key_9", {146,75,64,32}},
        {14, "key_4", {10,111,64,32}},
        {15, "key_5", {78,111,64,32}},
        {16, "key_6", {146,111,64,32}},
        {11, "key_1", {10,147,64,32}},
        {12, "key_2", {78,147,64,32}},
        {13, "key_3", {146,147,64,32}},
        {10, "key_0", {10,183,64,32}},
        {4,  "key_del", {78,183,64,32}},
        {6,  "key_max", {146,183,64,32}},
        {5,  "key_ok", {10,222,98,32}},
        {3,  "key_cancel", {112,222,98,32}}
    };
    constexpr int KeyCount = sizeof(Keys)/sizeof(Keys[0]);
    constexpr Box InputFrame = {10,34,200,33};
    constexpr Box Edit = {18,42,183,21};

    inline bool Fits(int sw, int sh) { return sw >= Width && sh >= Height; }

    // Validate the full decimal string and saturate before any signed overflow.
    // A negative limit is the existing "no maximum" sentinel.
    inline long long ParseAmount(const char* text, long long limit)
    {
        if (!text || !*text) return 0;
        const long long cap = limit < 0 ? LLONG_MAX : limit;
        long long value = 0;
        for (; *text; ++text)
        {
            if (*text < '0' || *text > '9') return 0;
            const int digit = *text - '0';
            if (value > cap / 10 || (value == cap / 10 && digit > cap % 10))
                value = cap;
            else
                value = value * 10 + digit;
        }
        return value;
    }
}
