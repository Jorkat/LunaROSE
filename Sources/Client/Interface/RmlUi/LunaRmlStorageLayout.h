#pragma once
namespace LunaRmlStorage
{
    constexpr int Width=368,Height=419,MoneyWidth=300,MoneyHeight=174;
    constexpr int Pages=8,Slots=40,Icon=40,Pitch=43,HoverDelay=1000;
    struct Point { int x,y; };
    struct Box { int x,y,w,h; };
    inline int Clamp(int x,int lo,int hi) { if(hi<lo) hi=lo; return x<lo?lo:x>hi?hi:x; }
    inline bool Inside(Box b,int x,int y) { return x>=b.x&&x<b.x+b.w&&y>=b.y&&y<b.y+b.h; }
    inline bool Fits(bool money,int sw,int sh) { return sw>=(money?MoneyWidth:Width)&&sh>=(money?MoneyHeight:Height); }
    inline Point SlotPoint(int i) { return {13+Pitch*(i%8),118+Pitch*(i/8)}; }
    inline int Index(bool premium,int page,int slot)
    {
        if(slot<0||slot>=Slots||(!premium&&(page<0||page>=Pages))) return -1;
        return (premium?Pages:page)*Slots+slot;
    }
    constexpr Box CloseBox{332,8,24,24},AccountBox{12,46,104,28},DonateBox{120,46,104,28};
    constexpr Box PrevBox{12,82,32,28},NextBox{318,82,38,28};
    constexpr Box DepositBox{12,376,171,31},WithdrawBox{187,376,169,31};
    inline Box PageBox(int i) { return {46+34*i,82,32,28}; }
    constexpr Box AmountFrame{12,83,276,36},EditBox{20,91,260,20},
        CancelBox{12,133,136,29},MoneyOKBox{152,133,136,29};
    enum Hit { None,Drag,Close,Account,Donate,Prev,Next,Deposit,Withdraw,PageFirst=20 };
    inline int Action(int x,int y,bool premium)
    {
        if(Inside(CloseBox,x,y)) return Close;
        if(Inside({0,0,Width,36},x,y)) return Drag;
        if(Inside(AccountBox,x,y)) return Account;
        if(Inside(DonateBox,x,y)) return Donate;
        if(!premium)
        {
            if(Inside(PrevBox,x,y)) return Prev;
            if(Inside(NextBox,x,y)) return Next;
            for(int i=0;i<Pages;++i) if(Inside(PageBox(i),x,y)) return PageFirst+i;
        }
        if(Inside(DepositBox,x,y)) return Deposit;
        if(Inside(WithdrawBox,x,y)) return Withdraw;
        return None;
    }
    inline bool Enabled(int action,bool premium,int page)
    {
        if(action==Prev) return !premium&&page>0;
        if(action==Next) return !premium&&page<Pages-1;
        if(action>=PageFirst&&action<PageFirst+Pages) return !premium;
        return true;
    }
}
