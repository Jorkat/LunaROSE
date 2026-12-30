#pragma once
#include "LunaRmlMonsterLayout.h"
#include "LunaRmlMonsterIds.h"
#include "LunaRmlMonsterFallback.h"
#include "LunaRmlSkill.h"

namespace LunaRmlMonster {
using LunaRmlSkill::View;
using LunaRmlSkill::Px;
using LunaRmlSkill::Text;
using LunaRmlSkill::Escape;
using LunaRmlSkill::Show;
using LunaRmlSkill::Id;
inline const char* ContextName() { return "lunarose_monster_database"; }
inline bool HasFile(const char* path) {
    auto* f=Rml::GetFileInterface();
    if(!f) return false;
    const auto handle=f->Open(path);
    if(!handle) return false;
    f->Close(handle);
    return true;
}
inline bool Bind(const View& v) {
    if(!v.document) return false;
    int count=0; const char* const* ids=RequiredIds(count);
    for(int i=0;i<count;++i) if(!v.Get(ids[i])) return false;
    return true;
}
inline bool Ensure(int w,int h,View& v) {
    if(!Fits(w,h)||!LunaRmlDx9::IsReady()) return false;
    v.context=Rml::GetContext(ContextName());
    if(!v.context) v.context=Rml::CreateContext(ContextName(),Rml::Vector2i(w,h));
    if(!v.context) return false;
    v.document=v.context->GetDocument(0);
    if(LunaRmlMonster::Bind(v)) return true;
    static DWORD failedAt=0; static bool failed=false;
    if(failed&&GetTickCount()-failedAt<1500) return false;
    if(v.document) {
        v.context->UnloadDocument(v.document);v.document=nullptr;v.context->Update();
    }
    const char* path="3DDATA/UI/RML/monster_database.rml";
    const bool theme=HasFile("3DDATA/UI/RCSS/theme.rcss");
    if(theme&&HasFile(path)&&HasFile("3DDATA/UI/RCSS/monster_database.rcss")) {
        v.document=v.context->LoadDocument(path);
        if(LunaRmlMonster::Bind(v)) {v.document->Show();failed=false;return true;}
    }
    if(v.document) {
        v.context->UnloadDocument(v.document);v.document=nullptr;v.context->Update();
    }
    std::string doc=FallbackDocument();
    if(!theme) {
        const std::string link="<link type=\"text/rcss\" href=\"../RCSS/theme.rcss\" />";
        const size_t at=doc.find(link);
        if(at!=std::string::npos) doc.erase(at,link.size());
    }
    v.document=v.context->LoadDocumentFromMemory(doc,path);
    if(LunaRmlMonster::Bind(v)) {
        v.document->Show();failed=false;
        OutputDebugStringA("[LunaROSE Monster DB] Using embedded layout.\n");
        return true;
    }
    if(v.document) {
        v.context->UnloadDocument(v.document);v.document=nullptr;v.context->Update();
    }
    failed=true;failedAt=GetTickCount();
    OutputDebugStringA("[LunaROSE Monster DB] Could not load RML; using legacy monster database.\n");
    return false;
}
inline void Style(Rml::Element* e,int action,int hover,int pressed,bool selected,bool enabled=true) {
    e->SetClass("is-active",selected);
    e->SetClass("is-hover",enabled&&action==hover);
    e->SetClass("is-pressed",enabled&&action==pressed);
    e->SetClass("is-disabled",!enabled);
}
inline void Place(Rml::Element* e,Box b,int border=0)
{
    Px(e,"left",b.x);Px(e,"top",b.y);Px(e,"width",b.w-2*border);Px(e,"height",b.h-2*border);
}
inline void Scroll(const View& v,const char* prefix,Box track,int position,int maximum,int visible,int trackAction,int hover,int pressed)
{
    const std::string key(prefix);
    auto* thumb=v.Get(key+"_thumb");
    Place(thumb,Thumb(track,position,maximum,visible),1);
    thumb->SetClass("is-hover",maximum>0&&(hover==trackAction||pressed==trackAction));
    Show(thumb,maximum>0);
}
}
