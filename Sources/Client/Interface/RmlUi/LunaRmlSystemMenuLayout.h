#pragma once
namespace LunaRmlSystemMenu
{
    constexpr int Width=290, Height=280;
    struct Box { int x,y,w,h; };
    enum Action { None, Drag, Close, ReturnToGame, Options, CharacterSelect, LogOut, ExitGame };
    struct ButtonDef { Action action; const char* id; Box box; };
    constexpr Box Caption{0,0,254,36};
    constexpr ButtonDef Buttons[]={
        {Close,"close",{254,7,24,24}},
        {ReturnToGame,"return",{12,46,266,38}},
        {Options,"options",{12,92,266,34}},
        {CharacterSelect,"characters",{12,147,266,34}},
        {LogOut,"logout",{12,187,266,34}},
        {ExitGame,"exit",{12,227,266,34}}
    };
    inline bool Inside(Box b,int x,int y)
    { return x>=b.x&&y>=b.y&&x<b.x+b.w&&y<b.y+b.h; }
    inline Action Hit(int x,int y)
    {
        for(const auto& button:Buttons) if(Inside(button.box,x,y)) return button.action;
        return Inside(Caption,x,y)?Drag:None;
    }
    inline bool Fits(int w,int h) { return w>=Width&&h>=Height; }
    inline int Clamp(int n,int maximum) { return n<0?0:n>maximum?(maximum>0?maximum:0):n; }
}
