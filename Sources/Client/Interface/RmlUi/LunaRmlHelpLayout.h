#pragma once
#include "LunaRmlHelpCatalog.h"

namespace LunaRmlHelp
{
    struct Box{int x,y,w,h;};
    enum Side{Topics,Article};
    enum Hit{None,Drag,Close,Minimize,Search,Clear,LeftUp,LeftDown,LeftTrack,LeftThumb,RightUp,RightDown,RightTrack,RightThumb,TopicBase=100};
    inline int Clamp(int x,int a,int b){if(b<a)b=a;return x<a?a:x>b?b:x;}
    inline bool Inside(Box b,int x,int y){return x>=b.x&&x<b.x+b.w&&y>=b.y&&y<b.y+b.h;}
    inline bool Fits(int sw,int sh){return sw>=540&&sh>=280;}
    struct Layout
    {
        int w=780,h=510,left=236;
        Layout()=default;
        Layout(int sw,int sh):w(Clamp(sw-24,516,820)),h(Clamp(sh-24,256,550)),left(Clamp(w*31/100,174,252)){}
        Box CloseBox()const{return {w-36,8,24,24};}
        Box MinBox()const{return {w-66,8,24,24};}
        Box SearchBox()const{return {12,47,left-30,30};}
        Box ClearBox()const{return {left-14,47,26,30};}
        Box LeftPanel()const{return {12,85,left,h-97};}
        Box RightPanel()const{return {left+20,47,w-left-32,h-59};}
        Box Pane(Side s)const{return s==Topics?LeftPanel():RightPanel();}
        Box View(Side s)const
        {
            const auto p=Pane(s);return {p.x+6,p.y+6,p.w-30,p.h-12};
        }
        Box Up(Side s)const{const auto p=Pane(s);return {p.x+p.w-20,p.y+6,14,17};}
        Box Down(Side s)const{const auto p=Pane(s);return {p.x+p.w-20,p.y+p.h-23,14,17};}
        Box Track(Side s)const{const auto p=Pane(s);return {p.x+p.w-20,p.y+26,14,p.h-52};}
        Box Thumb(Side s,int scroll,int max)const
        {
            const auto t=Track(s);
            if(max<=0)return t;
            const int view=View(s).h;
            const int n=Clamp(int(1LL*t.h*view/(1LL*max+view)),14,t.h);
            return {t.x,t.y+int(1LL*(t.h-n)*Clamp(scroll,0,max)/max),t.w,n};
        }
        int DragValue(Side s,int scroll,int max,int y,int grab)const
        {
            const auto t=Track(s),b=Thumb(s,scroll,max);
            const auto travel=t.h-b.h;
            if(max<=0||travel<=0)return 0;
            return int((1LL*Clamp(y-t.y-grab,0,travel)*max+travel/2)/travel);
        }
    };
    struct State
    {
        Layout layout;std::string query,folded;
        std::vector<int> rows;
        int selected=-1,scroll[2]={},maxScroll[2]={},wheel[2]={};
        bool active=false,dirtyList=true,dirtyArticle=true,placed=false;
        int oldW=0,oldH=0,oldX=0,oldY=0,lastX=0,lastY=0;
        int sw=0,sh=0,pressed=None,hover=None,dx=0,dy=0,grab=0;
        void ResetInput(){pressed=hover=None;}
        void Refilter(const Catalog& c,const std::string& raw,const std::string& f,bool reset=true)
        {
            query=raw;folded=f;rows=Visible(c,folded);
            bool found=false;for(int id:rows)if(id==selected){found=true;break;}
            if(!found){selected=FirstArticle(c,rows);scroll[Article]=0;dirtyArticle=true;}
            if(reset)scroll[Topics]=0;
            dirtyList=true;ResetInput();
        }
        void Select(Catalog& c,int id)
        {
            if(id<0||id>=(int)c.nodes.size())return;
            if(selected!=id){selected=id;scroll[Article]=0;dirtyArticle=true;}
            if(c.nodes[id].children&&folded.empty())
            {c.nodes[id].expanded=!c.nodes[id].expanded;Refilter(c,query,folded,false);}
            else dirtyList=true;
        }
    };
}
