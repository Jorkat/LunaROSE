#pragma once

#include "LunaRmlSkillLayout.h"
#include "LunaRmlDx9.h"
#include <RmlUi/Core.h>
#include <string>
#include "TControlMgr.h"

namespace LunaRmlSkill
{
    struct View
    {
        Rml::Context* context=nullptr;
        Rml::ElementDocument* document=nullptr;
        Rml::Element* Get(const Rml::String& id) const { return document->GetElementById(id); }
    };
    inline Rml::String Id(const char* prefix,int row) { return Rml::String(prefix)+std::to_string(row); }
    inline bool Bind(const View& view)
    {
        if (!view.document) return false;
        const char* ids[]={"panel","close","basic","active","passive","tree","sp","empty","scroll_up","scroll_down","scroll_track","scroll_thumb"};
        for (const char* id:ids) if (!view.Get(id)) return false;
        for (int i=0;i<Rows;++i)
            for (const char* prefix:{"row_","icon_","name_","meta_","plus_","cool_"})
                if (!view.Get(Id(prefix,i))) return false;
        return true;
    }
    inline bool Ensure(int sw,int sh,View& view)
    {
        if (!Fits(sw,sh)||!LunaRmlDx9::IsReady()) return false;
        const char* key="lunarose_skill";
        view.context=Rml::GetContext(key);
        if (!view.context)
        {
            view.context=Rml::CreateContext(key,Rml::Vector2i(sw,sh));
            if (!view.context) return false;
            view.document=view.context->LoadDocument("3DDATA/UI/RML/skill.rml");
            if (!Bind(view))
            {
                OutputDebugStringA("[LunaROSE RmlUi] Skill unavailable; using legacy UI.\n");
                return false;
            }
            view.document->Show();
            return true;
        }
        view.document=view.context->GetDocument(0);
        return Bind(view);
    }
    inline void Px(Rml::Element* e,const char* property,int n)
    { e->SetProperty(property,std::to_string(n)+"px"); }
    inline void Place(Rml::Element* e,Box b,int border=0)
    {
        Px(e,"left",b.x-1); Px(e,"top",b.y-1);
        Px(e,"width",b.w-2*border); Px(e,"height",b.h-2*border);
    }
    inline void Show(Rml::Element* e,bool show) { e->SetProperty("display",show?"block":"none"); }
    inline void Button(Rml::Element* e,Box b,int action,int hover,int pressed,bool selected=false,bool enabled=true)
    {
        Place(e,b,1); Px(e,"line-height",b.h-2);
        e->SetClass("is-active",selected);
        e->SetClass("is-hover",enabled&&hover==action);
        e->SetClass("is-pressed",enabled&&pressed==action);
        e->SetClass("is-disabled",!enabled);
    }
    inline Rml::String Escape(const char* legacy)
    {
        if (!legacy||!*legacy) return {};
        const UINT configured=CTControlMgr::GetInstance()->GetCodePage();
        const UINT cp=configured?configured:GetACP();
        const int chars=MultiByteToWideChar(cp,0,legacy,-1,nullptr,0);
        if (chars<=1) return {};
        std::wstring wide(static_cast<size_t>(chars),L'\0');
        if (MultiByteToWideChar(cp,0,legacy,-1,&wide[0],chars)!=chars) return {};
        const int bytes=WideCharToMultiByte(CP_UTF8,0,wide.data(),chars-1,nullptr,0,nullptr,nullptr);
        if (bytes<=0) return {};
        Rml::String utf8(static_cast<size_t>(bytes),'\0');
        if (WideCharToMultiByte(CP_UTF8,0,wide.data(),chars-1,&utf8[0],bytes,nullptr,nullptr)!=bytes) return {};
        Rml::String out;
        for (char c:utf8)
            switch(c)
            {
            case '&': out+="&amp;"; break;
            case '<': out+="&lt;"; break;
            case '>': out+="&gt;"; break;
            case '"': out+="&quot;"; break;
            case '\'': out+="&#39;"; break;
            default: out+=c; break;
            }
        return out;
    }
    inline void Text(Rml::Element* e,const Rml::String& escaped)
    {
        if (!e->GetAttribute("data-lr-text") || e->GetAttribute<Rml::String>("data-lr-text","")!=escaped)
        {
            e->SetInnerRML(escaped);
            e->SetAttribute("data-lr-text",escaped);
        }
    }
}
