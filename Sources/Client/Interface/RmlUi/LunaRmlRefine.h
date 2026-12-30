#pragma once
#include "LunaRmlRefineLayout.h"
#include "LunaRmlRefineFallback.h"
#include "LunaRmlSkill.h"

namespace LunaRmlRefine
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
        for(const char* id:{"panel","caption","close","divider","target_slot","target_name","target_hint","current_grade","grade_arrow","next_grade","stats_title","head_current","head_next","empty_stats","materials_title","materials_count","empty_materials","chance_label","chance_value","chance_track","chance_fill","status","footer_divider","cost_label","cost_value","begin"})
            if(!v.Get(id)) return false;
        for(int i=0;i<MaxGrade;++i) if(!v.Get(Id("grade_",i))) return false;
        for(int i=0;i<4;++i)
            for(const char* prefix:{"stat_","stat_name_","stat_current_","stat_next_"}) if(!v.Get(Id(prefix,i))) return false;
        for(int i=0;i<Materials;++i)
            for(const char* prefix:{"material_","mat_name_","mat_detail_","mat_amount_","mat_slot_"}) if(!v.Get(Id(prefix,i))) return false;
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
        const char* key="lunarose_refine";
        const char* path="3DDATA/UI/RML/refine.rml";
        v.context=Rml::GetContext(key);
        if(!v.context) v.context=Rml::CreateContext(key,Rml::Vector2i(sw,sh));
        if(!v.context) return false;
        v.document=v.context->GetDocument(0);
        if(LunaRmlRefine::Bind(v)) return true;
        static bool failed=false;static DWORD failedAt=0;
        if(failed&&GetTickCount()-failedAt<1500) return false;
        Reset(v);
        const bool theme=HasFile("3DDATA/UI/RCSS/theme.rcss");
        if(theme&&HasFile(path)&&HasFile("3DDATA/UI/RCSS/refine.rcss"))
        {
            v.document=v.context->LoadDocument(path);
            if(LunaRmlRefine::Bind(v)) {v.document->Show();failed=false;return true;}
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
        if(LunaRmlRefine::Bind(v))
        {
            v.document->Show();failed=false;
            OutputDebugStringA("[LunaROSE Refine] Loaded embedded refine UI.\n");
            return true;
        }
        Reset(v);failed=true;failedAt=GetTickCount();
        OutputDebugStringA("[LunaROSE Refine] Rml unavailable; using legacy refine UI.\n");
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
    inline std::string GradeText(int grade) { return "+"+std::to_string(grade); }
    inline void Grades(const View& v,bool has,int grade)
    {
        LunaRmlRefine::Show(v.Get("target_hint"),!has);
        for(const char* id:{"current_grade","grade_arrow","next_grade"}) LunaRmlRefine::Show(v.Get(id),has);
        Text(v.Get("current_grade"),GradeText(grade));
        Text(v.Get("next_grade"),GradeText(NextGrade(grade)));
        for(int i=0;i<MaxGrade;++i)
        {
            auto* e=v.Get(Id("grade_",i));const auto b=GradeBox(i);
            Place(e,b,1);Px(e,"line-height",b.h-2);
            e->SetClass("complete",has&&grade>=i+1);
            e->SetClass("next",has&&grade<MaxGrade&&grade+1==i+1);
        }
    }
    inline void Stat(const View& v,int row,const char* label,int current,int next,bool knownNext=true)
    {
        LunaRmlRefine::Show(v.Get(Id("stat_",row)),true);
        Text(v.Get(Id("stat_name_",row)),label);
        Text(v.Get(Id("stat_current_",row)),std::to_string(current));
        auto* e=v.Get(Id("stat_next_",row));
        Text(e,knownNext?std::to_string(next):"Varies");
        e->SetClass("increase",knownNext&&next>current);
        e->SetClass("decrease",knownNext&&next<current);
    }
    inline void Footer(const View& v,int rows,int value,bool known,bool result,bool succeeded,bool failed)
    {
        const int y=FooterY(rows);
        Place(v.Get("chance_label"),{12,y,236,18});
        Place(v.Get("chance_value"),{251,y,97,18});
        Box bar=BarBox(rows);
        Place(v.Get("chance_track"),bar,1);
        const int fill=(bar.w-4)*Clamp(value,0,100)/100;
        LunaRmlRefine::Show(v.Get("chance_fill"),known&&fill>0);
        Place(v.Get("chance_fill"),{bar.x+2,bar.y+2,fill,bar.h-4});
        v.Get("chance_fill")->SetClass("result_ok",result&&succeeded);
        v.Get("chance_fill")->SetClass("result_fail",result&&failed);
        Place(v.Get("status"),{12,y+36,336,18});
        Place(v.Get("footer_divider"),{12,y+56,336,1});
        Place(v.Get("cost_label"),{12,y+60,202,15});
        Place(v.Get("cost_value"),{12,y+76,202,18});
    }
}
