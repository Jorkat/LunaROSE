#pragma once
#include "LunaRmlSystemMenuLayout.h"
#include "LunaRmlSystemMenuFallback.h"
#include "LunaRmlSkill.h"
namespace LunaRmlSystemMenu
{
    using LunaRmlSkill::View;
    using LunaRmlSkill::Px;
    inline bool HasFile(const char* path)
    {
        Rml::FileInterface* file=Rml::GetFileInterface();
        if(!file) return false;
        const Rml::FileHandle handle=file->Open(path);
        if(!handle) return false;
        file->Close(handle);
        return true;
    }
    inline bool Bound(const View& v)
    {
        if(!v.document||!v.Get("panel")||!v.Get("caption")) return false;
        for(const auto& b:Buttons) if(!v.Get(b.id)) return false;
        return true;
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
    inline bool Ensure(int w,int h,View& v)
    {
        if(!Fits(w,h)||!LunaRmlDx9::IsReady()) return false;
        const char* key="lunarose_system_menu";
        v.context=Rml::GetContext(key);
        if(!v.context) v.context=Rml::CreateContext(key,Rml::Vector2i(w,h));
        if(!v.context) return false;
        v.document=v.context->GetDocument(0);
        if(Bound(v)) return true;
        static DWORD failedAt=0;
        static bool failed=false;
        if(failed&&GetTickCount()-failedAt<1500) return false;
        Reset(v);
        const char* path="3DDATA/UI/RML/system_menu.rml";
        const bool theme=HasFile("3DDATA/UI/RCSS/theme.rcss");
        if(theme&&HasFile(path)&&HasFile("3DDATA/UI/RCSS/system_menu.rcss"))
        {
            v.document=v.context->LoadDocument(path);
            if(Bound(v))
            {
                v.document->Show();
                failed=false;
                return true;
            }
        }
        Reset(v);
        std::string markup=FallbackDocument();
        if(!theme)
        {
            const std::string link="<link type=\"text/rcss\" href=\"../RCSS/theme.rcss\" />";
            const size_t at=markup.find(link);
            if(at!=std::string::npos) markup.erase(at,link.size());
        }
        v.document=v.context->LoadDocumentFromMemory(markup,path);
        if(Bound(v))
        {
            v.document->Show();
            failed=false;
            OutputDebugStringA("[LunaROSE System] Loaded embedded system menu.\n");
            return true;
        }
        Reset(v);
        failed=true;
        failedAt=GetTickCount();
        OutputDebugStringA("[LunaROSE System] Rml unavailable; using legacy system dialog.\n");
        return false;
    }
    inline void Style(const View& v,int x,int y,Action hover,Action pressed)
    {
        Px(v.Get("panel"),"left",x);Px(v.Get("panel"),"top",y);
        for(const auto& b:Buttons)
        {
            Rml::Element* e=v.Get(b.id);
            Px(e,"left",b.box.x-1);Px(e,"top",b.box.y-1);
            Px(e,"width",b.box.w-2);Px(e,"height",b.box.h-2);
            Px(e,"line-height",b.box.h-2);
            e->SetClass("is-hover",hover==b.action&&pressed!=b.action);
            e->SetClass("is-pressed",hover==b.action&&pressed==b.action);
        }
    }
}
