#pragma once
#include <string>
namespace LunaRmlMonster
{
    constexpr int Width=630,Height=440,ListRows=11,DropCols=8,DropRows=4,DropSlots=DropCols*DropRows;
    struct Box {int x,y,w,h;};
    constexpr Box Caption{0,0,590,36},CloseBox{594,7,24,24},
        Search{11,48,207,32},SearchEdit{19,54,164,22},ClearBox{190,52,24,24},
        ListArea{11,106,207,298},ListUp{203,108,15,16},ListDown{203,386,15,16},ListTrack{203,126,15,258},
        DropArea{232,228,385,180},DropUp{600,231,15,16},DropDown{600,389,15,16},DropTrack{600,249,15,138};
    inline Box Row(int i){return {12,107+27*i,188,26};}
    inline Box Item(int i){return {236+i%DropCols*44,231+i/DropCols*44,42,42};}
    inline bool Inside(Box b,int x,int y){return x>=b.x&&x<b.x+b.w&&y>=b.y&&y<b.y+b.h;}
    inline int Clamp(int x,int a,int b){return x<a?a:x>b?b:x;}
    inline bool Fits(int w,int h){return w>=Width&&h>=Height;}
    inline int ListLast(int count){return count>ListRows?count-ListRows:0;}
    inline int DropLast(int count){const int rows=(count+DropCols-1)/DropCols;return rows>DropRows?rows-DropRows:0;}
    inline int DropIndex(int rowOffset,int slot){return rowOffset*DropCols+slot;}
    // query and name are already case-folded in the client's code page.
    inline bool Matches(const std::string& query,const std::string& name,int id)
    {
        if(query.empty())return true;
        const std::string number=std::to_string(id);
        return name.find(query)!=std::string::npos||query==number||query=="#"+number;
    }
    inline Box Thumb(Box track,int pos,int max,int visible)
    {
        if(max<=0) return track;
        const int h=Clamp(int((long long)track.h*visible/(max+visible)),18,track.h);
        return {track.x,track.y+int((long long)(track.h-h)*Clamp(pos,0,max)/max),track.w,h};
    }
    inline int DragValue(Box track,Box thumb,int y,int grab,int max)
    {
        const int range=track.h-thumb.h;
        return range>0&&max>0?int(((long long)Clamp(y-track.y-grab,0,range)*max+range/2)/range):0;
    }
    enum Actions {None,Drag,Close,SearchInput,ClearSearch,ListPrev,ListNext,ListScroll,DropPrev,DropNext,DropScroll,RowFirst=20,ItemFirst=50};
    inline int Hit(int x,int y)
    {
        if(Inside(CloseBox,x,y))return Close;
        if(Inside(Caption,x,y))return Drag;
        if(Inside(ClearBox,x,y))return ClearSearch;
        if(Inside(Search,x,y))return SearchInput;
        if(Inside(ListUp,x,y))return ListPrev;
        if(Inside(ListDown,x,y))return ListNext;
        if(Inside(ListTrack,x,y))return ListScroll;
        if(Inside(DropUp,x,y))return DropPrev;
        if(Inside(DropDown,x,y))return DropNext;
        if(Inside(DropTrack,x,y))return DropScroll;
        for(int i=0;i<ListRows;++i)if(Inside(Row(i),x,y))return RowFirst+i;
        for(int i=0;i<DropSlots;++i)if(Inside(Item(i),x,y))return ItemFirst+i;
        return None;
    }
}
