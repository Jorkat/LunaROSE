#pragma once

// Shared native hitbox / RmlUi layout. Icon art stays at the engine's
// original 40x40 slot size, in pixels (not scaled with aspect ratio).
namespace LunaSkillbarLayout
{
    constexpr int kSlots = 12;
    constexpr int kPages = 4;
    constexpr int kButtons = 5; // four pages and rotate
    struct Box { int x, y, w, h; };
    struct Layout
    {
        int width, height;
        Box caption;
        Box buttons[kButtons];
        Box slots[kSlots];
    };

    inline constexpr Layout Make(bool vertical)
    {
        Layout l{};
        l.width = vertical ? 102 : 560;
        l.height = vertical ? 390 : 88;
        l.caption = {4, 2, vertical ? 70 : 79, 23};
        for (int i = 0; i < kPages; ++i)
            l.buttons[i] = vertical
                ? Box{5 + i * 23, 27, 21, 20}
                : Box{86 + i * 28, 4, 25, 21};
        l.buttons[4] = {l.width - 27, 4, 23, 21};
        for (int i = 0; i < kSlots; ++i)
            l.slots[i] = vertical
                ? Box{7 + (i % 2) * 46, 64 + (i / 2) * 56, 40, 40}
                : Box{7 + i * 46, 42, 40, 40};
        return l;
    }

    inline constexpr int Clamp(int value, int size, int screen)
    {
        const int hi = screen > size ? screen - size : 0;
        return value < 0 ? 0 : (value > hi ? hi : value);
    }
}
