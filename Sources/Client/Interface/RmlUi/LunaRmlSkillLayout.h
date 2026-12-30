#pragma once

#include <cmath>

namespace LunaRmlSkill
{
    constexpr int Width = 344, Height = 462, Rows = 7, Pitch = 49;
    struct Box { int x,y,w,h; };
    constexpr Box Caption{0,0,304,36};
    constexpr Box CloseBox{310,7,24,24};
    constexpr Box TreeBox{210,423,124,29};
    constexpr Box ScrollTrack{320,92,14,300};
    constexpr Box ScrollUp{320,72,14,17};
    constexpr Box ScrollDown{320,395,14,17};

    enum Action
    {
        Nothing, Drag, Close, Tree, Up, Down, Track,
        TabFirst = 10, RowFirst = 20, IconFirst = 40, PlusFirst = 60
    };
    inline bool Inside(Box b, int x, int y)
    { return x >= b.x && y >= b.y && x < b.x+b.w && y < b.y+b.h; }
    inline Box Tab(int i) { return {10+i*109,42,106,26}; }
    inline Box Row(int i) { return {10,72+i*Pitch,304,46}; }
    inline Box Icon(int i) { const Box r=Row(i); return {r.x+4,r.y+3,40,40}; }
    inline Box Plus(int i) { const Box r=Row(i); return {r.x+r.w-29,r.y+9,24,28}; }
    inline int Clamp(int x,int a,int b) { return x<a?a:x>b?b:x; }
    inline int Last(int count) { return count>Rows ? count-Rows : 0; }
    inline int Visible(int count,int offset)
    { return Clamp(count-Clamp(offset,0,Last(count)),0,Rows); }
    inline Box Thumb(int count,int offset)
    {
        const int last=Last(count);
        if (!last) return ScrollTrack;
        const int h=Clamp(ScrollTrack.h*Rows/count,18,ScrollTrack.h);
        return {ScrollTrack.x,ScrollTrack.y+(ScrollTrack.h-h)*Clamp(offset,0,last)/last,ScrollTrack.w,h};
    }
    inline int ScrollAt(int count,int mouseY,int grab)
    {
        const int last=Last(count);
        if (!last) return 0;
        const int travel=ScrollTrack.h-Thumb(count,0).h;
        if (travel<=0) return 0;
        const int p=Clamp(mouseY-ScrollTrack.y-grab,0,travel);
        return (p*last+travel/2)/travel;
    }
    inline float CooldownRatio(float remaining,float total)
    {
        if (!std::isfinite(remaining) || remaining<=0.0f) return 0.0f;
        if (!std::isfinite(total) || total<=0.0f || remaining>=total) return 1.0f;
        return remaining/total;
    }
    inline int Hit(int x,int y,int visible,bool tree)
    {
        if (Inside(CloseBox,x,y)) return Close;
        if (Inside(Caption,x,y)) return Drag;
        for (int i=0;i<3;++i) if (Inside(Tab(i),x,y)) return TabFirst+i;
        if (tree && Inside(TreeBox,x,y)) return Tree;
        if (Inside(ScrollUp,x,y)) return Up;
        if (Inside(ScrollDown,x,y)) return Down;
        if (Inside(ScrollTrack,x,y)) return Track;
        for (int i=0;i<visible;++i)
        {
            if (Inside(Icon(i),x,y)) return IconFirst+i;
            if (Inside(Plus(i),x,y)) return PlusFirst+i;
            if (Inside(Row(i),x,y)) return RowFirst+i;
        }
        return Nothing;
    }
    // A skill drag must reach the destination dialog on mouse release.
    // Only the window-header and scrollbar own an outside capture.
    inline bool ConsumesMouse(bool inside,int pressed)
    { return inside || pressed==Drag || pressed==Track; }
    inline bool Fits(int w,int h) { return w>=Width && h>=Height; }
}
