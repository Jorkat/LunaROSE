#pragma once

// Read-only preview of the existing LunaROSE server Proc_CRAFT_BREAKUP_REQ.
// The server alone determines the actual results.
namespace LunaSeparationPreview
{
    constexpr int Slots=4;
    struct Range { int low,high; };
    inline int Clamp(int value,int lo,int hi)
    { return value<lo?lo:value>hi?hi:value; }
    inline int GemRisk(int quality) { return Clamp(30-quality/6,0,100); }
    inline bool GemLostOnRisk(int quality) { return quality<=35; }
    inline int RawMaterialNo(int raw,int quality)
    { return (raw-421)*10+Clamp((quality-20)/12,1,10); }
    inline Range MaterialRange(int required,bool equip,int durability,int life)
    {
        if(required<=0) return {0,0};
        const long long factor=equip?durability/2+life/10+100:110;
        return {int(required*111LL*factor/60000),int(required*150LL*factor/60000)};
    }
}
