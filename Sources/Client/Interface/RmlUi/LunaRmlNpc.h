#pragma once
#include "LunaRmlNpcLayout.h"
#include "LunaRmlNpcFallback.h"
#include "LunaRmlSkill.h"
#include <cmath>

namespace LunaRmlNpc
{
    using LunaRmlSkill::View;
    using LunaRmlSkill::Px;
    using LunaRmlSkill::Text;
    using LunaRmlSkill::Escape;
    using LunaRmlSkill::Show;

    inline const char* ContextName() { return "lunarose_npc_dialog"; }
    inline bool Bind(const View& v)
    {
        if(!v.document) return false;
        for(const char* id:{"panel","role","name","close","divider","viewport","content","up","track","thumb","down"})
            if(!v.Get(id)) return false;
        return true;
    }
    inline bool Current(View& v)
    {
        v.context=nullptr;v.document=nullptr;
        if(!LunaRmlDx9::IsReady()) return false;
        v.context=Rml::GetContext(ContextName());
        if(!v.context) return false;
        v.document=v.context->GetDocument(0);
        return LunaRmlNpc::Bind(v);
    }
    inline bool HasFile(const char* path)
    {
        Rml::FileInterface* file=Rml::GetFileInterface();
        if(!file) return false;
        const auto handle=file->Open(path);
        if(!handle) return false;
        file->Close(handle);return true;
    }
    inline void Reset(View& v)
    {
        if(v.document)
        {
            v.context->UnloadDocument(v.document);
            v.document=nullptr;
            v.context->Update();
        }
    }
    inline bool Ensure(int sw,int sh,View& v)
    {
        if(!Fits(sw,sh)||!LunaRmlDx9::IsReady()) return false;
        if(Current(v)) return true;
        if(!v.context) v.context=Rml::CreateContext(ContextName(),Rml::Vector2i(sw,sh));
        if(!v.context) return false;
        static bool failed=false;static DWORD failedAt=0;
        if(failed&&GetTickCount()-failedAt<1500) return false;
        Reset(v);
        const char* path="3DDATA/UI/RML/npc_dialog.rml";
        const bool theme=HasFile("3DDATA/UI/RCSS/theme.rcss");
        if(theme&&HasFile(path)&&HasFile("3DDATA/UI/RCSS/npc_dialog.rcss"))
        {
            v.document=v.context->LoadDocument(path);
            if(LunaRmlNpc::Bind(v)) {v.document->Show();failed=false;return true;}
        }
        Reset(v);
        std::string markup=FallbackDocument();
        if(!theme)
        {
            const std::string link="<link type=\"text/rcss\" href=\"../RCSS/theme.rcss\" />";
            const size_t i=markup.find(link);
            if(i!=std::string::npos) markup.erase(i,link.size());
        }
        v.document=v.context->LoadDocumentFromMemory(markup,path);
        if(LunaRmlNpc::Bind(v))
        {
            v.document->Show();failed=false;
            OutputDebugStringA("[LunaROSE NPC] Loaded embedded NPC dialog.\n");
            return true;
        }
        Reset(v);failed=true;failedAt=GetTickCount();
        OutputDebugStringA("[LunaROSE NPC] Rml unavailable; using legacy NPC dialog.\n");
        return false;
    }

    inline std::string RowId(size_t i) { return "choice_"+std::to_string(i); }
    inline void SetContent(const View& v,const std::string& fullName,const std::string& script,
        const std::vector<Choice>& choices)
    {
        Name name=SplitName(fullName);
        if(name.person.empty()) name.person="NPC";
        Text(v.Get("role"),Escape(name.role.c_str()));
        LunaRmlNpc::Show(v.Get("role"),!name.role.empty());
        Text(v.Get("name"),Escape(name.person.c_str()));
        v.Get("name")->SetClass("no-role",name.role.empty());
        std::string html="<div class=\"npc-speech\">"+FormatEscaped(Escape(script.c_str()))+"</div>";
        for(size_t i=0;i<choices.size();++i)
        {
            html+="<div id=\""+RowId(i)+"\" class=\"npc-choice";
            if(!choices[i].callback) html+=" is-disabled";
            html+="\"><span class=\"npc-number\">"+std::to_string(i+1)+".</span> "+
                FormatEscaped(Escape(choices[i].text.c_str()))+"</div>";
        }
        Text(v.Get("content"),html);
    }
    inline void Place(Rml::Element* e,Box b,int border=0)
    {
        Px(e,"left",b.x-1);Px(e,"top",b.y-1);
        Px(e,"width",b.w-2*border);Px(e,"height",b.h-2*border);
    }
    inline void Button(Rml::Element* e,Box b,int action,int hover,int pressed)
    {
        Place(e,b,1);Px(e,"line-height",b.h-2);
        e->SetClass("is-hover",hover==action);
        e->SetClass("is-pressed",pressed==action&&hover==action);
    }

