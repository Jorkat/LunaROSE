#pragma once
#include "LunaRmlAchievementLayout.h"
#include "LunaRmlSkill.h"
#include "LunaRmlAchievementFallback.h"
namespace LunaRmlAchievement
{
    using LunaRmlSkill::View;
    using LunaRmlSkill::Px;
    using LunaRmlSkill::Text;
    using LunaRmlSkill::Escape;
    using LunaRmlSkill::Id;
    using LunaRmlSkill::Show;
    inline const char* ContextName(bool toast=false)
    {return toast?"lunarose_achievement_toast":"lunarose_achievement_dashboard";}
    inline bool Bind(const View& v,bool toast)
    {
        if(!v.document)return false;
        static const char* dashboardIds[]={
        "panel","caption","close","line","overview","total","total_label","total_track",
        "total_fill","cat_0","cat_name_0","cat_count_0","cat_track_0","cat_fill_0","cat_1","cat_name_1",
        "cat_count_1","cat_track_1","cat_fill_1","cat_2","cat_name_2","cat_count_2","cat_track_2","cat_fill_2",
        "cat_3","cat_name_3","cat_count_3","cat_track_3","cat_fill_3","cat_4","cat_name_4","cat_count_4",
        "cat_track_4","cat_fill_4","cat_5","cat_name_5","cat_count_5","cat_track_5","cat_fill_5","cat_6",
        "cat_name_6","cat_count_6","cat_track_6","cat_fill_6","category_heading","search","search_hint","clear_search",
        "filter_0","filter_1","filter_2","list","empty","row_0","icon_0","name_0",
        "desc_0","state_0","reward_hint_0","row_track_0","row_fill_0","row_1","icon_1","name_1",
        "desc_1","state_1","reward_hint_1","row_track_1","row_fill_1","row_2","icon_2","name_2",
        "desc_2","state_2","reward_hint_2","row_track_2","row_fill_2","row_3","icon_3","name_3",
        "desc_3","state_3","reward_hint_3","row_track_3","row_fill_3","row_4","icon_4","name_4",
        "desc_4","state_4","reward_hint_4","row_track_4","row_fill_4","row_5","icon_5","name_5",
        "desc_5","state_5","reward_hint_5","row_track_5","row_fill_5","row_6","icon_6","name_6",
        "desc_6","state_6","reward_hint_6","row_track_6","row_fill_6","scroll_up","scroll_track","scroll_thumb",
        "scroll_down","detail_panel","detail_empty","detail","detail_icon","detail_status","detail_category","detail_name",
        "detail_desc","progress_label","progress_text","progress_track","progress_fill","reward_label","reward_card","reward_player",
        "reward_title"};
        static const char* toastIds[]={
        "toast","toast_icon","toast_caption","toast_title","toast_reward","toast_track","toast_fill"};
        if(toast){for(auto id:toastIds)if(!v.Get(id))return false;}
        else{for(auto id:dashboardIds)if(!v.Get(id))return false;}
        return true;
    }
    inline bool HasFile(const char* path)
    {
        auto* file=Rml::GetFileInterface();if(!file)return false;
        auto handle=file->Open(path);if(!handle)return false;
        file->Close(handle);return true;
    }
    inline bool Ensure(int sw,int sh,bool toast,View& v)
    {
        if(!LunaRmlDx9::IsReady()||sw<(toast?ToastWidth:Width)||sh<(toast?ToastHeight+55:Height))return false;
        v.context=Rml::GetContext(ContextName(toast));
        if(!v.context)v.context=Rml::CreateContext(ContextName(toast),Rml::Vector2i(sw,sh));
        if(!v.context)return false;
        v.document=v.context->GetDocument(0);
        if(Bind(v,toast))return true;
        static DWORD failedAt[2]={};static bool failed[2]={};
        const int index=toast?1:0;
        if(failed[index]&&GetTickCount()-failedAt[index]<1500)return false;
        auto unload=[&](){if(v.document){v.context->UnloadDocument(v.document);v.document=nullptr;v.context->Update();}};
        unload();
        const char* path=toast?"3DDATA/UI/RML/achievement_toast.rml":"3DDATA/UI/RML/achievement.rml";
        const bool theme=HasFile("3DDATA/UI/RCSS/theme.rcss");
        if(theme&&HasFile(path)&&HasFile("3DDATA/UI/RCSS/achievement.rcss"))
        {
            v.document=v.context->LoadDocument(path);
            if(Bind(v,toast)){v.document->Show();failed[index]=false;return true;}
            unload();
        }
        std::string text=toast?FallbackToast():FallbackDashboard();
        if(!theme)
        {
            const std::string link="<link type=\"text/rcss\" href=\"../RCSS/theme.rcss\" />";
            auto pos=text.find(link);if(pos!=std::string::npos)text.erase(pos,link.size());
        }
        v.document=v.context->LoadDocumentFromMemory(text,path);
        if(Bind(v,toast)){v.document->Show();failed[index]=false;return true;}
        unload();failed[index]=true;failedAt[index]=GetTickCount();
        OutputDebugStringA("[LunaROSE Achievement] RmlUi unavailable; using legacy UI.\n");
        return false;
    }
    inline void Place(Rml::Element* e,Box b,int border=0)
    { LunaRmlSkill::Place(e,{b.x,b.y,b.w,b.h},border); }
    inline void Button(Rml::Element* e,Box b,int action,int hover,int pressed,bool selected=false,bool enabled=true)
    { LunaRmlSkill::Button(e,{b.x,b.y,b.w,b.h},action,hover,pressed,selected,enabled); }
    inline void Label(const View& v,const Rml::String& id,Box b,const std::string& value)
    {Place(v.Get(id),b);Text(v.Get(id),value);}
    inline std::string Number(int n)
    {
        std::string out=std::to_string(n);
        for(int i=int(out.size())-3;i>0; i-=3)if(out[i-1]!='-')out.insert(i,",");
        return out;
    }
    inline void Bar(Rml::Element* fill,Box track,int value,int total)
    {track.w=Fill(value,total,track.w);Place(fill,track);Show(fill,track.w>0);fill->SetClass("complete",total>0&&value>=total);}
}
