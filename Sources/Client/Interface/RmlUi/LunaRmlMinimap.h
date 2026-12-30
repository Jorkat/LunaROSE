#pragma once

class CMinimapDLG;

namespace LunaRmlMinimap
{
    // Draw after the legacy map, indicators and coordinates, with the
    // existing sprite batch active. The map aperture stays transparent.
    // Native controls still own all input and serve as the visual fallback.
    bool Draw(CMinimapDLG& map, bool expanded, bool minimized,
        bool hasMap, const char* zone, int worldX, int worldY,
        int captionHeight);

    // Release before Rml::Shutdown() / device recreation.
    void Reset();
}
