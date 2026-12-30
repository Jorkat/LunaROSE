#pragma once
#include "LunaRmlSocialLayout.h"
#include "LunaRmlSocialFallback.h"
#include "LunaRmlSkill.h"

namespace LunaRmlSocial
{
    using LunaRmlSkill::View;
    using LunaRmlSkill::Px;
    using LunaRmlSkill::Text;
    using LunaRmlSkill::Escape;
    using LunaRmlSkill::Show;
    inline std::string Id(const char* prefix,int i){return std::string(prefix)+std::to_string(i);}
    inline std::string SlotId(int side,int i){return Id("slot_",side)+"_"+std::to_string(i);}
    inline bool Bind(const View& v,Kind kind)
    {
        if(!v.document)return false;
        for(const char* id:{"panel","caption","divider"})if(!v.Get(id))return false;
        if(kind==Party)
        {
            for(const char* id:{"options","party_level","party_count","exp_track","exp_fill","exp_text","prev","next","empty","promote","kick","leave"})if(!v.Get(id))return false;
            for(int i=0;i<PartyRows;++i)for(const char* prefix:{"member_","member_name_","hp_track_","hp_fill_","hp_text_","buff_more_","buff_empty_"})if(!v.Get(Id(prefix,i)))return false;
        }
        else if(kind==Settings)
        {
            for(const char* id:{"close","rights","exp_equal","exp_level","loot_share","loot_order","hp","exp_equal_check","exp_level_check","loot_share_check","loot_order_check","hp_check","cancel","save"})if(!v.Get(id))return false;
        }
        else
        {
            for(const char* id:{"close","add_money","remove_money","status","cancel","unlock","commit"})if(!v.Get(id))return false;
            for(int side=0;side<2;++side){
                for(const char* prefix:{"card_","name_","state_","money_"})if(!v.Get(Id(prefix,side)))return false;
                for(int i=0;i<TradeSlots;++i)if(!v.Get(SlotId(side,i)))return false;
            }
        }
        return true;
    }
    inline bool HasFile(const char* name)
    {
        auto* file=Rml::GetFileInterface();if(!file)return false;
        const auto handle=file->Open(name);if(!handle)return false;
        file->Close(handle);return true;
    }
    inline void Reset(View& v)
    {
        if(v.document){v.context->UnloadDocument(v.document);v.document=nullptr;v.context->Update();}
    }
    inline bool Ensure(Kind kind,int sw,int sh,View& v)
    {
        v.context=nullptr;v.document=nullptr;
        if(!Fits(kind,sw,sh)||!LunaRmlDx9::IsReady())return false;
        const char* keys[]={"lunarose_party","lunarose_party_settings","lunarose_trade"};
        const char* paths[]={"3DDATA/UI/RML/party.rml","3DDATA/UI/RML/party_settings.rml","3DDATA/UI/RML/trade.rml"};
        const char* path=paths[kind];v.context=Rml::GetContext(keys[kind]);
        if(!v.context)v.context=Rml::CreateContext(keys[kind],Rml::Vector2i(sw,sh));
        if(!v.context)return false;
        v.document=v.context->GetDocument(0);
        if(LunaRmlSocial::Bind(v,kind))return true;
        static bool failed[3]={};static DWORD failedAt[3]={};
        if(failed[kind]&&GetTickCount()-failedAt[kind]<1500)return false;
        Reset(v);
        bool theme=HasFile("3DDATA/UI/RCSS/theme.rcss");
        if(theme&&HasFile(path)&&HasFile("3DDATA/UI/RCSS/social.rcss"))
        {
            v.document=v.context->LoadDocument(path);
            if(LunaRmlSocial::Bind(v,kind)){v.document->Show();failed[kind]=false;return true;}
        }
        Reset(v);
        std::string markup=kind==Party?Fallback_party():kind==Settings?Fallback_party_settings():Fallback_trade();
        if(!theme){const std::string link="<link type=\"text/rcss\" href=\"../RCSS/theme.rcss\" />";auto i=markup.find(link);if(i!=std::string::npos)markup.erase(i,link.size());}
        v.document=v.context->LoadDocumentFromMemory(markup,path);
        if(LunaRmlSocial::Bind(v,kind)){v.document->Show();failed[kind]=false;return true;}
        Reset(v);failed[kind]=true;failedAt[kind]=GetTickCount();return false;
    }
    inline void Place(Rml::Element* e,Box b,int border=0)
    {Px(e,"left",b.x-1);Px(e,"top",b.y-1);Px(e,"width",b.w-2*border);Px(e,"height",b.h-2*border);}
    inline void Panel(const View& v,int x,int y,int w,int h)
    {
        Px(v.Get("panel"),"left",x);Px(v.Get("panel"),"top",y);
        Px(v.Get("panel"),"width",w-2);Px(v.Get("panel"),"height",h-2);
        Px(v.Get("divider"),"width",w-24);
    }
    inline void Button(Rml::Element* e,Box b,int action,const Chrome& c,bool enabled=true)
    {
        Place(e,b,1);Px(e,"line-height",b.h-2);
        e->SetClass("hover",enabled&&c.hover==action);
        e->SetClass("pressed",enabled&&c.pressed==action&&c.hover==action);
        e->SetClass("disabled",!enabled);
    }
    inline void Choice(const View& v,const char* id,Box b,int action,const Chrome& c,bool checked,bool enabled)
    {
        auto* e=v.Get(id);Place(e,b,1);e->SetClass("checked",checked);
        e->SetClass("hover",enabled&&c.hover==action);e->SetClass("disabled",!enabled);
        Text(v.Get(std::string(id)+"_check"),checked?"X":"");
    }
    inline void Slot(Rml::Element* e,Point p,bool filled,bool hover)
    {
        Place(e,{p.x-1,p.y-1,Icon+2,Icon+2},1);
        e->SetClass("filled",filled);e->SetClass("hover",hover);
    }
    inline void Row(const View& v,int i,bool visible,const std::string& name,bool leader,bool selected,bool available,int hp,int maxHp,int buffs,const char* state)
    {
        auto* row=v.Get(Id("member_",i));LunaRmlSocial::Show(row,visible);if(!visible)return;
        Place(row,PartyRow(i),1);row->SetClass("leader",leader);row->SetClass("selected",selected);row->SetClass("away",!available);
        auto* n=v.Get(Id("member_name_",i));Text(n,name);n->SetClass("leader",leader);n->SetClass("away",!available);
        const bool known=available&&maxHp>0;
        auto* hpTrack=v.Get(Id("hp_track_",i));auto* hpFill=v.Get(Id("hp_fill_",i));
        LunaRmlSocial::Show(hpTrack,known);const int fill=known?Fill(hp,maxHp,95):0;
        LunaRmlSocial::Show(hpFill,fill>0);Px(hpFill,"width",fill);hpFill->SetClass("low",known&&Percent(hp,maxHp)<30);
        Text(v.Get(Id("hp_text_",i)),known?std::to_string(Clamp(hp,0,maxHp))+"/"+std::to_string(maxHp):state);
        auto* more=v.Get(Id("buff_more_",i));LunaRmlSocial::Show(more,buffs>MemberBuffs);
        Text(more,buffs>MemberBuffs?"+"+std::to_string(buffs-(MemberBuffs-1)):"");
        auto* empty=v.Get(Id("buff_empty_",i));LunaRmlSocial::Show(empty,buffs==0);
        Text(empty,available?"No active effects":state);
    }
    inline void Card(const View& v,bool compact,int side,const std::string& name,const std::string& money,bool locked,const char* state)
    {
        const Box b=TradeCard(compact,side);auto* card=v.Get(Id("card_",side));Place(card,b,1);card->SetClass("locked",locked);
        auto* n=v.Get(Id("name_",side));Place(n,{b.x+8,b.y+6,b.w-100,21});Text(n,name);
        auto* tag=v.Get(Id("state_",side));Place(tag,{b.x+b.w-88,b.y+6,80,19});tag->SetClass("locked",locked);Text(tag,state);
        auto* m=v.Get(Id("money_",side));Place(m,{b.x+8,b.y+127,side?b.w-16:b.w-114,25});Text(m,money);
    }
}
