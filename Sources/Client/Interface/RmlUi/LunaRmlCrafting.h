#pragma once
#include "LunaRmlCraftingLayout.h"
#include "LunaRmlCraftingFallback.h"
#include "LunaRmlSkill.h"
namespace LunaRmlCrafting
{
    using LunaRmlSkill::View;
    using LunaRmlSkill::Px;
    using LunaRmlSkill::Text;
    using LunaRmlSkill::Escape;
    using LunaRmlSkill::Show;
    inline std::string Id(const char* pre,int i){return std::string(pre)+std::to_string(i);}
    inline bool Bind(const View& v)
    {
        if(!v.document)return false;
        for(const char* id:{"panel","skill","close","search","placeholder","clear","category","sort","empty","up","down","range","target_slot","target_name","target_detail","mp","materials_count","empty_materials","chance_label","chance_value","chance_track","chance_fill","status","qty_label","qty_value","qty_minus","qty_plus","qty_max","begin","popup","cat_up","cat_down"})
            if(!v.Get(id))return false;
        for(int i=0;i<Rows;++i)for(const char* pre:{"recipe_","recipe_name_","recipe_detail_","recipe_level_"})if(!v.Get(Id(pre,i)))return false;
        for(int i=0;i<4;++i)for(const char* pre:{"material_","mat_name_","mat_detail_","mat_amount_","mat_slot_"})if(!v.Get(Id(pre,i)))return false;
        for(int i=0;i<CategoryRows;++i)if(!v.Get(Id("cat_",i)))return false;
        return true;
    }
    inline bool HasFile(const char* path)
    {
        auto* f=Rml::GetFileInterface();if(!f)return false;
        auto h=f->Open(path);if(!h)return false;f->Close(h);return true;
    }
    inline void Reset(View& v)
    {
        if(v.document){v.context->UnloadDocument(v.document);v.document=nullptr;v.context->Update();}
    }
    inline bool Ensure(int sw,int sh,View& v)
    {
        v.context=nullptr;v.document=nullptr;
        if(!Fits(sw,sh)||!LunaRmlDx9::IsReady())return false;
        const char* key="lunarose_crafting";const char* path="3DDATA/UI/RML/crafting.rml";
        v.context=Rml::GetContext(key);
        if(!v.context)v.context=Rml::CreateContext(key,Rml::Vector2i(sw,sh));
        if(!v.context)return false;
        v.document=v.context->GetDocument(0);
        if(LunaRmlCrafting::Bind(v))return true;
        static bool failed=false;static DWORD failedAt=0;
        if(failed&&GetTickCount()-failedAt<1500)return false;
        Reset(v);
        if(HasFile(path)&&HasFile("3DDATA/UI/RCSS/crafting.rcss"))
        {
            v.document=v.context->LoadDocument(path);
            if(LunaRmlCrafting::Bind(v)){v.document->Show();failed=false;return true;}
        }
        Reset(v);
        v.document=v.context->LoadDocumentFromMemory(Fallback(),path);
        if(LunaRmlCrafting::Bind(v)){v.document->Show();failed=false;return true;}
        Reset(v);failed=true;failedAt=GetTickCount();return false;
    }
    inline void Button(Rml::Element* e,Box b,int action,int hover,int pressed,bool enabled=true)
    {
        Px(e,"left",b.x-1);Px(e,"top",b.y-1);Px(e,"width",b.w-2);Px(e,"height",b.h-2);Px(e,"line-height",b.h-2);
        e->SetClass("is-hover",enabled&&hover==action);e->SetClass("is-pressed",enabled&&pressed==action&&hover==action);e->SetClass("is-disabled",!enabled);
    }
}
