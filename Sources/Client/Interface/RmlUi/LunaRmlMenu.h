#pragma once

class CMenuDlg;

namespace LunaRmlMenu
{
    // Keep the legacy menu and its hitboxes anchored to the Player HUD.
    void Anchor(CMenuDlg& menu);

    // IDs must come from CMenuDlg's own enum, in the RML row order.
    bool Draw(CMenuDlg& menu, const unsigned int (&ids)[10]);

    // Call before Rml::Shutdown() / device recreation.
    void Reset();
}
