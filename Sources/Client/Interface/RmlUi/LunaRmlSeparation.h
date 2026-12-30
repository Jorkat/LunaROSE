#pragma once
#include "LunaRmlSeparationLayout.h"
#include "LunaRmlSeparationFallback.h"
#include "LunaRmlSkill.h"

namespace LunaRmlSeparation
{
    using LunaRmlSkill::View;
    using LunaRmlSkill::Px;
    using LunaRmlSkill::Text;
    using LunaRmlSkill::Escape;
    using LunaRmlSkill::Show;

    inline std::string Id(const char* prefix,int i) { return std::string(prefix)+std::to_string(i); }
    inline bool Bind(const View& v)
    {
        if(!v.document) return false;
        for(const char* id:{"panel","caption","close","divider","target_card","target_slot","target_name","target_detail","mode","clear","output_title","output_hint","empty","risk","footer_divider","status","cost_label","cost_value","hold_track","hold_fill","begin"})
            if(!v.Get(id)) return false;
        for(int i=0;i<Outputs;++i)
            for(const char* prefix:{"row_","name_","detail_","amount_","track_","fill_","slot_"}) if(!v.Get(Id(prefix,i))) return false;
        return true;
    }
    inline bool HasFile(const char* path)
    {
        auto* file=Rml::GetFileInterface();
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
        v.context=nullptr;v.document=nullptr;
        if(!Fits(sw,sh)||!LunaRmlDx9::IsReady()) return false;
        const char* key="lunarose_separation";
        const char* path="3DDATA/UI/RML/separation.rml";
        v.context=Rml::GetContext(key);
        if(!v.context) v.context=Rml::CreateContext(key,Rml::Vector2i(sw,sh));
        if(!v.context) return false;
        v.document=v.context->GetDocument(0);
        if(LunaRmlSeparation::Bind(v)) return true;
        static bool failed=false;static DWORD failedAt=0;
        if(failed&&GetTickCount()-failedAt<1500) return false;
        Reset(v);
        const bool theme=HasFile("3DDATA/UI/RCSS/theme.rcss");
        if(theme&&HasFile(path)&&HasFile("3DDATA/UI/RCSS/separation.rcss"))
        {
            v.document=v.context->LoadDocument(path);
            if(LunaRmlSeparation::Bind(v)) {v.document->Show();failed=false;return true;}
        }
        Reset(v);
        std::string markup=Fallback();
        if(!theme)
        {
            const std::string link="<link type=\"text/rcss\" href=\"../RCSS/theme.rcss\" />";
            const size_t i=markup.find(link);
            if(i!=std::string::npos) markup.erase(i,link.size());
        }
        v.document=v.context->LoadDocumentFromMemory(markup,path);
        if(LunaRmlSeparation::Bind(v))
        {
            v.document->Show();failed=false;
            OutputDebugStringA("[LunaROSE Separation] Loaded embedded separation UI.\n");
            return true;
        }
        Reset(v);failed=true;failedAt=GetTickCount();
        OutputDebugStringA("[LunaROSE Separation] Rml unavailable; using legacy separation UI.\n");
        return false;
    }
    inline void Place(Rml::Element* e,Box b,int border=0)
    {
        Px(e,"left",b.x-1);Px(e,"top",b.y-1);
        Px(e,"width",b.w-2*border);Px(e,"height",b.h-2*border);
    }
    inline void Button(Rml::Element* e,Box b,int action,int hover,int pressed,bool enabled)
    {
        Place(e,b,1);Px(e,"line-height",b.h-2);
        e->SetClass("is-hover",enabled&&hover==action);
        e->SetClass("is-pressed",enabled&&pressed==action&&hover==action);
        e->SetClass("is-disabled",!enabled);
    }
    inline void Slot(Rml::Element* e,int x,int y,bool filled,bool hover)
    {
        Place(e,{x-1,y-1,Icon+2,Icon+2},1);
        e->SetClass("is-filled",filled);
        e->SetClass("is-hover",hover);
    }
    inline void Row(const View& v,int index,bool visible,bool icon,const std::string& name,
        const std::string& detail,const std::string& amount,int chance=-1,bool warning=false,bool loss=false)
    {
        auto* row=v.Get(Id("row_",index));auto* slot=v.Get(Id("slot_",index));
        LunaRmlSeparation::Show(row,visible);LunaRmlSeparation::Show(slot,visible&&icon);
        if(!visible)return;
        Place(row,OutputBox(index),1);
        const auto p=OutputPoint(index);
        Slot(slot,p.x,p.y,icon,false);
        auto* nameElement=v.Get(Id("name_",index));
        auto* detailElement=v.Get(Id("detail_",index));
        Px(nameElement,"left",icon?52:11);Px(nameElement,"width",icon?211:252);
        Px(detailElement,"left",icon?52:11);Px(detailElement,"width",icon?212:253);
        Text(nameElement,name);
        Text(detailElement,detail);
        auto* label=v.Get(Id("amount_",index));Text(label,amount);
        label->SetClass("warning",warning);label->SetClass("loss",loss);
        auto* track=v.Get(Id("track_",index));auto* fill=v.Get(Id("fill_",index));
        LunaRmlSeparation::Show(track,chance>=0);LunaRmlSeparation::Show(fill,chance>0);
        Px(fill,"width",78*Clamp(chance,0,100)/100);
        fill->SetClass("warning",warning);fill->SetClass("loss",loss);
    }
    inline void Hold(const View& v,int percent)
    {
        Place(v.Get("hold_track"),HoldTrack);
        const int width=HoldTrack.w*Clamp(percent,0,100)/100;
        auto* fill=v.Get("hold_fill");
        Place(fill,{HoldTrack.x,HoldTrack.y,width,HoldTrack.h});
        LunaRmlSeparation::Show(fill,width>0);
    }
}