    inline void Position(const View& v,int x,int y,int visible)
    {
        Px(v.Get("panel"),"left",x);Px(v.Get("panel"),"top",y);
        Px(v.Get("panel"),"height",Header+visible+Bottom-2);
        Place(v.Get("viewport"),ViewBox(visible));
    }
    // Before measuring, use a small viewport of the final width. The content
    // block has auto height and is allowed to grow even when clipped.
    inline int Measure(const View& v,int sw,int sh)
    {
        if(v.context->GetDimensions()!=Rml::Vector2i(sw,sh))
            v.context->SetDimensions(Rml::Vector2i(sw,sh));
        Place(v.Get("viewport"),ViewBox(MinView));
        v.context->Update();
        const int content=static_cast<int>(std::ceil(v.Get("content")->GetOffsetHeight()));
        return ViewHeight(content,sh);
    }
    inline int MaxScroll(const View& v)
    {
        const float delta=v.Get("viewport")->GetScrollHeight()-v.Get("viewport")->GetClientHeight();
        return delta>0?static_cast<int>(std::ceil(delta)):0;
    }
    inline void Style(const View& v,int visible,int scroll,int maximum,int hover,int pressed,
        const std::vector<Choice>& choices)
    {
        Button(v.Get("close"),CloseBox,Close,hover,pressed);
        v.Get("viewport")->SetScrollTop(static_cast<float>(Clamp(scroll,0,maximum)));
        for(const char* id:{"up","down","track","thumb"})
            LunaRmlNpc::Show(v.Get(id),maximum>0);
        if(maximum>0)
        {
            Button(v.Get("up"),UpBox(),Up,hover,pressed);
            Button(v.Get("down"),DownBox(visible),Down,hover,pressed);
            Place(v.Get("track"),TrackBox(visible),1);
            Place(v.Get("thumb"),ThumbBox(visible,scroll,maximum),1);
            v.Get("thumb")->SetClass("is-hover",hover==Thumb);
            v.Get("thumb")->SetClass("is-pressed",pressed==Thumb);
        }
        for(size_t i=0;i<choices.size();++i)
            if(auto* row=v.Get(RowId(i)))
            {
                const int action=ChoiceFirst+static_cast<int>(i);
                row->SetClass("is-hover",choices[i].callback&&hover==action);
                row->SetClass("is-pressed",choices[i].callback&&pressed==action&&hover==action);
            }
    }
    inline int Action(const View& v,int x,int y,int visible,int scroll,int maximum,
        int left,int top,const std::vector<Choice>& choices)
    {
        if(Inside(CloseBox,x,y)) return Close;
        if(Inside(Caption,x,y)) return Drag;
        if(maximum>0)
        {
            if(Inside(UpBox(),x,y)) return Up;
            if(Inside(DownBox(visible),x,y)) return Down;
            if(Inside(ThumbBox(visible,scroll,maximum),x,y)) return Thumb;
            if(Inside(TrackBox(visible),x,y)) return Track;
        }
        // Hit-test only the clipped portion of each actual, wrapped row.
        if(Inside(ViewBox(visible),x,y))
        {
            for(size_t i=0;i<choices.size();++i)
            {
                if(!choices[i].callback) continue;
                if(auto* row=v.Get(RowId(i)))
                {
                    const auto p=row->GetAbsoluteOffset(Rml::BoxArea::Border);
                    const int screenX=x+left,screenY=y+top;
                    if(screenX>=p.x&&screenX<p.x+row->GetOffsetWidth()&&
                       screenY>=p.y&&screenY<p.y+row->GetOffsetHeight())
                        return ChoiceFirst+static_cast<int>(i);
                }
            }
        }
        return None;
    }
}
