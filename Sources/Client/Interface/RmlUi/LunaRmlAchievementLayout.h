#pragma once
#include <string>
namespace LunaRmlAchievement
{
    constexpr int Width=790,Height=536,Rows=7,Categories=7;
    constexpr int ToastWidth=420,ToastHeight=94,ToastDuration=10000;
    enum Filter { All,Unlocked,Locked };
    enum Hit { None,Drag,Close,Search,ClearSearch,ScrollUp,ScrollDown,ScrollDrag,CategoryFirst=20,FilterFirst=40,RowFirst=60 };
    struct Box {int x,y,w,h;};
    constexpr Box Caption{0,0,752,36},CloseBox{756,7,24,24},
        SearchBox{190,75,346,26},ClearBox{513,78,20,20},
        ListPanel{190,138,346,386},ListUp{517,142,16,19},
        ListTrack{517,163,16,338},ListDown{517,503,16,19},
        DetailDesc{558,168,208,125},DetailIcon{558,58,60,60};
    inline Box Category(int i){return {13,131+i*54,163,49};}
    inline Box FilterBox(int i){return {190+i*116,105,114,28};}
    inline Box Row(int i){return {193,142+i*54,321,51};}
    inline Box RowIcon(int i){auto b=Row(i);return {b.x+6,b.y+6,39,39};}
    inline int Clamp(int x,int a,int b){return x<a?a:x>b?b:x;}
    inline bool Inside(Box b,int x,int y){return x>=b.x&&x<b.x+b.w&&y>=b.y&&y<b.y+b.h;}
    inline int Last(int count){return count>Rows?count-Rows:0;}
    inline int Fill(int value,int total,int pixels)
    {return total>0&&pixels>0?int((long long)Clamp(value,0,total)*pixels/total):0;}
    inline int ToastFill(unsigned elapsed,int pixels)
    {return elapsed>=ToastDuration?0:Fill(ToastDuration-int(elapsed),ToastDuration,pixels);}
    inline Box Thumb(int current,int maximum)
    {
        if(maximum<=0)return ListTrack;
        int h=Clamp(int((long long)ListTrack.h*Rows/(maximum+Rows)),18,ListTrack.h);
        return {ListTrack.x,ListTrack.y+int((long long)(ListTrack.h-h)*Clamp(current,0,maximum)/maximum),ListTrack.w,h};
    }
    inline int DragValue(int y,int grab,int maximum)
    {
        Box b=Thumb(0,maximum);int travel=ListTrack.h-b.h;
        if(maximum<=0||travel<=0)return 0;
        return int(((long long)Clamp(y-ListTrack.y-grab,0,travel)*maximum+travel/2)/travel);
    }
    inline int Action(int x,int y)
    {
        if(Inside(CloseBox,x,y))return Close;
        if(Inside(Caption,x,y))return Drag;
        if(Inside(ClearBox,x,y))return ClearSearch;
        if(Inside(SearchBox,x,y))return Search;
        for(int i=0;i<Categories;++i)if(Inside(Category(i),x,y))return CategoryFirst+i;
        for(int i=0;i<3;++i)if(Inside(FilterBox(i),x,y))return FilterFirst+i;
        if(Inside(ListUp,x,y))return ScrollUp;
        if(Inside(ListDown,x,y))return ScrollDown;
        if(Inside(ListTrack,x,y))return ScrollDrag;
        for(int i=0;i<Rows;++i)if(Inside(Row(i),x,y))return RowFirst+i;
        return None;
    }
    inline const char* CategoryName(int i)
    {
        static const char* names[]={"All achievements","General","Clan","Events","Monsters","Quests","Transportation"};
        return i>=0&&i<Categories?names[i]:"Other";
    }
    inline bool MatchesStatus(int filter,bool unlocked)
    {return filter==All||(filter==Unlocked&&unlocked)||(filter==Locked&&!unlocked);}
}
