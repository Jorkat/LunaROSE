#pragma once
#include "LunaRmlOptionsLayout.h"
#include "LunaRmlOptionsIds.h"
#include "LunaRmlOptionsFallback.h"
#include "LunaRmlSkill.h"

namespace LunaRmlOptions {
using LunaRmlSkill::View;
using LunaRmlSkill::Px;
using LunaRmlSkill::Text;
using LunaRmlSkill::Escape;
using LunaRmlSkill::Show;
using LunaRmlSkill::Id;
inline const char* ContextName() { return "lunarose_game_options"; }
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
    if(LunaRmlOptions::Bind(v)) return true;
    static DWORD failedAt=0; static bool failed=false;
    if(failed&&GetTickCount()-failedAt<1500) return false;
    if(v.document) {
        v.context->UnloadDocument(v.document);v.document=nullptr;v.context->Update();
    }
    const char* path="3DDATA/UI/RML/game_options.rml";
    const bool theme=HasFile("3DDATA/UI/RCSS/theme.rcss");
    if(theme&&HasFile(path)&&HasFile("3DDATA/UI/RCSS/game_options.rcss")) {
        v.document=v.context->LoadDocument(path);
        if(LunaRmlOptions::Bind(v)) {v.document->Show();failed=false;return true;}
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
    if(LunaRmlOptions::Bind(v)) {
        v.document->Show();failed=false;
        OutputDebugStringA("[LunaROSE Options] Using embedded layout.\n");
        return true;
    }
    if(v.document) {
        v.context->UnloadDocument(v.document);v.document=nullptr;v.context->Update();
    }
    failed=true;failedAt=GetTickCount();
    OutputDebugStringA("[LunaROSE Options] Could not load RML; using legacy options.\n");
    return false;
}
inline void Style(Rml::Element* e,int action,int hover,int pressed,bool selected,bool enabled=true) {
    e->SetClass("is-active",selected);
    e->SetClass("is-hover",enabled&&action==hover);
    e->SetClass("is-pressed",enabled&&action==pressed);
    e->SetClass("is-disabled",!enabled);
}
inline void Slider(const View& v,const char* key,int value,int maxValue,const Rml::String& label) {
    std::string base(key);
    value=Clamp(value,0,maxValue);
    const int width=maxValue?422*value/maxValue:0;
    Px(v.Get(base+"_fill"),"width",width);
    Px(v.Get(base+"_knob"),"left",180+width);
    Text(v.Get(base+"_value"),label);
}
}
