#pragma once
#include <string>

namespace LunaRmlCreateClan
{
    constexpr int Width=540, Height=448, Cols=7, Rows=3, PerPage=Cols*Rows;
    constexpr int RequiredLevel=30, RequiredZulie=1000000;
    enum Layer { Symbol=0, Background=1 };
    enum Action { None, Drag, Close, Name, Slogan, Randomize, Cancel, Confirm,
        SymbolPrev, SymbolNext, BackPrev, BackNext, SymbolFirst=100, BackFirst=200 };
    struct Box { int x,y,w,h; };
    constexpr Box CloseBox{504,8,24,24}, NameBox{12,64,348,30},
        SloganBox{12,118,348,65}, PreviewCard{376,47,152,136},
        PreviewBox{416,72,72,72}, RandomBox{389,151,126,25},
        CancelBox{302,408,104,28}, ConfirmBox{414,408,114,28};
    constexpr int Tile=32, Pitch=36, GridY=224;

    inline int Clamp(int n,int a,int b){if(b<a)b=a;return n<a?a:n>b?b:n;}
    inline bool Fits(int sw,int sh){return sw>=Width&&sh>=Height;}
    inline bool Inside(Box b,int x,int y)
    {return x>=b.x&&x<b.x+b.w&&y>=b.y&&y<b.y+b.h;}
    inline int GridX(int layer){return layer==Symbol?12:276;}
    inline Box GridBox(int layer){return {GridX(layer),GridY,248,104};}
    inline Box TileBox(int layer,int i)
    {return {GridX(layer)+(i%Cols)*Pitch,GridY+(i/Cols)*Pitch,Tile,Tile};}
    inline Box PrevBox(int layer){return {GridX(layer),343,52,25};}
    inline Box NextBox(int layer){return {GridX(layer)+196,343,52,25};}
    inline Box PageBox(int layer){return {GridX(layer)+56,343,136,25};}
    inline int PageCount(int n){return n>0?1+(n-1)/PerPage:1;}
    inline int PageFor(int n,int id){return Clamp((id>0?id-1:0)/PerPage,0,PageCount(n)-1);}
    inline bool Valid(int count,int id){return id>0&&id<=count;}
    inline int IdAt(int count,int page,int cell)
    {
        if(cell<0||cell>=PerPage||page<0||page>=PageCount(count))return 0;
        const int id=page*PerPage+cell+1;
        return Valid(count,id)?id:0;
    }
    inline std::string PageText(int count,int page)
    {
        if(count<=0)return "0 / 0";
        page=Clamp(page,0,PageCount(count)-1);
        return std::to_string(page*PerPage+1)+" - "+
            std::to_string(Clamp((page+1)*PerPage,0,count))+" / "+std::to_string(count);
    }
    struct EditGeometry
    {bool saved=false,multiline=false;int x=0,y=0,w=0,h=0;unsigned long color=0;};
    struct State
    {
        int count[2]={},page[2]={},wheel[2]={};
        bool active=false,over=false,firstOpen=true;
        int oldW=0,oldH=0,dx=0,dy=0,hover=None,pressed=None;
        EditGeometry edits[2];
        void ResetInput(){pressed=hover=None;over=false;wheel[0]=wheel[1]=0;}
        void SetCounts(int symbols,int backgrounds)
        {
            count[Symbol]=symbols>0?symbols:0;count[Background]=backgrounds>0?backgrounds:0;
            for(int i=0;i<2;++i)page[i]=Clamp(page[i],0,PageCount(count[i])-1);
        }
        void ShowSelections(int symbol,int back)
        {
            page[Symbol]=PageFor(count[Symbol],symbol);
            page[Background]=PageFor(count[Background],back);
        }
        bool Step(int layer,int delta)
        {
            const int next=Clamp(page[layer]+delta,0,PageCount(count[layer])-1);
            if(next==page[layer])return false;
            page[layer]=next;pressed=None;return true;
        }
        void Wheel(int layer,int delta)
        {
            wheel[layer]+=delta;
            const int steps=wheel[layer]/120;
            wheel[layer]%=120;
            if(steps)Step(layer,-steps);
        }
    };
    inline int GridLayer(int x,int y)
    {
        for(int layer=0;layer<2;++layer)
            if(Inside({GridX(layer),GridY,248,144},x,y))return layer;
        return -1;
    }
    inline int CellAction(int layer,int cell){return (layer==Symbol?SymbolFirst:BackFirst)+cell;}
    inline int ActionLayer(int action)
    {
        if(action>=SymbolFirst&&action<SymbolFirst+PerPage)return Symbol;
        if(action>=BackFirst&&action<BackFirst+PerPage)return Background;
        return -1;
    }
    inline int CellIndex(int action)
    {const int layer=ActionLayer(action);return layer<0?-1:action-(layer==Symbol?SymbolFirst:BackFirst);}
    inline int Hit(const State& s,int x,int y)
    {
        if(Inside(CloseBox,x,y))return Close;
        if(Inside({0,0,Width,39},x,y))return Drag;
        if(Inside(NameBox,x,y))return Name;
        if(Inside(SloganBox,x,y))return Slogan;
        if(Inside(RandomBox,x,y))return Randomize;
        if(Inside(CancelBox,x,y))return Cancel;
        if(Inside(ConfirmBox,x,y))return Confirm;
        for(int layer=0;layer<2;++layer)
        {
            if(Inside(PrevBox(layer),x,y))return layer==Symbol?SymbolPrev:BackPrev;
            if(Inside(NextBox(layer),x,y))return layer==Symbol?SymbolNext:BackNext;
            for(int cell=0;cell<PerPage;++cell)
                if(Inside(TileBox(layer,cell),x,y)&&IdAt(s.count[layer],s.page[layer],cell))
                    return CellAction(layer,cell);
        }
        return None;
    }
    inline bool Enabled(const State& s,int action)
    {
        if(action==Randomize||action==Confirm)return s.count[0]>0&&s.count[1]>0;
        if(action==SymbolPrev)return s.page[Symbol]>0;
        if(action==SymbolNext)return s.page[Symbol]+1<PageCount(s.count[Symbol]);
        if(action==BackPrev)return s.page[Background]>0;
        if(action==BackNext)return s.page[Background]+1<PageCount(s.count[Background]);
        const int layer=ActionLayer(action);
        return layer<0||IdAt(s.count[layer],s.page[layer],CellIndex(action))>0;
    }
    inline bool Select(const State& s,int action,int& symbol,int& back)
    {
        const int layer=ActionLayer(action);
        if(layer<0)return false;
        const int id=IdAt(s.count[layer],s.page[layer],CellIndex(action));
        if(!id)return false;
        if(layer==Symbol)symbol=id;else back=id;
        return true;
    }
}
