#pragma once
namespace LunaRmlSocial
{
    enum Kind { Party, Settings, Trade };
    enum Hit { None, Drag, Close, Options, Prev, Next, Promote, Kick, Leave, ExpEqual, ExpLevel, LootShare, LootOrder, HpToggle, Save, AddMoney, RemoveMoney, Unlock, Commit, MemberFirst=100 };
    struct Box{int x,y,w,h;};
    struct Point{int x,y;};
    inline int Clamp(int x,int lo,int hi){if(hi<lo)hi=lo;return x<lo?lo:x>hi?hi:x;}
    inline bool Inside(Box b,int x,int y){return x>=b.x&&x<b.x+b.w&&y>=b.y&&y<b.y+b.h;}
    inline int Percent(int x,int max){return max>0?int(100LL*Clamp(x,0,max)/max):0;}
    inline int Fill(int x,int max,int width){return max>0?int(1LL*Clamp(x,0,max)*width/max):0;}
    constexpr int PartyW=300,PartyRows=7,PartyTop=76,PartyPitch=50,PartyFooter=42,SettingsW=350,SettingsH=352;
    constexpr int MemberBuffs=12,Icon=40,TradeSlots=10;
    inline int PartyCapacity(int screenH){return Clamp((screenH-PartyTop-PartyFooter)/PartyPitch,1,PartyRows);}
    inline int PartyVisible(int count,int screenH){return Clamp(count,1,PartyCapacity(screenH));}
    inline int PartyHeight(int rows){return PartyTop+PartyPitch*rows+PartyFooter;}
    inline Box PartyRow(int i){return {12,PartyTop+i*PartyPitch,276,48};}
    constexpr Box PartyOptions{198,8,90,24};
    constexpr Box PartyPrev{12,56,24,18},PartyNext{264,56,24,18};
    inline Box PartyPromote(int h){return {12,h-33,107,25};}
    inline Box PartyKick(int h){return {123,h-33,65,25};}
    inline Box PartyLeave(int h){return {192,h-33,96,25};}
    inline int PartyAction(int x,int y,int h,int rows)
    {
        if(Inside(PartyOptions,x,y))return Options;
        if(Inside({0,0,PartyW,36},x,y))return Drag;
        if(Inside(PartyPrev,x,y))return Prev;
        if(Inside(PartyNext,x,y))return Next;
        for(int i=0;i<rows;++i)if(Inside(PartyRow(i),x,y))return MemberFirst+i;
        if(Inside(PartyPromote(h),x,y))return Promote;
        if(Inside(PartyKick(h),x,y))return Kick;
        if(Inside(PartyLeave(h),x,y))return Leave;
        return None;
    }
    constexpr Box SettingsClose{314,8,24,24},SettingsExpEqual{12,74,326,31},SettingsExpLevel{12,110,326,31},
        SettingsLootShare{12,169,326,31},SettingsLootOrder{12,205,326,31},SettingsHp{12,265,326,32},
        SettingsCancel{12,314,110,27},SettingsSave{226,314,112,27};
    inline int SettingsAction(int x,int y)
    {
        if(Inside(SettingsClose,x,y)||Inside(SettingsCancel,x,y))return Close;
        if(Inside({0,0,SettingsW,36},x,y))return Drag;
        if(Inside(SettingsExpEqual,x,y))return ExpEqual;
        if(Inside(SettingsExpLevel,x,y))return ExpLevel;
        if(Inside(SettingsLootShare,x,y))return LootShare;
        if(Inside(SettingsLootOrder,x,y))return LootOrder;
        if(Inside(SettingsHp,x,y))return HpToggle;
        if(Inside(SettingsSave,x,y))return Save;
        return None;
    }
    // Narrow clients retain a stacked trade arrangement so inventory can sit beside it.
    inline bool CompactTrade(int sw){return sw<1080;}
    inline int TradeW(bool c){return c?282:530;}
    inline int TradeH(bool c){return c?446:286;}
    inline Box TradeCard(bool c,int side){return {c?12:12+256*side,c?44+168*side:44,c?258:250,160};}
    inline Box TradeClose(bool c){return {TradeW(c)-36,8,24,24};}
    inline Point TradePoint(bool c,int side,int i)
    {const Box b=TradeCard(c,side);return {b.x+11+44*(i%5),b.y+34+44*(i/5)};}
    inline Box MoneyAdd(bool c){const Box b=TradeCard(c,0);return {b.x+b.w-101,b.y+128,44,23};}
    inline Box MoneyRemove(bool c){const Box b=TradeCard(c,0);return {b.x+b.w-53,b.y+128,45,23};}
    inline Box TradeCancel(bool c){return {12,TradeH(c)-39,c?76:116,29};}
    inline Box TradeUnlock(bool c){return {c?92:132,TradeH(c)-39,c?76:110,29};}
    inline Box TradeCommit(bool c){return {c?172:246,TradeH(c)-39,c?98:272,29};}
    inline int TradeAction(bool c,int x,int y)
    {
        if(Inside(TradeClose(c),x,y))return Close;
        if(Inside({0,0,TradeW(c),36},x,y))return Drag;
        if(Inside(MoneyAdd(c),x,y))return AddMoney;
        if(Inside(MoneyRemove(c),x,y))return RemoveMoney;
        if(Inside(TradeCancel(c),x,y))return Close;
        if(Inside(TradeUnlock(c),x,y))return Unlock;
        if(Inside(TradeCommit(c),x,y))return Commit;
        return None;
    }
    struct Chrome
    {
        bool active=false,over=false;
        int oldW=0,oldH=0,pressed=None,hover=None,mx=0,my=0,dx=0,dy=0;
        void ResetInput(){pressed=hover=None;over=false;}
    };
    inline bool Fits(Kind kind,int sw,int sh){
        if(kind==Party)return sw>=PartyW&&sh>=PartyHeight(1);
        if(kind==Settings)return sw>=SettingsW&&sh>=SettingsH;
        return sw>=TradeW(CompactTrade(sw))&&sh>=TradeH(CompactTrade(sw));
    }
}
