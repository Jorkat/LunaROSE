#pragma once
#include "LunaRmlClan.h"
#include "LunaClanStatSkillClient.h"
#include "../../../Common/LunaClanDonationInventory.h"

namespace LunaRmlClanStatView
{
    namespace LC=LunaRmlClan;
    namespace CS=LunaClanStatSkills;
    namespace SC=LunaClanStatSkillClient;
    using LC::Box;
    enum Mode { Npc,Owned,Shop,History };
    enum {NavFirst=220,RowFirst=230,Previous=240,Next=241,Buy=242,Contribute=243};
    constexpr int LegacyRows=6,Rows=5,HistoryRows=LunaClanStatSkillWire::HistoryRows;
    constexpr Box LegacyTrack{758,185,17,278},LegacyUp{758,166,17,17},LegacyDown{758,466,17,17};
    constexpr Box PrevBox{20,471,86,27},NextBox{349,471,86,27},BuyBox{467,453,295,36};
    constexpr Box DetailIcon{468,180,48,48};
    inline Box Nav(int n){return {20+188*n,130,183,28};}
    inline Box LegacyRow(int i){return {16,165+i*53,738,50};}
    inline Box LegacyIcon(int i){auto b=LegacyRow(i);return {b.x+8,b.y+5,40,40};}
    inline Box Row(int i){return {20,167+i*59,415,55};}
    inline Box Icon(int i){auto b=Row(i);return {b.x+7,b.y+6,42,42};}
    inline int LastPage(int count,int rows=Rows){return count>0?(count-1)/rows:0;}
    inline const CS::Definition* Definition(int root,bool shop)
    {
        const auto* e=SC::State().Find(root);
        return CS::Definitions().Find(shop||!e?root:e->row);
    }
    inline std::string Reward(const CS::Definition& d)
    {return d.level==0?"No active bonus":"+"+LC::Number(d.percent)+"% "+(d.ability==18||d.ability==24?"unarmed base ":"base ")+CS::AbilityName(d.ability);}
    inline std::string Cost(const CS::Definition& d)
    {return LC::Number(d.cost)+" Clan Funds";}
    inline std::string ItemName(int code)
    {
        const int type=code/1000,id=code%1000;
        if(type>0&&type<=ITEM_TYPE_RIDE_PART&&id>0&&g_pTblSTBs[type]&&id<g_pTblSTBs[type]->m_nDataCnt)
        {
            const char* text=ITEM_NAME(type,id);
            if(text&&*text)return text;
        }
        return "Item #"+std::to_string(code);
    }
    inline std::int64_t OwnedMaterial(const CS::Definition& d)
    {
        if(!g_pAVATAR||!g_pAVATAR->GetInventory()||!d.next)return 0;
        return LunaClanDonationInventory::Owned(*g_pAVATAR->GetInventory(),LunaClanMissions::DonateItems,
            d.item,MAX_EQUIP_IDX,INVENTORY_SHOT_ITEM0);
    }
    inline bool CanContribute(int root)
    {
        auto& cache=SC::State();const auto* e=cache.Find(root);const auto* d=e?CS::Definitions().Find(e->row):nullptr;
        return d&&cache.CanDonate(root,d->row)&&OwnedMaterial(*d)>0;
    }
    inline int Hit(int mode,int x,int y)
    {
        for(int i=0;i<4;++i)if(LC::Inside(Nav(i),x,y))return NavFirst+i;
        if(mode==Npc)
        {
            if(LC::Inside(LegacyUp,x,y))return LC::SkillUp;
            if(LC::Inside(LegacyDown,x,y))return LC::SkillDown;
            if(LC::Inside(LegacyTrack,x,y))return LC::SkillScroll;
            for(int i=0;i<LegacyRows;++i)if(LC::Inside(LegacyIcon(i),x,y))return LC::SkillFirst+i;
        }
        else
        {
            if(LC::Inside(PrevBox,x,y))return Previous;
            if(LC::Inside(NextBox,x,y))return Next;
            if(mode!=History)
            {
                if(mode==Shop&&LC::Inside(BuyBox,x,y))return Buy;
                if(mode==Owned&&LC::Inside(BuyBox,x,y))return Contribute;
                for(int i=0;i<Rows;++i)if(LC::Inside(Row(i),x,y))return RowFirst+i;
            }
        }
        return LC::None;
    }
    inline void HideNpc(const LC::View& v)
    {
        for(const char* id:{"skills_empty","skill_up","skill_down","skill_track","skill_thumb"})LC::Show(v.Get(id),false);
        for(int i=0;i<LC::SkillRows;++i)
            for(const char* prefix:{"skill_row_","skill_icon_","skill_name_","skill_meta_"})
                LC::Show(v.Get(LC::Id(prefix,i)),false);
    }
    inline void DrawIcon(int x,int y,int icon,int size)
    {
        auto* res=CImageResManager::GetSingleton().GetImageRes(IMAGE_RES_ITEM);
        if(!res||icon<=0||icon>=res->GetSpriteCount())return;
        auto* texture=res->GetTexture(icon);auto* sprite=res->GetSprite(icon);
        if(texture&&texture->m_Texture&&sprite&&sprite->m_Rect.right>sprite->m_Rect.left&&sprite->m_Rect.bottom>sprite->m_Rect.top)
            g_DrawImpl.DrawFit(x,y,IMAGE_RES_ITEM,icon,size,size,D3DCOLOR_ARGB(255,255,255,255));
    }
    inline void BindNav(const LC::View& v,int mode,int hover,int pressed)
    {
        const char* names[]={"NPC Skills","Clan Stats","Skill Shop","History"};
        for(int i=0;i<4;++i)
        {auto* e=v.Get(LC::Id("stat_nav_",i));LC::Button(e,Nav(i),NavFirst+i,hover,pressed,mode==i);LC::Text(e,names[i]);}
        LC::Show(v.Get("stat_content"),mode!=Npc);
    }
    inline void Draw(const LC::View& v,int mode,int& page,int& selected,int& confirm,int hover,int pressed,bool master)
    {
        using namespace LC;
        BindNav(v,mode,hover,pressed);
        if(mode==Npc)return;
        HideNpc(v);
        auto& cache=SC::State();auto& cat=CS::Definitions();
        const bool history=mode==History,shop=mode==Shop,ready=cache.Ready()&&cat.IsLoaded();
        LC::Show(v.Get("stat_list"),!history);
        LC::Show(v.Get("stat_history"),history);
        auto list=cache.List(shop);
        const auto& snap=cache.Snapshot();
        const int total=ready?(history?snap.totalHistory:(int)list.size()):0;
        const int last=LastPage(total,history?HistoryRows:Rows);
        if(ready)page=Clamp(page,0,last);
        LC::Button(v.Get("stat_prev"),PrevBox,Previous,hover,pressed,false,ready&&page>0);
        LC::Button(v.Get("stat_next"),NextBox,Next,hover,pressed,false,ready&&page<last);
        LC::Text(v.Get("stat_page"),ready?"Page "+Number(page+1)+" / "+Number(last+1):"");
        LC::Text(v.Get("stat_status"),!cat.IsLoaded()?"Clan skill definitions unavailable.":cache.Status());
        if(history)
        {
            const bool have=ready&&snap.page==page;
            for(int i=0;i<HistoryRows;++i)
            {
                const bool valid=have&&i<snap.historyCount;
                for(const char* pre:{"stat_hist_row_","stat_hist_actor_","stat_hist_skill_","stat_hist_date_","stat_hist_amount_"})
                    LC::Show(v.Get(Id(pre,i)),valid);
                if(!valid)continue;
                const auto& h=snap.history[i];const auto* d=cat.Find(h.root);
                const int y=167+i*37;
                Place(v.Get(Id("stat_hist_row_",i)),{20,y,747,35},1);
                Label(v,Id("stat_hist_actor_",i),{29,y+7,157,24},Escape(h.actor));
                const auto* from=cat.Find(h.row);
                const std::string name=d?Escape(d->name.c_str()):"Skill #"+Number(h.root);
                Label(v,Id("stat_hist_skill_",i),{190,y+7,235,24},h.event==1?"Purchased "+name:
                    name+(from?" (Lv. "+Number(from->level+1)+")":""));
                Label(v,Id("stat_hist_amount_",i),{430,y+7,130,24},Number(h.amount)+(h.event==1?" Funds":from?" x "+Escape(ItemName(from->item).c_str()):" items"));
                Label(v,Id("stat_hist_date_",i),{566,y+7,195,24},Escape(h.date)+" UTC");
            }
            LC::Show(v.Get("stat_hist_empty"),!have||!snap.historyCount);
            LC::Text(v.Get("stat_hist_empty"),have?"No purchases or contributions yet.":"Loading skill history...");
            return;
        }
        bool found=false;
        for(int i=page*Rows;i<(int)list.size()&&i<(page+1)*Rows;++i)if(list[i]==selected)found=true;
        if(!found){selected=page*Rows<(int)list.size()?list[page*Rows]:0;confirm=0;}
        for(int i=0;i<Rows;++i)
        {
            const int index=page*Rows+i;
            const int root=ready&&index<(int)list.size()?list[index]:0;
            const auto* d=root?Definition(root,shop):nullptr;
            for(const char* pre:{"stat_row_","stat_icon_","stat_name_","stat_meta_"})LC::Show(v.Get(Id(pre,i)),d!=nullptr);
            if(!d)continue;
            const Box b=Row(i);
            auto* row=v.Get(Id("stat_row_",i));Place(row,b,1);
            row->SetClass("is-hover",hover==RowFirst+i);row->SetClass("is-selected",selected==root);
            Place(v.Get(Id("stat_icon_",i)),Icon(i),1);
            Label(v,Id("stat_name_",i),{b.x+59,b.y+5,344,22},Escape(d->name.c_str()));
            Label(v,Id("stat_meta_",i),{b.x+59,b.y+29,344,20},shop?Cost(*d)+"  |  Level 0":
                "Lv. "+Number(d->level)+"  |  "+Reward(*d));
        }
        auto* d=ready&&selected?Definition(selected,shop):nullptr;
        LC::Show(v.Get("stat_empty"),!d);
        LC::Text(v.Get("stat_empty"),!ready?"Waiting for clan skill data...":shop?"All available skills are owned.":"No stat skills owned. Visit the Skill Shop.");
        LC::Show(v.Get("stat_detail"),d!=nullptr);
        if(!d)return;
        Label(v,"stat_detail_name",{526,181,233,22},Escape(d->name.c_str()));
        Label(v,"stat_detail_level",{526,205,233,20},"Level "+Number(d->level)+(shop?"  |  Not owned":""));
        Text(v.Get("stat_reward"),Reward(*d));
        Text(v.Get("stat_description"),Escape(d->description.c_str()));
        const auto* next=cat.Find(d->next);
        Text(v.Get("stat_next_reward"),next?"Next level: "+Reward(*next):"Maximum level");
        const auto* entry=cache.Find(selected);
        const bool upgrade=!shop&&next&&entry;
        const auto progress=upgrade?entry->progress:0;
        LC::Place(v.Get("stat_material"),{467,370,292,22});
        Text(v.Get("stat_material"),next?Escape(ItemName(d->item).c_str())+"  x "+Number(d->amount):"No further upgrade.");
        Text(v.Get("stat_price"),shop?Cost(*d):upgrade?"In inventory: "+Number(OwnedMaterial(*d)):"Maximum level reached");
        LC::Show(v.Get("stat_upgrade_note"),upgrade);
        LC::Show(v.Get("stat_progress_track"),upgrade);
        LC::Show(v.Get("stat_progress_fill"),upgrade&&progress>0);
        if(upgrade)
        {
            LC::Place(v.Get("stat_progress_track"),{467,394,294,12},1);
            LC::Place(v.Get("stat_progress_fill"),{468,395,(int)(292*progress/d->amount),10});
            Label(v,"stat_upgrade_note",{467,409,292,20},Number(progress)+" / "+Number(d->amount)+" contributed");
            Label(v,"stat_price",{467,431,292,20},"In inventory: "+Number(OwnedMaterial(*d)));
        }
        else Label(v,"stat_price",{467,416,292,25},shop?Cost(*d):"Maximum level reached");
        LC::Show(v.Get("stat_buy"),shop);
        LC::Show(v.Get("stat_contribute"),upgrade);
        LC::Button(v.Get("stat_buy"),BuyBox,Buy,hover,pressed,false,cache.CanBuy(selected,master));
        LC::Button(v.Get("stat_contribute"),BuyBox,Contribute,hover,pressed,false,CanContribute(selected));
        Text(v.Get("stat_contribute"),CanContribute(selected)?"Contribute materials":OwnedMaterial(*d)<=0?"No materials in inventory":"Please wait");
        Text(v.Get("stat_buy"),!master?"No permission":confirm==selected?"Confirm "+Cost(*d):
            cache.CanBuy(selected,master)?"Buy for "+Cost(*d):"Insufficient Funds / busy");
    }
    inline void DrawIcons(POINT p,int mode,int page,int selected)
    {
        if(mode!=Owned&&mode!=Shop)return;
        const bool shop=mode==Shop;auto list=SC::State().List(shop);
        for(int i=0;i<Rows&&page*Rows+i<(int)list.size();++i)
            if(const auto* d=Definition(list[page*Rows+i],shop)){auto b=Icon(i);DrawIcon(p.x+b.x+2,p.y+b.y+2,d->icon,b.w-4);}
        if(SC::State().Ready()&&selected)
            if(const auto* d=Definition(selected,shop))DrawIcon(p.x+DetailIcon.x+2,p.y+DetailIcon.y+2,d->icon,DetailIcon.w-4);
    }
    inline void Tooltip(POINT mouse,const CS::Definition& d,bool shop)
    {
        CInfo tip;
        tip.AddString(d.name.c_str(),D3DCOLOR_ARGB(255,255,235,70),g_GameDATA.m_hFONT[FONT_OUTLINE_14_BOLD],DT_LEFT,false);
        tip.AddString(("Clan stat skill  |  Level "+LC::Number(d.level)).c_str(),D3DCOLOR_ARGB(255,167,184,207));
        tip.AddString(Reward(d).c_str(),D3DCOLOR_ARGB(255,121,203,166),g_GameDATA.m_hFONT[FONT_NORMAL_BOLD],DT_LEFT,false);
        tip.AddDescription(d.description.c_str(),D3DCOLOR_ARGB(255,231,236,245),g_GameDATA.m_hFONT[FONT_NORMAL],true,false);
        if(const auto* next=CS::Definitions().Find(d.next))
        {
            tip.AddString(" ");
            tip.AddString(("Next level: "+Reward(*next)).c_str(),D3DCOLOR_ARGB(255,240,212,131),g_GameDATA.m_hFONT[FONT_NORMAL_BOLD],DT_LEFT,false);
            tip.AddString((LC::Number(d.amount)+" x "+ItemName(d.item)).c_str(),D3DCOLOR_ARGB(255,180,210,243));
            if(!shop)
            {
                const auto* e=SC::State().Find(d.root);
                if(e)tip.AddString(("Contributed: "+LC::Number(e->progress)+" / "+LC::Number(d.amount)).c_str(),D3DCOLOR_ARGB(255,121,203,166));
            }
        }
        if(shop){tip.AddString(" ");tip.AddString(Cost(d).c_str(),D3DCOLOR_ARGB(255,240,212,131),g_GameDATA.m_hFONT[FONT_NORMAL_BOLD]);}
        else if(!d.next){tip.AddString(" ");tip.AddString("Maximum level",D3DCOLOR_ARGB(255,121,203,166));}
        mouse.x+=18;mouse.y+=18;tip.SetPosition(mouse);CToolTipMgr::GetInstance().RegistInfo(tip);
    }
}
