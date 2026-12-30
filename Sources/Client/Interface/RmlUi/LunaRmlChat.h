#pragma once

class CChatDLG;
class CWinCtrl;

namespace LunaRmlChat
{
    // Visual-only view. The CChatDLG remains the only input and message owner.
    bool Draw(CChatDLG& chat, int activeListId, int activeScrollId, int selectedTab);

    // Skip only native skins when Draw succeeded. Leave the actual edit/list
    // drawing active for chat colors, IME and native item link hitboxes.
    bool IsSkinned(CWinCtrl* control);
}
