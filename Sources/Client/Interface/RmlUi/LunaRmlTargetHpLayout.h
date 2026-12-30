#pragma once

// Layout uses physical screen pixels. 22px is the original bar height,
// including its one-pixel border. Width is fixed even on ultrawide screens.
namespace LunaRmlTargetHp
{
    constexpr int PreferredWidth = 360;
    constexpr int BarHeight = 22;
    constexpr int Border = 1;
    constexpr int NameY = 140;
    constexpr int BarY = 160;
    constexpr int StatusY = BarY + 28;
    constexpr int InnerHeight = BarHeight - 2 * Border;

    inline int Width(int screenWidth)
    {
        if (screenWidth <= 24) return 0;
        const int available = screenWidth - 24;
        return available < PreferredWidth ? available : PreferredWidth;
    }

    inline int Left(int screenWidth, int width)
    {
        return (screenWidth - width) / 2;
    }

    inline int FillPixels(int hp, int maxHP, int innerWidth)
    {
        if (hp <= 0 || maxHP <= 0 || innerWidth <= 0) return 0;
        if (hp >= maxHP) return innerWidth;
        // Boss HP can overflow a 32-bit multiplication.
        return static_cast<int>(static_cast<long long>(hp) * innerWidth / maxHP);
    }
}
