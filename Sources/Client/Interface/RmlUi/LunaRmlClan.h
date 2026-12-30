#pragma once
#include "LunaRmlClanLayout.h"
#include "LunaRmlSkill.h"
#include "LunaRmlClanFallback.h"

namespace LunaRmlClan
{
    using LunaRmlSkill::View;
    using LunaRmlSkill::Px;
    using LunaRmlSkill::Text;
    using LunaRmlSkill::Escape;
    using LunaRmlSkill::Id;
    using LunaRmlSkill::Show;

    inline const char* ContextName() { return "lunarose_clan_dashboard"; }
    inline std::string& LastError()
    {
        static std::string value;
        return value;
    }
    inline void SetError(const std::string& reason)
    {
        if(LastError()==reason) return;
        LastError()=reason;
        if(!reason.empty())
            OutputDebugStringA(("[LunaROSE Clan] "+reason+"\n").c_str());
    }
    inline bool HasFile(const char* path)
    {
        Rml::FileInterface* file=Rml::GetFileInterface();
        if(!file) return false;
        const Rml::FileHandle handle=file->Open(path);
        if(!handle) return false;
        file->Close(handle);
        return true;
    }
    inline bool Bind(const View& v,std::string& missing)
    {
        if(!v.document) { missing="document could not be loaded";return false; }
        for(const char* id:{
            "panel","caption","close","line","mark_frame","clan_name","grade","summary","funds",
            "tab_0","tab_1","tab_2","tab_3","tab_4","members","search","search_hint","clear_search",
            "filter_0","filter_1","filter_2","member_panel","detail_panel","col_name","col_level","col_job","col_rank",
            "col_contrib","row_0","dot_0","name_0","level_0","job_0","rank_0","contrib_0","row_1",
            "dot_1","name_1","level_1","job_1","rank_1","contrib_1","row_2","dot_2","name_2",
            "level_2","job_2","rank_2","contrib_2","row_3","dot_3","name_3","level_3","job_3",
            "rank_3","contrib_3","row_4","dot_4","name_4","level_4","job_4","rank_4","contrib_4",
            "row_5","dot_5","name_5","level_5","job_5","rank_5","contrib_5","row_6","dot_6",
            "name_6","level_6","job_6","rank_6","contrib_6","row_7","dot_7","name_7","level_7",
            "job_7","rank_7","contrib_7","row_8","dot_8","name_8","level_8","job_8","rank_8",
            "contrib_8","row_9","dot_9","name_9","level_9","job_9","rank_9","contrib_9","row_10",
            "dot_10","name_10","level_10","job_10","rank_10","contrib_10","scroll_up","scroll_track","scroll_thumb",
            "scroll_down","no_members","selected_name","selected_status","selected_rank","selected_level","selected_points","member_btn_0","member_btn_1",
            "member_btn_2","member_btn_3","member_btn_4","member_btn_5","invite","leave","member_count","info","notice_label",
            "notice_box","notice","notice_edit","slogan_label","slogan_box","slogan","slogan_edit","mark_label","mark_box",
            "current_mark","preview_mark","mark_hint","mark_current_label","mark_preview_label","preview","apply_mark","right_info","rank_heading",
            "rank_slot_0","rank_slot_1","rank_slot_2","rank_slot_3","rank_slot_4","alliance_heading","alliance","personal_heading","personal",
            "disband","missions","mission_box","mission_title","mission_available","mission_active","mission_status",
            "mission_prev","mission_next","mission_page","skills","skills_panel","skills_empty","skill_row_0","skill_icon_0",
            "skill_name_0","skill_meta_0","skill_row_1","skill_icon_1","skill_name_1","skill_meta_1","skill_row_2","skill_icon_2","skill_name_2",
            "skill_meta_2","skill_row_3","skill_icon_3","skill_name_3","skill_meta_3","skill_row_4","skill_icon_4","skill_name_4","skill_meta_4",
            "skill_row_5","skill_icon_5","skill_name_5","skill_meta_5","skill_row_6","skill_icon_6","skill_name_6","skill_meta_6","skill_up",
            "skill_track","skill_thumb","skill_down","permissions","perm_panel","perm_label","perm_note","perm_action",
            "no_clan",
            "editor","edit_overlay","edit_title","edit_field","edit_hint","save_text","cancel_text"})
            if(!v.Get(id)) { missing=std::string("missing element ")+id;return false; }
        for(int a=0;a<PermissionRows;++a)
        {
            if(!v.Get(Id("perm_name_",a))) {missing="Missing permission label";return false;}
            for(int r=1;r<=6;++r)
                if(!v.Get("perm_"+std::to_string(a)+"_"+std::to_string(r)))
                {missing="Missing permission checkbox";return false;}
        }
        for(int i=0;i<MissionRows;++i)
            for(const char* prefix:{"mission_row_","mission_name_","mission_desc_","mission_meta_","mission_amount_","mission_reward_","mission_activate_","mission_track_","mission_fill_","mission_owned_"})
                if(!v.Get(Id(prefix,i))) { missing="missing element "+Id(prefix,i);return false; }
        for(int i=0;i<4;++i)
            if(!v.Get(Id("stat_nav_",i))) {missing="Missing stat navigation";return false;}
        for(const char* id:{"stat_content","stat_list","stat_history","stat_empty","stat_detail","stat_detail_name",
            "stat_detail_level","stat_reward","stat_description","stat_next_reward","stat_material","stat_price","stat_buy",
            "stat_upgrade_note","stat_contribute","stat_progress_track","stat_progress_fill","stat_prev","stat_next","stat_page","stat_status","stat_hist_empty"})
            if(!v.Get(id)) {missing=std::string("missing element ")+id;return false;}
        for(int i=0;i<5;++i)
            for(const char* pre:{"stat_row_","stat_icon_","stat_name_","stat_meta_"})
                if(!v.Get(Id(pre,i))) {missing=std::string("missing element ")+Id(pre,i);return false;}
        for(int i=0;i<8;++i)
            for(const char* pre:{"stat_hist_row_","stat_hist_actor_","stat_hist_skill_","stat_hist_date_","stat_hist_amount_"})
                if(!v.Get(Id(pre,i))) {missing=std::string("missing element ")+Id(pre,i);return false;}
        missing.clear();
        return true;
    }
    inline bool Ensure(int w,int h,View& v)
    {
        if(!Fits(w,h))
        {
            SetError("Screen size "+std::to_string(w)+"x"+std::to_string(h)+
                " is smaller than the clan dashboard (790x514).");
            return false;
        }
        if(!LunaRmlDx9::IsReady())
        { SetError("RmlUi DX9 is not ready.");return false; }

        v.context=Rml::GetContext(ContextName());
        if(!v.context)
        {
            v.context=Rml::CreateContext(ContextName(),Rml::Vector2i(w,h));
            if(!v.context) { SetError("Could not create clan context.");return false; }
        }
        v.document=v.context->GetDocument(0);
        std::string missing;
        if(Bind(v,missing)) return true;

        // A context can exist without a document after a failed VFS read.
        // Retry on a bounded interval rather than returning false forever.
        static DWORD failedAt=0;
        static bool failedBefore=false;
        if(failedBefore&&GetTickCount()-failedAt<1500) return false;
        if(v.document)
        {
            v.context->UnloadDocument(v.document);
            v.document=nullptr;
            v.context->Update();
        }

        const char* rml="3DDATA/UI/RML/clan.rml";
        const bool haveRml=HasFile(rml);
        const bool haveCss=HasFile("3DDATA/UI/RCSS/clan.rcss");
        const bool haveTheme=HasFile("3DDATA/UI/RCSS/theme.rcss");
        const bool assets=haveRml&&haveCss&&haveTheme;
        std::string externalError;
        if(assets)
        {
            v.document=v.context->LoadDocument(rml);
            if(Bind(v,externalError))
            {
                v.document->Show();
                failedBefore=false;
                SetError("");
                OutputDebugStringA("[LunaROSE Clan] Loaded editable clan.rml.\n");
                return true;
            }
        }
        else
        {
            externalError="could not open";
            if(!haveRml) externalError+=" clan.rml";
            if(!haveCss) externalError+=" clan.rcss";
            if(!haveTheme) externalError+=" theme.rcss";
        }
        if(v.document)
        {
            v.context->UnloadDocument(v.document);
            v.document=nullptr;
            v.context->Update();
        }
        // Keep the theme URL relative to the normal asset path so shared
        // theme customizations continue to apply if the file is available.
        std::string embedded=FallbackDocument();
        if(!haveTheme)
        {
            const std::string link="<link type=\"text/rcss\" href=\"../RCSS/theme.rcss\" />";
            const size_t at=embedded.find(link);
            if(at!=std::string::npos) embedded.erase(at,link.size());
        }
        v.document=v.context->LoadDocumentFromMemory(embedded,rml);
        if(Bind(v,missing))
        {
            v.document->Show();
            failedBefore=false;
            SetError("");
            OutputDebugStringA(("[LunaROSE Clan] Embedded dashboard loaded; external: "+externalError+"\n").c_str());
            return true;
        }
        if(v.document)
        {
            v.context->UnloadDocument(v.document);
            v.document=nullptr;
            v.context->Update();
        }
        failedAt=GetTickCount();
        failedBefore=true;
        SetError("External dashboard: "+externalError+"; embedded dashboard: "+missing+".");
        return false;
    }
    inline void Place(Rml::Element* e,Box b,int border=0)
    { LunaRmlSkill::Place(e,{b.x,b.y,b.w,b.h},border); }
    inline void Button(Rml::Element* e,Box b,int action,int hover,int pressed,bool selected=false,bool enabled=true)
    { LunaRmlSkill::Button(e,{b.x,b.y,b.w,b.h},action,hover,pressed,selected,enabled); }
    inline void Label(const View& v,const char* id,Box b,const std::string& value)
    { Place(v.Get(id),b);Text(v.Get(id),value); }
    inline void Label(const View& v,const Rml::String& id,Box b,const std::string& value)
    { Place(v.Get(id),b);Text(v.Get(id),value); }
    inline void ScrollUI(const View& v,const char* up,const char* down,const char* track,const char* thumb,
        Box u,Box d,Box t,int pos,int max,int visible,int hUp,int hDown,int hDrag,int hover,int pressed)
    {
        Button(v.Get(up),u,hUp,hover,pressed,false,pos>0);
        Button(v.Get(down),d,hDown,hover,pressed,false,pos<max);
        Place(v.Get(track),t,1);Show(v.Get(thumb),max>0);
        if(max>0) { Place(v.Get(thumb),Thumb(t,pos,max,visible),1);v.Get(thumb)->SetClass("is-hover",hover==hDrag||pressed==hDrag); }
    }
    inline std::string Number(long long n)
    {
        std::string out=std::to_string(n);
        const int start=n<0?1:0;
        for(int i=(int)out.size()-3;i>start;i-=3) out.insert(i,",");
        return out;
    }
}
