#pragma once
namespace LunaRmlSeparation
{
    constexpr int Width=380, Height=448, Outputs=4, Icon=40;
    constexpr unsigned HoldMs=850;
    struct Point { int x,y; };
    struct Box { int x,y,w,h; };
    inline int Clamp(int x,int lo,int hi){if(hi<lo)hi=lo;return x<lo?lo:x>hi?hi:x;}
    inline bool Inside(Box b,int x,int y){return x>=b.x&&x<b.x+b.w&&y>=b.y&&y<b.y+b.h;}
    inline bool Fits(int sw,int sh){return sw>=Width&&sh>=Height;}
    constexpr Point TargetPoint{21,57};
    constexpr Box CloseBox{344,8,24,24},ClearBox{321,84,40,20},
        BeginBox{163,403,205,34},HoldTrack{163,398,205,3};
    inline Point OutputPoint(int i){return {17,141+48*i};}
    inline Box OutputBox(int i){return {12,138+48*i,356,46};}
    enum Hit {None,Drag,Close,Clear,Begin};
    inline int Action(int x,int y){if(Inside(CloseBox,x,y))return Close;if(Inside({0,0,Width,36},x,y))return Drag;if(Inside(ClearBox,x,y))return Clear;if(Inside(BeginBox,x,y))return Begin;return None;}
    inline int HoldPercent(unsigned elapsed){return elapsed>=HoldMs?100:int(100u*elapsed/HoldMs);}
}
