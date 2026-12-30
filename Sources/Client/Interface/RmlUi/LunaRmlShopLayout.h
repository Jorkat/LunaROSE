#pragma once
namespace LunaRmlShop
{
    constexpr int ShopWidth=368, DealWidth=252, Height=386, Gap=8;
    constexpr int Tabs=4, ShopSlots=48, DealSlots=10, Icon=40, Pitch=43;
    struct Point { int x,y; };
    struct Box { int x,y,w,h; };
    inline int Clamp(int x,int lo,int hi) { if(hi<lo) hi=lo; return x<lo?lo:x>hi?hi:x; }
    inline bool Inside(Box b,int x,int y) { return x>=b.x&&x<b.x+b.w&&y>=b.y&&y<b.y+b.h; }
    inline int Width(bool deal) { return deal?DealWidth:ShopWidth; }
    inline bool Fits(int sw,int sh) { return sw>=ShopWidth+Gap+DealWidth&&sh>=Height; }
    inline Point Start(bool deal,int sw,int sh)
    {
        const int room=sw-ShopWidth-Gap-DealWidth;
        // Leave space for the inventory on the right when the screen allows.
        return {Clamp(room/4,0,room)+(deal?ShopWidth+Gap:0),Clamp((sh-Height)/2,0,sh-Height)};
    }
    inline Point ShopPoint(int i) { return {13+Pitch*(i%8),119+Pitch*(i/8)}; }
    inline Point DealPoint(bool buy,int i) { return {20+Pitch*(i%5),(buy?66:201)+Pitch*(i/5)}; }
    inline Box CloseBox(bool deal) { return {Width(deal)-36,8,24,24}; }
    constexpr Box ConfirmBox{12,343,228,31};
    enum Hit { None, Drag, Close, Confirm, TabFirst=10 };
    inline Box TabBox(int index,unsigned mask)
    {
        int count=0,before=0;
        for(int i=0;i<Tabs;++i) if(mask&(1u<<i)) { ++count; if(i<index) ++before; }
        if(!count||!(mask&(1u<<index))) return {0,0,0,0};
        const int x=12+344*before/count,end=12+344*(before+1)/count;
        return {x,84,end-x-3,26};
    }
    inline int Action(bool deal,int x,int y,unsigned mask=0)
    {
        if(Inside(CloseBox(deal),x,y)) return Close;
        if(Inside({0,0,Width(deal),36},x,y)) return Drag;
        if(deal) return Inside(ConfirmBox,x,y)?Confirm:None;
        for(int i=0;i<Tabs;++i)
            if(Inside(TabBox(i,mask),x,y)) return TabFirst+i;
        return None;
    }
    struct Balance { const char* label; long long amount; };
    inline Balance Net(long long buy,long long sell)
    {
        return buy>sell?Balance{"You pay",buy-sell}:sell>buy?Balance{"You receive",sell-buy}:Balance{"Net total",0};
    }
}
