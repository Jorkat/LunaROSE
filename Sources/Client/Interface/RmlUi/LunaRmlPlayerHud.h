#pragma once

class CAvatarInfoDlg;
class CSlot;

namespace LunaRmlPlayerHud
{
    bool Draw(CAvatarInfoDlg& box, CSlot& equipmentSlot);
    void PrepareWorldHpBar();
    void DrawWorldHpBar(float x, float y, float z, long long hp, long long maxHP);
    void Reset();
}
