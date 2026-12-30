#pragma once
namespace LunaRmlRefine
{
    constexpr int Width=360, MaxGrade=9, Materials=3, Icon=40;
    constexpr int MaterialTop=239, MaterialPitch=44;
    struct Point { int x,y; };
    struct Box { int x,y,w,h; };
    inline int Clamp(int x,int lo,int hi) { if(hi<lo) hi=lo; return x<lo?lo:x>hi?hi:x; }
    inline bool Inside(Box b,int x,int y) { return x>=b.x&&x<b.x+b.w&&y>=b.y&&y<b.y+b.h; }
    inline int Rows(unsigned mask)
    {
        for(int i=Materials-1;i>=0;--i) if(mask&(1u<<i)) return i+1;
        return 1;
    }
    inline int FooterY(int rows) { return MaterialTop+MaterialPitch*Clamp(rows,1,Materials)+2; }
    inline int Height(int rows) { return FooterY(rows)+99; }
    inline bool Fits(int sw,int sh) { return sw>=Width&&sh>=Height(Materials); }
    constexpr Point TargetPoint{16,49};
    inline Point MaterialPoint(int i) { return {16,MaterialTop+MaterialPitch*i}; }
    inline Box MaterialBox(int i) { return {12,MaterialTop-2+MaterialPitch*i,336,43}; }
    inline Box GradeBox(int i) { return {12+37*i,101,34,22}; }
    constexpr Box CloseBox{324,8,24,24};
    inline Box BeginBox(int rows) { return {221,FooterY(rows)+60,127,30}; }
    inline Box BarBox(int rows) { return {12,FooterY(rows)+20,336,12}; }
    enum Hit { None,Drag,Close,Begin };
    inline int Action(int x,int y,int rows)
    {
        if(Inside(CloseBox,x,y)) return Close;
        if(Inside({0,0,Width,36},x,y)) return Drag;
        if(Inside(BeginBox(rows),x,y)) return Begin;
        return None;
    }
    inline int NextGrade(int grade) { return Clamp(grade+1,0,MaxGrade); }
    inline int ProgressPercent(int value,int limit)
    {
        return limit>0?Clamp(int(100LL*Clamp(value,0,limit)/limit),0,100):0;
    }
    inline int WithGrade(int base,int grade,int bonus,bool addGradeZero=false)
    { return base+(grade>0||addGradeZero?bonus:0); }
}
