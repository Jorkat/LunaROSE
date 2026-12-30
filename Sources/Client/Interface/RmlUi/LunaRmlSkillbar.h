#pragma once

class CTButton;
class CQuickBAR;

namespace LunaRmlSkillbar
{
    bool Draw(CQuickBAR& bar, bool vertical, int page, CTButton* const (&buttons)[5]);
    void Reset();
}
