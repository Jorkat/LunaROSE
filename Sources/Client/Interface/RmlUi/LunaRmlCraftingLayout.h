#pragma once
#include <string>
#include <algorithm>
namespace LunaRmlCrafting
{
    constexpr int Width=626, Height=460, Rows=7, CategoryRows=8, Pitch=44;
    struct Box{int x,y,w,h;};
    struct Point{int x,y;};
    inline int Clamp(int x,int lo,int hi){if(hi<lo)hi=lo;return x<lo?lo:x>hi?hi:x;}
    inline bool Inside(Box b,int x,int y){return x>=b.x&&x<b.x+b.w&&y>=b.y&&y<b.y+b.h;}
    inline bool Fits(int sw,int sh){return sw>=Width&&sh>=Height;}
    inline int LastOffset(int count,int rows){return count>rows?count-rows:0;}
    inline std::string Lower(std::string s){for(char& c:s)if(c>='A'&&c<='Z')c=char(c+32);return s;}
    constexpr Box CloseBox{592,7,24,24},SearchBox{12,44,298,29},ClearBox{284,48,22,21},
        CategoryBox{12,79,213,28},SortBox{231,79,79,28},
        ListBox{12,115,298,308},UpBox{12,430,45,22},DownBox{265,430,45,22},
        BeginBox{325,421,288,30},MinusBox{387,376,27,25},PlusBox{484,376,27,25},MaxBox{515,376,98,25},CatUp{15,338,139,25},CatDown{159,338,147,25};
    constexpr Point TargetPoint{330,51};
    inline Point MaterialPoint(int i){return {330,164+45*i};}
    inline Box RecipeBox(int i){return {12,115+Pitch*i,298,43};}
    inline Point RecipeIcon(int i){return {15,116+Pitch*i};}
    inline Box CategoryRow(int i){return {15,111+28*i,291,27};}
    enum Hit {None,Drag,Close,Search,Clear,Category,Sort,Up,Down,Begin,CatPrev,CatNext,Minus,Plus,Max,RecipeBase=100,CatBase=200};
    inline int Action(int x,int y,bool popup,int recipeCount,int categoryCount)
    {
        if(Inside(CloseBox,x,y))return Close;
        if(Inside({0,0,Width,36},x,y))return Drag;
        if(Inside(ClearBox,x,y))return Clear;
        if(Inside(SearchBox,x,y))return Search;
        if(Inside(CategoryBox,x,y))return Category;
        if(popup){
            for(int i=0;i<Clamp(categoryCount,0,CategoryRows);++i)if(Inside(CategoryRow(i),x,y))return CatBase+i;
            if(Inside(CatUp,x,y))return CatPrev;
            if(Inside(CatDown,x,y))return CatNext;
            return None;
        }
        if(Inside(SortBox,x,y))return Sort;
        if(Inside(UpBox,x,y))return Up;
        if(Inside(DownBox,x,y))return Down;
        if(Inside(BeginBox,x,y))return Begin;
        if(Inside(MinusBox,x,y))return Minus;
        if(Inside(PlusBox,x,y))return Plus;
        if(Inside(MaxBox,x,y))return Max;
        for(int i=0;i<Clamp(recipeCount,0,Rows);++i)if(Inside(RecipeBox(i),x,y))return RecipeBase+i;
        return None;
    }
}
