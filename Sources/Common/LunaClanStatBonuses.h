#pragma once
#include <cstdint>
#include <cstring>

namespace LunaClanStatBonus
{
    // Index: STR, DEX, INT, CON, CHARM, SENSE, ATK, ATK SPD.
    struct Rates { std::uint8_t values[8]{}; };
    static_assert(sizeof(Rates)==8,"Clan rate ABI");
    inline int Index(int ability)
    {return ability>=10&&ability<=15?ability-10:ability==18?6:ability==24?7:-1;}
    inline bool Valid(const Rates& r){for(auto x:r.values)if(x>100)return false;return true;}
    inline bool Equal(const Rates& a,const Rates& b){return std::memcmp(a.values,b.values,sizeof(a.values))==0;}
    inline int Bonus(int base,int percent)
    {return base>0&&percent>0&&percent<=100?int(std::int64_t(base)*percent/100):0;}
    // Existing unarmed AP formula, in exact integer tenths.
    inline int UnarmedAttack(int str,int dex,int level)
    {return int((std::int64_t(str)*5+std::int64_t(dex)*3+std::int64_t(level)*2)/10);}
    inline int UnarmedSpeed(int unarmedWeaponSpeed)
    {return unarmedWeaponSpeed+5>0?1500/(unarmedWeaponSpeed+5):0;}
    inline short AddShort(short base,int add)
    {const int sum=int(base)+add;return static_cast<short>(sum>32767?32767:sum<-32768?-32768:sum);}
}
