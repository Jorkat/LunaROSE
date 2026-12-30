#pragma once
#include "LunaRmlShopLayout.h"
#include "LunaRmlShopFallback.h"
#include "LunaRmlNpcLayout.h"
#include "LunaRmlSkill.h"

namespace LunaRmlShop
{
    using LunaRmlSkill::View;
    using LunaRmlSkill::Px;
    using LunaRmlSkill::Text;
    using LunaRmlSkill::Escape;
    using LunaRmlSkill::Show;

    inline std::string Id(const char* prefix,int i) { return std::string(prefix)+std::to_string(i); }
    inline bool Bind(const View& v,bool deal)
    {
        if(!v.document) return false;
        for(const char* id:{"panel","caption","close","divider"})
            if(!v.Get(id)) return false;
        if(deal)
        {
            for(const char* id:{"buy_label","sell_label","buy_box","sell_box","buy_total","sell_total","buy_currency","sell_currency","summary_divider","net_label","net_total","confirm"})
                if(!v.Get(id)) return false;
            for(int i=0;i<DealSlots;++i) if(!v.Get(Id("buy_",i))||!v.Get(Id("sell_",i))) return false;
        }
        else
        {
            if(!v.Get("role")||!v.Get("name")) return false;
            for(int i=0;i<Tabs;++i) if(!v.Get(Id("tab_",i))) return false;
            for(int i=0;i<ShopSlots;++i) if(!v.Get(Id("slot_",i))) return false;
        }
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
    inline bool Ensure(bool deal,int sw,int sh,View& v)
    {
        v.context=nullptr;v.document=nullptr;
        if(!Fits(sw,sh)||!LunaRmlDx9::IsReady()) return false;
        const char* key=deal?"lunarose_npc_exchange":"lunarose_npc_shop";
        const char* path=deal?"3DDATA/UI/RML/npc_exchange.rml":"3DDATA/UI/RML/npc_shop.rml";
        v.context=Rml::GetContext(key);
        if(!v.context) v.context=Rml::CreateContext(key,Rml::Vector2i(sw,sh));
        if(!v.context) return false;
        v.document=v.context->GetDocument(0);
        if(LunaRmlShop::Bind(v,deal)) return true;
        static bool failed[2]={};static DWORD failedAt[2]={};
        const int index=deal?1:0;
        if(failed[index]&&GetTickCount()-failedAt[index]<1500) return false;
        Reset(v);
        const bool theme=HasFile("3DDATA/UI/RCSS/theme.rcss");
        if(theme&&HasFile(path)&&HasFile("3DDATA/UI/RCSS/npc_shop.rcss"))
        {
            v.document=v.context->LoadDocument(path);
            if(LunaRmlShop::Bind(v,deal)) { v.document->Show();failed[index]=false;return true; }
        }
        Reset(v);
        std::string markup=deal?DealFallback():ShopFallback();
        if(!theme)
        {
            const std::string link="<link type=\"text/rcss\" href=\"../RCSS/theme.rcss\" />";
            const size_t i=markup.find(link);
            if(i!=std::string::npos) markup.erase(i,link.size());
        }
        v.document=v.context->LoadDocumentFromMemory(markup,path);
        if(LunaRmlShop::Bind(v,deal))
        {
            v.document->Show();failed[index]=false;
            OutputDebugStringA("[LunaROSE Shop] Loaded embedded NPC shop/exchange.\n");
            return true;
        }
        Reset(v);failed[index]=true;failedAt[index]=GetTickCount();
        OutputDebugStringA("[LunaROSE Shop] Rml unavailable; using legacy NPC shop/exchange.\n");
        return false;
    }
    inline bool EnsurePair(bool deal,int sw,int sh,View& view)
    {
        // Never mix a newly sized shop with a legacy exchange if loading fails.
        View other;
        return Ensure(deal,sw,sh,view)&&Ensure(!deal,sw,sh,other);
    }
    inline void Place(Rml::Element* e,Box b,int border=0)
    {
        Px(e,"left",b.x-1);Px(e,"top",b.y-1);
        Px(e,"width",b.w-2*border);Px(e,"height",b.h-2*border);
    }
    inline void Button(Rml::Element* e,Box b,int action,int hover,int pressed,bool selected=false,bool enabled=true)
    {
        Place(e,b,1);Px(e,"line-height",b.h-2);
        e->SetClass("is-active",selected);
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
    inline void Position(const View& v,int x,int y,bool deal,int hover,int pressed)
    {
        Px(v.Get("panel"),"left",x);Px(v.Get("panel"),"top",y);
        Button(v.Get("close"),CloseBox(deal),Close,hover,pressed);
    }
    inline void Merchant(const View& v,const char* full)
    {
        auto name=LunaRmlNpc::SplitName(full?full:"");
        if(name.person.empty()) name.person="NPC";
        Text(v.Get("role"),Escape(name.role.c_str()));
        LunaRmlShop::Show(v.Get("role"),!name.role.empty());
        Text(v.Get("name"),Escape(name.person.c_str()));
        v.Get("name")->SetClass("no-role",name.role.empty());
    }
    inline void Totals(const View& v,bool unionStore,const std::string& buy,const std::string& sell,
        const std::string& net,const Balance& balance)
    {
        Text(v.Get("buy_currency"),unionStore?"Union Points":"Zulie");
        Text(v.Get("sell_currency"),"Zulie");
        Text(v.Get("buy_total"),buy);Text(v.Get("sell_total"),sell);
        LunaRmlShop::Show(v.Get("net_label"),!unionStore);
        LunaRmlShop::Show(v.Get("net_total"),!unionStore);
        LunaRmlShop::Show(v.Get("summary_divider"),!unionStore);
        Text(v.Get("net_label"),balance.label);
        Text(v.Get("net_total"),net+" Zulie");
        v.Get("net_total")->SetClass("receive",std::string(balance.label)=="You receive");
    }
}
