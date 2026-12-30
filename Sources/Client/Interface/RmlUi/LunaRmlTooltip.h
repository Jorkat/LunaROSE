#pragma once

namespace LunaRmlTooltip
{
    // Geometry is shared by the RML skin and the original colored text.
    // These functions are independent of Win32/DX9 so they can be tested.
    struct Layout
    {
        int x = 0, y = 0, width = 0, height = 0;
        int padX = 0, padY = 0, contentWidth = 0, rowPitch = 0;
        int titleGap = 0;

        int TextX() const { return x + padX; }
        int RowY(int index) const
        {
            return y + padY + index * rowPitch + (index > 0 ? titleGap : 0);
        }
        bool HasTitle() const { return titleGap > 0; }
    };

    inline int Clamp(int value, int lo, int hi)
    {
        return value < lo ? lo : (value > hi ? hi : value);
    }

    inline bool MakeLayout(int anchorX, int anchorY, int oldWidth, int oldHeight,
        int rows, bool title, int screenWidth, int screenHeight, Layout& result)
    {
        constexpr int margin = 2;
        if (screenWidth <= 2 * margin || screenHeight <= 2 * margin ||
            rows <= 0 || oldWidth < 3 || oldHeight <= 0)
            return false;

        const int availableW = screenWidth - 2 * margin;
        const int availableH = screenHeight - 2 * margin;
        const int content = oldWidth - 2;
        // The native renderer used 17px per line and measured 18px.
        // Leave too-large legacy content on its original path rather
        // than silently dropping the last lines or changing the font.
        if (content > availableW || rows > availableH / 17)
            return false;

        for (int compact = 0; compact < 2; ++compact)
        {
            Layout candidate;
            candidate.padX = compact ? 4 : 10;
            candidate.padY = compact ? 3 : 8;
            candidate.rowPitch = compact ? 17 : 18;
            candidate.titleGap = (!compact && title && rows > 1) ? 6 : 0;
            candidate.contentWidth = content;
            // Check before adding to avoid overflow on malformed sizes.
            if (content > availableW - 2 * candidate.padX ||
                rows > (availableH - 2 * candidate.padY - candidate.titleGap) /
                    candidate.rowPitch)
                continue;
            candidate.width = content + 2 * candidate.padX;
            candidate.height = rows * candidate.rowPitch +
                2 * candidate.padY + candidate.titleGap;

            candidate.x = Clamp(anchorX, margin, screenWidth - margin - candidate.width);
            // Preserve the old lower edge when possible. This keeps
            // skill/buff tooltips that are anchored above an icon above it.
            const int extraHeight = candidate.height > oldHeight ?
                candidate.height - oldHeight : 0;
            // Clamp the untrusted anchor before subtracting.
            const int safeY = Clamp(anchorY, 0, screenHeight);
            candidate.y = Clamp(safeY - extraHeight, margin,
                screenHeight - margin - candidate.height);
            result = candidate;
            return true;
        }
        return false;
    }

    // Frame, header and divider only. CInfo paints the existing CTString
    // parts on top, preserving native colors, fonts and formats.
    bool Draw(const Layout& layout, int screenWidth, int screenHeight);
}
