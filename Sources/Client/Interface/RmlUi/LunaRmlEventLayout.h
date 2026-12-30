#pragma once
#include <string>
#include <vector>

namespace LunaRmlEvent
{
    enum Kind { Selection, Conversation };
    enum Hit { None, Drag, Close, Up, Down, Track, Thumb, ChoiceFirst=100 };
    struct Box { int x,y,w,h; };
    constexpr int Bottom=12, MinView=62, MaxWindow=530, MinHeader=46;
    inline int Clamp(int x,int a,int b){if(b<a)b=a;return x<a?a:x>b?b:x;}
    inline bool Inside(Box b,int x,int y){return x>=b.x&&x<b.x+b.w&&y>=b.y&&y<b.y+b.h;}
    inline bool Fits(int sw,int sh){return sw>=310&&sh>=174;}
    inline int Width(int sw){return Clamp(sw-24,286,520);}
    inline int WindowLimit(int sh){return Clamp(sh-20,MinHeader+Bottom+MinView,MaxWindow);}
    inline int HeaderLimit(int sh){return Clamp(WindowLimit(sh)-Bottom-MinView,MinHeader,118);}
    inline int Header(int titleHeight){return Clamp(titleHeight+24,MinHeader,118);}
    inline int ViewHeight(int content,int header,int sh)
    {return Clamp(content,MinView,WindowLimit(sh)-header-Bottom);}
    inline Box CloseBox(int w){return {w-36,9,24,24};}
    inline Box ViewBox(int w,int header,int visible){return {12,header,w-44,visible};}
    inline Box UpBox(int w,int header){return {w-28,header,16,17};}
    inline Box DownBox(int w,int header,int visible){return {w-28,header+visible-17,16,17};}
    inline Box TrackBox(int w,int header,int visible){return {w-28,header+20,16,visible-40};}
    inline Box ThumbBox(int w,int header,int visible,int scroll,int max)
    {
        const auto track=TrackBox(w,header,visible);
        if(max<=0)return track;
        const int h=Clamp(int(1LL*track.h*visible/(1LL*max+visible)),14,track.h);
        return {track.x,track.y+int(1LL*(track.h-h)*Clamp(scroll,0,max)/max),track.w,h};
    }
    inline int DragValue(int w,int header,int visible,int scroll,int max,int y,int grab)
    {
        const auto track=TrackBox(w,header,visible),thumb=ThumbBox(w,header,visible,scroll,max);
        const int travel=track.h-thumb.h;
        if(travel<=0||max<=0)return 0;
        return int((1LL*Clamp(y-track.y-grab,0,travel)*max+travel/2)/travel);
    }
    struct Choice { std::string text;int id;void (*callback)(int); };
    struct State
    {
        std::string title,script;
        std::vector<Choice> choices;
        bool active=false,dirty=true,placed=false,resetScroll=true;
        int oldW=0,oldH=0,oldX=0,oldY=0,lastX=0,lastY=0;
        int sw=0,sh=0,w=0,header=MinHeader,visible=MinView;
        int scroll=0,maxScroll=0,wheel=0,grab=0,dx=0,dy=0,hover=None,pressed=None;
        void Changed(){dirty=true;pressed=hover=None;}
        void NewPage(const char* newTitle,const char* newScript)
        {
            title=newTitle?newTitle:"";script=newScript?newScript:"";choices.clear();
            resetScroll=true;wheel=0;Changed();
        }
        void Add(const char* text,int id,void (*callback)(int))
        {if(text){choices.push_back({text,id,callback});Changed();}}
        void Clear(){NewPage(nullptr,nullptr);placed=false;}
        bool Activate(int down,int up) const
        {
            if(down!=up||down<ChoiceFirst||dirty)return false;
            const size_t i=static_cast<size_t>(down-ChoiceFirst);
            if(i>=choices.size()||!choices[i].callback)return false;
            const auto cb=choices[i].callback;const int id=choices[i].id;
            // Callback can clear or replace this dialog synchronously.
            cb(id);return true;
        }
    };
    // Input has already been converted from client code page and escaped.
    // Interpret only known legacy formatting tokens, never arbitrary markup.
    inline std::string FormatEscaped(const std::string& text)
    {
        // Lighten legacy dark colours for legibility on the navy panel.
        static const char* colors[]={
            "#d7e2ee","#f38e87","#91d19c","#94b9ff","#e1cc7d",
            "#d2a4e8","#8ed8de","#a5b2c4","#c0c0c0","#c0dcc0",
            "#c0c0dc","#a6caf0","#ff8c82","#87ef98","#8faaff",
            "#ffff70","#70ffff","#fffbf0","#ffffff"
        };
        bool bold=false,span=false;
        int color=-1;
        std::string out;
        auto restyle=[&]()
        {
            if(span) out+="</span>";
            span=bold||color>=0;
            if(span)
            {
                out+="<span style=\"";
                if(bold) out+="font-weight:bold;";
                if(color>=0) {out+="color:";out+=colors[color];out+=";";}
                out+="\">";
            }
        };
        for(size_t i=0;i<text.size();++i)
        {
            if(text[i]=='{' )
            {
                const size_t end=text.find('}',i+1);
                if(end!=std::string::npos&&end-i<=24)
                {
                    std::string tag;
                    for(size_t j=i+1;j<end;++j)
                    {
                        char c=text[j];if(c==' '||c=='\t') continue;
                        if(c>='a'&&c<='z') c=static_cast<char>(c-'a'+'A');
                        tag+=c;
                    }
                    bool consumed=true;
                    if(tag=="BR") out+="<br />";
                    else if(tag=="B") {bold=true;restyle();}
                    else if(tag=="/B") {bold=false;restyle();}
                    else if(tag=="/FC") {color=-1;restyle();}
                    else if(tag.size()>3&&tag.compare(0,3,"FC=")==0)
                    {
                        int n=0;
                        for(size_t j=3;j<tag.size();++j)
                        {
                            if(tag[j]<'0'||tag[j]>'9'||n>19) {n=-1;break;}
                            n=n*10+tag[j]-'0';
                        }
                        color=n>=0&&n<19?n:-1;restyle();
                    }
                    else consumed=false;
                    if(consumed) {i=end;continue;}
                }
            }
            if(text[i]=='\r'||text[i]=='\n')
            {
                if(text[i]=='\r'&&i+1<text.size()&&text[i+1]=='\n') ++i;
                out+="<br />";
            }
            else out+=text[i];
        }
        if(span) out+="</span>";
        return out;
    }
}
