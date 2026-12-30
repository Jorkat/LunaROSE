#pragma once
#include <string>
#include <vector>

namespace LunaRmlNpc
{
    // Geometry is shared by drawing, hit-testing and scroll dragging.
    constexpr int Width=500, Header=76, Bottom=12, MinView=62, MaxHeight=460;
    struct Box { int x,y,w,h; };
    constexpr Box CloseBox{464,9,24,24}, Caption{0,0,460,Header-4};
    inline int Clamp(int n,int lo,int hi) { if(hi<lo) hi=lo;return n<lo?lo:n>hi?hi:n; }
    inline bool Inside(Box b,int x,int y)
    { return x>=b.x&&y>=b.y&&x<b.x+b.w&&y<b.y+b.h; }
    inline bool Fits(int sw,int sh) { return sw>=Width+8&&sh>=Header+Bottom+MinView+12; }
    inline int ViewHeight(int content,int sh)
    { return Clamp(content,MinView,Clamp(sh-24,Header+Bottom+MinView,MaxHeight)-Header-Bottom); }
    inline Box ViewBox(int visible) { return {12,Header,456,visible}; }
    inline Box UpBox() { return {472,Header,16,17}; }
    inline Box DownBox(int visible) { return {472,Header+visible-17,16,17}; }
    inline Box TrackBox(int visible) { return {472,Header+20,16,visible-40}; }
    inline Box ThumbBox(int visible,int scroll,int maximum)
    {
        const Box t=TrackBox(visible);
        if(maximum<=0) return t;
        const int h=Clamp(int((long long)t.h*visible/(maximum+visible)),14,t.h);
        return {t.x,t.y+int((long long)(t.h-h)*Clamp(scroll,0,maximum)/maximum),t.w,h};
    }
    inline int DragValue(int visible,int maximum,int scroll,int y,int grab)
    {
        const Box track=TrackBox(visible),thumb=ThumbBox(visible,scroll,maximum);
        const int travel=track.h-thumb.h;
        if(travel<=0||maximum<=0) return 0;
        return int(((long long)Clamp(y-track.y-grab,0,travel)*maximum+travel/2)/travel);
    }
    enum Hit { None,Drag,Close,Up,Down,Track,Thumb,ChoiceFirst=100 };
    struct Name { std::string role,person; };
    inline std::string Trim(const std::string& s)
    {
        const size_t a=s.find_first_not_of(" \t\r\n");
        if(a==std::string::npos) return {};
        return s.substr(a,s.find_last_not_of(" \t\r\n")-a+1);
    }
    inline Name SplitName(const std::string& full)
    {
        const std::string s=Trim(full);
        const size_t end=s.find(']');
        if(!s.empty()&&s[0]=='['&&end!=std::string::npos&&end>1)
        {
            const std::string person=Trim(s.substr(end+1));
            if(!person.empty()) return {s.substr(0,end+1),person};
        }
        // Unprefixed names, including a literal bracket-only name, are not lost.
        return {"",s};
    }
    struct Choice { std::string text; int eventID; void (*callback)(int); };
    inline bool Activate(const std::vector<Choice>& choices,int pressed,int released)
    {
        if(pressed!=released||pressed<ChoiceFirst) return false;
        const size_t i=static_cast<size_t>(released-ChoiceFirst);
        if(i>=choices.size()||!choices[i].callback) return false;
        // The script may synchronously close/reopen the dialog and delete the
        // old vector. Copy its callback and event ID before calling out.
        const auto callback=choices[i].callback;
        const int eventID=choices[i].eventID;
        callback(eventID);
        return true;
    }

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
