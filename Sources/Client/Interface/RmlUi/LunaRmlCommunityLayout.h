#pragma once
namespace LunaRmlCommunity
{
    constexpr int Width=354,Height=440,Rows=8,Pitch=39;
    struct Box { int x,y,w,h; };
    constexpr Box Caption{0,0,316,37},CloseBox{320,7,24,24},
        ListArea{12,80,330,311},ListBackground{12,80,308,311},
        ScrollUpBox{325,80,17,18},ScrollDownBox{325,373,17,18},
        ScrollTrack{325,101,17,269};
    inline Box Tab(int i) { return {12+i*111,43,108,29}; } // 0=Friend,1=Chat,2=Mail
    inline Box Row(int i) { return {12,80+i*Pitch,308,37}; }
    inline Box Primary(int tab) { return tab==0?Box{12,400,112,29}:tab==1?Box{12,400,163,29}:Box{12,400,330,29}; }
    inline Box Secondary(int tab) { return tab==0?Box{129,400,96,29}:Box{180,400,162,29}; }
    constexpr Box Tertiary{230,400,112,29};
    inline int Clamp(int x,int lo,int hi) { return x<lo?lo:x>hi?hi:x; }
    inline bool Inside(Box b,int x,int y) { return x>=b.x&&x<b.x+b.w&&y>=b.y&&y<b.y+b.h; }
    inline int Last(int count) { return count>Rows?count-Rows:0; }
    inline bool Fits(int w,int h) { return w>=Width&&h>=Height; }
    inline Box Thumb(int value,int maximum)
    {
        const Box track=ScrollTrack;
        if(maximum<=0) return track;
        const int h=Clamp(int((long long)track.h*Rows/(maximum+Rows)),18,track.h);
        return {track.x,track.y+int((long long)(track.h-h)*Clamp(value,0,maximum)/maximum),track.w,h};
    }
    inline int DragValue(Box thumb,int y,int grab,int maximum)
    {
        const int travel=ScrollTrack.h-thumb.h;
        if(maximum<=0||travel<=0) return 0;
        return int(((long long)Clamp(y-ScrollTrack.y-grab,0,travel)*maximum+travel/2)/travel);
    }
    enum Hit { None,Drag,Close,PrimaryAction,SecondaryAction,TertiaryAction,ScrollUp,ScrollDown,ScrollBar,TabFirst=12,RowFirst=20 };
    inline int Action(int tab,int x,int y)
    {
        if(Inside(CloseBox,x,y)) return Close;
        if(Inside(Caption,x,y)) return Drag;
        for(int i=0;i<3;++i) if(Inside(Tab(i),x,y)) return TabFirst+i;
        if(Inside(Primary(tab),x,y)) return PrimaryAction;
        if(tab!=2&&Inside(Secondary(tab),x,y)) return SecondaryAction;
        if(tab==0&&Inside(Tertiary,x,y)) return TertiaryAction;
        if(Inside(ScrollUpBox,x,y)) return ScrollUp;
        if(Inside(ScrollDownBox,x,y)) return ScrollDown;
        if(Inside(ScrollTrack,x,y)) return ScrollBar;
        for(int i=0;i<Rows;++i) if(Inside(Row(i),x,y)) return RowFirst+i;
        return None;
    }
}
