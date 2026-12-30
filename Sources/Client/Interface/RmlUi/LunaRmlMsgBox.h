#pragma once

class CTMsgBox;
class CTButton;
class CTImage;
class CTCaption;
class CJStringParser;

namespace LunaRmlMsgBox
{
    // Configure the real native geometry before parsing text or centering.
    void ConfigureWidth(CTMsgBox& box, CTImage* top, CTImage* middle,
        CTImage* bottom, CTCaption* caption);
    void FinalizeLayout(CTMsgBox& box, CTButton* ok, CTButton* cancel,
        CTImage* top, CTImage* middle, CTImage* bottom,
        int extraHeight, CJStringParser& parser);

    // Keep the original CTButton hit tests, sounds and command dispatch.
    // In particular, BT_NONE must never leave an old button clickable.
    void SyncButtons(CTMsgBox& box, CTButton* ok, CTButton* cancel);

    // Called at the original dialog's draw position in the sprite batch.
    // Returns false if RmlUi cannot render; the caller can draw the old UI.
    bool Draw(CTMsgBox& box, CTButton* ok, CTButton* cancel,
        CTImage* top, CTImage* middle, CTImage* bottom,
        int extraHeight, CJStringParser& parser);

    // Called before Rml::Shutdown().
    void Reset();
}
