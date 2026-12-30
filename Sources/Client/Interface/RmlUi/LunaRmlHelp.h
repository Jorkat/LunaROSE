#pragma once
#include "LunaRmlHelpLayout.h"
#include "LunaRmlHelpFallback.h"
#include "LunaRmlSkill.h"
#include <cmath>

namespace LunaRmlHelp
{
    using LunaRmlSkill::View;
    using LunaRmlSkill::Px;
    using LunaRmlSkill::Text;
    using LunaRmlSkill::Show;

    inline std::wstring Wide(const std::string& str,UINT cp)
    {
        if(str.empty())return {};
        const int n=MultiByteToWideChar(cp,0,str.data(),static_cast<int>(str.size()),nullptr,0);
        if(n<=0)return {};
        std::wstring result(n,L'\0');
        if(MultiByteToWideChar(cp,0,str.data(),static_cast<int>(str.size()),&result[0],n)!=n)return {};
        return result;
    }
    inline std::string Utf8(const std::wstring& str)
    {
        if(str.empty())return {};
        const int n=WideCharToMultiByte(CP_UTF8,0,str.data(),static_cast<int>(str.size()),nullptr,0,nullptr,nullptr);
        if(n<=0)return {};
        std::string result(n,'\0');
        if(WideCharToMultiByte(CP_UTF8,0,str.data(),static_cast<int>(str.size()),&result[0],n,nullptr,nullptr)!=n)return {};
        return result;
    }
    inline std::string Fold(const std::string& utf8)
    {
        auto wide=Wide(utf8,CP_UTF8);
        if(wide.empty())return AsciiFold(utf8);
        CharLowerBuffW(&wide[0],static_cast<DWORD>(wide.size()));
        return Utf8(wide);
    }
    inline std::string FromLegacy(const std::string& str)
    {
        const UINT cp=CTControlMgr::GetInstance()->GetCodePage();
        return Utf8(Wide(str,cp?cp:GetACP()));
    }
    inline std::string NormalizeQuery(const std::string& raw)
    {
        const auto text=FromLegacy(raw);
        const auto a=text.find_first_not_of(" \t\r\n");
        return a==std::string::npos?std::string():Fold(text.substr(a,text.find_last_not_of(" \t\r\n")-a+1));
    }
    inline void Index(Catalog& c)
    {for(auto& t:c.nodes)t.search=Fold(t.title+"\n"+t.body);}
    inline bool Bind(const View& v)
    {
        if(!v.document)return false;
        for(const char* id:{"panel","caption","source","minimize","close","divider","search","placeholder","clear","topic_panel","article_panel",
            "left_view","right_view","topics","article","left_up","left_track","left_thumb","left_down","right_up","right_track","right_thumb","right_down"})
            if(!v.Get(id))return false;
        return true;
    }
    inline bool Current(View& v)
    {
        v.context=nullptr;v.document=nullptr;
        if(!LunaRmlDx9::IsReady())return false;
        v.context=Rml::GetContext("lunarose_help");
        if(!v.context)return false;
        v.document=v.context->GetDocument(0);return LunaRmlHelp::Bind(v);
    }
    inline bool HasFile(const char* path)
    {
        auto* f=Rml::GetFileInterface();if(!f)return false;
        const auto h=f->Open(path);if(!h)return false;f->Close(h);return true;
    }
    inline void Reset(View& v)
    {if(v.document){v.context->UnloadDocument(v.document);v.document=nullptr;v.context->Update();}}
    inline bool Ensure(int sw,int sh,View& v)
    {
        if(!Fits(sw,sh)||!LunaRmlDx9::IsReady())return false;
        if(Current(v))return true;
        if(!v.context)v.context=Rml::CreateContext("lunarose_help",Rml::Vector2i(sw,sh));
        if(!v.context)return false;
        static bool failed=false;static DWORD failTime=0;
        if(failed&&GetTickCount()-failTime<1500)return false;
        Reset(v);
        const char* path="3DDATA/UI/RML/help.rml";
        const bool theme=HasFile("3DDATA/UI/RCSS/theme.rcss");
        if(theme&&HasFile(path)&&HasFile("3DDATA/UI/RCSS/help.rcss"))
        {
            v.document=v.context->LoadDocument(path);
            if(LunaRmlHelp::Bind(v)){v.document->Show();failed=false;return true;}
        }
        Reset(v);auto markup=FallbackDocument();
        if(!theme)
        {
            const std::string link="<link type=\"text/rcss\" href=\"../RCSS/theme.rcss\" />";
            const size_t pos=markup.find(link);if(pos!=std::string::npos)markup.erase(pos,link.size());
        }
        v.document=v.context->LoadDocumentFromMemory(markup,path);
        if(LunaRmlHelp::Bind(v)){v.document->Show();failed=false;return true;}
        Reset(v);failed=true;failTime=GetTickCount();return false;
    }
    inline const char* ViewId(Side s){return s==Topics?"left_view":"right_view";}
    inline std::string RowId(int id){return "topic_"+std::to_string(id);}
    inline std::string ScrollId(Side side,const char* suffix){return std::string(side==Topics?"left_":"right_")+suffix;}
    inline void Place(Rml::Element* e,Box b,int border=0)
    {
        Px(e,"left",b.x-1);Px(e,"top",b.y-1);
        Px(e,"width",b.w-2*border);Px(e,"height",b.h-2*border);
    }
    inline void Button(Rml::Element* e,Box b,int action,const State& s,bool enabled=true)
    {
        Place(e,b,1);Px(e,"line-height",b.h-2);
        e->SetClass("hover",enabled&&s.hover==action);
        e->SetClass("pressed",enabled&&s.pressed==action&&s.hover==action);
        e->SetClass("disabled",!enabled);
    }
    inline void Position(const View& v,const State& s,POINT pos)
    {
        const auto& l=s.layout;
        auto* panel=v.Get("panel");
        Px(panel,"left",pos.x);Px(panel,"top",pos.y);Px(panel,"width",l.w-2);Px(panel,"height",l.h-2);
        Px(v.Get("divider"),"width",l.w-24);
        Place(v.Get("source"),{l.w-254,10,178,22});
        Place(v.Get("search"),l.SearchBox(),1);
        Place(v.Get("topic_panel"),l.LeftPanel(),1);
        Place(v.Get("article_panel"),l.RightPanel(),1);
        Place(v.Get("left_view"),l.View(Topics));
        Place(v.Get("right_view"),l.View(Article));
    }
    inline std::string TopicMarkup(const Catalog& c,const State& s)
    {
        std::string out;
        const int rootOffset=HiddenRoot(c)?1:0;
        for(int id:s.rows)
        {
            const auto& t=c.nodes[id];
            const int indent=Clamp(t.depth-rootOffset,0,4)*10+8;
            out+="<div id=\""+RowId(id)+"\" class=\"topic-row";
            if(t.children)out+=" category";
            if(id==s.selected)out+=" selected";
            out+="\" style=\"padding-left:"+std::to_string(indent)+"px;\">";
            out+="<span class=\"topic-marker\">";
            out+=t.children?(t.expanded||!s.folded.empty()?"-":"+"):"&#8226;";
            out+="</span> "+EscapeUtf8(t.title.empty()?"Untitled topic":t.title)+"</div>";
        }
        if(out.empty())out="<div class=\"empty\">"+std::string(s.folded.empty()?"No help topics available.":"No matching topics.")+"</div>";
        return out;
    }
    inline std::string ArticleMarkup(const Catalog& c,int selected)
    {
        if(selected<0||selected>=(int)c.nodes.size())
            return "<div class=\"article-pad\"><div class=\"article-title\">Help</div><div class=\"article-text\">Select a topic from the menu.</div></div>";
        const auto& t=c.nodes[selected];std::string html="<div class=\"article-pad\">";
        const auto path=Breadcrumb(c,selected);
        if(!path.empty())html+="<div class=\"article-path\">"+EscapeUtf8(path)+"</div>";
        html+="<div class=\"article-title\">"+EscapeUtf8(t.title.empty()?"Untitled topic":t.title)+"</div><div class=\"article-rule\"></div>";
        std::string body=t.body;
        if(body.find_first_not_of(" \t\r\n")==std::string::npos)
            body=t.children?"Select a topic in this section from the menu.":"No explanation is available for this topic.";
        html+="<div class=\"article-text\">"+EscapeUtf8(body,true)+"</div></div>";
        return html;
    }
    inline int MaxScroll(const View& v,Side side)
    {
        auto* e=v.Get(ViewId(side));
        const auto delta=e->GetScrollHeight()-e->GetClientHeight();
        return delta>0?static_cast<int>(std::ceil(delta)):0;
    }
    inline void Rebuild(const View& v,const Catalog& c,State& s,bool resized)
    {
        if(s.dirtyList||resized||!v.Get("topics")->GetAttribute("data-lr-text"))
        {
            Text(v.Get("topics"),TopicMarkup(c,s));s.dirtyList=false;
        }
        if(s.dirtyArticle||resized||!v.Get("article")->GetAttribute("data-lr-text"))
        {
            Text(v.Get("article"),ArticleMarkup(c,s.selected));s.dirtyArticle=false;
        }
        v.context->Update();
        for(Side side:{Topics,Article})
        {
            s.maxScroll[side]=MaxScroll(v,side);
            s.scroll[side]=Clamp(s.scroll[side],0,s.maxScroll[side]);
            v.Get(ViewId(side))->SetScrollTop(static_cast<float>(s.scroll[side]));
        }
        v.context->Update();
    }
    inline void Style(const View& v,const Catalog& c,const State& s,bool focused)
    {
        const auto& l=s.layout;
        Text(v.Get("source"),c.basicGuide?"Built-in guide":"");
        LunaRmlHelp::Show(v.Get("placeholder"),!focused&&s.query.empty());
        v.Get("search")->SetClass("focused",focused);
        Button(v.Get("close"),l.CloseBox(),Close,s);
        Button(v.Get("minimize"),l.MinBox(),Minimize,s);
        Button(v.Get("clear"),l.ClearBox(),Clear,s,!s.query.empty());
        for(Side side:{Topics,Article})
        {
            const int max=s.maxScroll[side];
            for(const char* name:{"up","down","track","thumb"})LunaRmlHelp::Show(v.Get(ScrollId(side,name)),max>0);
            if(max<=0)continue;
            Button(v.Get(ScrollId(side,"up")),l.Up(side),side==Topics?LeftUp:RightUp,s);
            Button(v.Get(ScrollId(side,"down")),l.Down(side),side==Topics?LeftDown:RightDown,s);
            Place(v.Get(ScrollId(side,"track")),l.Track(side),1);
            auto* t=v.Get(ScrollId(side,"thumb"));
            Place(t,l.Thumb(side,s.scroll[side],max),1);
            const int hit=side==Topics?LeftThumb:RightThumb;
            t->SetClass("hover",s.hover==hit);t->SetClass("pressed",s.pressed==hit);
        }
        for(int id:s.rows)if(auto* e=v.Get(RowId(id)))
        {
            const int hit=TopicBase+id;
            e->SetClass("hover",s.hover==hit);
            e->SetClass("pressed",s.pressed==hit&&s.hover==hit);
        }
    }
    inline int Action(const View& v,const State& s,POINT pos,POINT mouse)
    {
        const auto& l=s.layout;const int x=mouse.x-pos.x,y=mouse.y-pos.y;
        if(Inside(l.CloseBox(),x,y))return Close;
        if(Inside(l.MinBox(),x,y))return Minimize;
        if(Inside({0,0,l.w,38},x,y))return Drag;
        if(Inside(l.SearchBox(),x,y))return Search;
        if(Inside(l.ClearBox(),x,y))return Clear;
        for(Side side:{Topics,Article})if(s.maxScroll[side]>0)
        {
            if(Inside(l.Up(side),x,y))return side==Topics?LeftUp:RightUp;
            if(Inside(l.Down(side),x,y))return side==Topics?LeftDown:RightDown;
            if(Inside(l.Thumb(side,s.scroll[side],s.maxScroll[side]),x,y))return side==Topics?LeftThumb:RightThumb;
            if(Inside(l.Track(side),x,y))return side==Topics?LeftTrack:RightTrack;
        }
        if(!s.dirtyList&&Inside(l.View(Topics),x,y))for(int id:s.rows)
            if(auto* row=v.Get(RowId(id)))
            {
                const auto p=row->GetAbsoluteOffset(Rml::BoxArea::Border);
                if(mouse.x>=p.x&&mouse.x<p.x+row->GetOffsetWidth()&&mouse.y>=p.y&&mouse.y<p.y+row->GetOffsetHeight())
                    return TopicBase+id;
            }
        return None;
    }
}
