#pragma once
#include <string>
#include <vector>

namespace LunaRmlBag
{
    constexpr int IconSize=40, TileW=46, TileH=56, PitchX=50, PitchY=60, MaxCols=7, MaxRows=6;
    constexpr int Slots=MaxCols*MaxRows;
    enum Action{None,Drag,Close,Search,Clear,Up,Down,Track,Thumb,ItemBase=100};
    struct Box{int x,y,w,h;};
    inline int Clamp(int x,int a,int b){if(b<a)b=a;return x<a?a:x>b?b:x;}
    inline bool Inside(Box b,int x,int y){return x>=b.x&&x<b.x+b.w&&y>=b.y&&y<b.y+b.h;}
    inline int RowsFor(int n,int cols){return n>0?1+(n-1)/cols:0;}
    inline bool Fits(int sw,int sh){return sw>=246&&sh>=260;}
    struct Layout
    {
        int cols=7,rows=5,w=390,h=460;
        Layout()=default;
        Layout(int sw,int sh,int count)
        {
            cols=Clamp((sw-24-40)/PitchX,4,MaxCols);
            w=cols*PitchX+40;
            const int desired=Clamp(RowsFor(count,cols),2,MaxRows);
            rows=Clamp(desired,1,Clamp((sh-24-144)/PitchY,1,MaxRows));
            h=144+rows*PitchY;
        }
        Box Caption()const{return {12,8,w-51,42};}
        Box CloseBox()const{return {w-34,9,23,23};}
        Box SearchBox()const{return {12,59,w-51,29};}
        Box ClearBox()const{return {w-36,59,24,29};}
        Box Grid()const{return {11,102,w-22,rows*PitchY+4};}
        Box Tile(int i)const{return {17+(i%cols)*PitchX,106+(i/cols)*PitchY,TileW,TileH};}
        Box Icon(int i)const{auto b=Tile(i);return {b.x+3,b.y+3,IconSize,IconSize};}
        Box Quantity(int i)const{auto b=Tile(i);return {b.x+2,b.y+43,b.w-4,12};}
        Box UpBox()const{return {w-24,106,12,16};}
        Box DownBox()const{return {w-24,106+rows*PitchY-18,12,16};}
        Box TrackBox()const{auto a=UpBox(),b=DownBox();return {a.x,a.y+a.h+3,a.w,b.y-a.y-a.h-6};}
        Box ThumbBox(int first,int max)const
        {
            auto t=TrackBox();if(max<=0)return t;
            const int height=Clamp(int(1LL*t.h*rows/(1LL*rows+max)),14,t.h);
            return {t.x,t.y+int(1LL*(t.h-height)*Clamp(first,0,max)/max),t.w,height};
        }
        int DragRow(int first,int max,int y,int grab)const
        {
            const auto t=TrackBox(),b=ThumbBox(first,max);const int travel=t.h-b.h;
            if(max<=0||travel<=0)return 0;
            return int((1LL*Clamp(y-t.y-grab,0,travel)*max+travel/2)/travel);
        }
        int Capacity()const{return cols*rows;}
    };
    struct Reward{int type,no,quantity;std::string name;std::wstring search;};
    template<class Valid,class Name,class Fold>
    inline std::vector<Reward> ReadRewards(const int* row,int count,Valid valid,Name name,Fold fold)
    {
        std::vector<Reward> result;
        if(!row||count<2)return result;
        for(int i=2;i+1<count;i+=2)
        {
            const int code=row[i],type=code/1000,no=code%1000;
            if(code<=0||row[i+1]<=0||type<=0||no<=0||!valid(type,no))continue;
            const char* text=name(type,no);
            Reward r={type,no,row[i+1],text?text:"",{}};
            r.search=fold(r.name);result.push_back(r);
        }
        return result;
    }
    struct State
    {
        Layout layout;std::string query;std::vector<int> matches;
        int first=0,wheel=0,hover=None,pressed=None,dx=0,dy=0,grab=0;
        int oldW=0,oldH=0,sw=0,sh=0;
        bool active=false,placed=false;
        int Max()const{return Clamp(RowsFor(int(matches.size()),layout.cols)-layout.rows,0,2147483647);}
        void Scroll(int row){first=Clamp(row,0,Max());hover=None;}
        void ResetInput(){pressed=hover=None;wheel=0;}
        void Filter(const std::vector<Reward>& list,const std::string& raw,const std::wstring& folded)
        {
            query=raw;matches.clear();
            for(size_t i=0;i<list.size();++i)
                if(folded.empty()||list[i].search.find(folded)!=std::wstring::npos)matches.push_back(int(i));
            first=0;ResetInput();
        }
        int Index(int slot)const
        {
            if(slot<0||slot>=layout.Capacity())return -1;
            const size_t i=size_t(first)*layout.cols+slot;
            return i<matches.size()?matches[i]:-1;
        }
        int Hit(int x,int y)const
        {
            const auto& l=layout;
            if(Inside(l.CloseBox(),x,y))return Close;
            if(Inside(l.SearchBox(),x,y))return Search;
            if(Inside(l.ClearBox(),x,y))return Clear;
            if(y>=0&&y<54&&x>=0&&x<l.w)return Drag;
            if(Max()>0)
            {
                if(Inside(l.UpBox(),x,y))return Up;
                if(Inside(l.DownBox(),x,y))return Down;
                if(Inside(l.ThumbBox(first,Max()),x,y))return Thumb;
                if(Inside(l.TrackBox(),x,y))return Track;
            }
            for(int i=0;i<l.Capacity();++i)
                if(Index(i)>=0&&Inside(l.Tile(i),x,y))return ItemBase+i;
            return None;
        }
    };
}
