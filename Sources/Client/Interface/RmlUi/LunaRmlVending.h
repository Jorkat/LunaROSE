#pragma once
#include "LunaRmlVendingLayout.h"
#include "LunaRmlVendingFallback.h"
#include "LunaRmlSkill.h"

namespace LunaRmlVending
{
    using LunaRmlSkill::View;
    using LunaRmlSkill::Px;
    using LunaRmlSkill::Text;
    using LunaRmlSkill::Show;
    inline std::string Id(int i){return "slot_"+std::to_string(i);}
    inline const char* Key(Kind k){return k==Owner?"lunarose_vending_owner":k==Visitor?"lunarose_vending_visitor":"lunarose_vending_goods";}
    inline bool Bind(const View& v,Kind k)
    {
        if(!v.document)return false;
        for(const char* id:{"panel","caption","close","divider"})if(!v.Get(id))return false;
        if(k==Goods)
        {
            for(const char* id:{"goods_slot","goods_item","price_label","price","quantity_label","quantity","cancel","confirm"})
                if(!v.Get(id))return false;
        }
        else
        {
            for(const char* id:{"status","name_label","name_field","name_text","sale","buy","grid","hint","order","offline","toggle"})
                if(!v.Get(id))return false;
            for(int i=0;i<Slots;++i)if(!v.Get(Id(i)))return false;
        }
        return true;
    }
    inline bool Current(Kind k,View& v)
    {
        v.context=nullptr;v.document=nullptr;
        if(!LunaRmlDx9::IsReady())return false;
        v.context=Rml::GetContext(Key(k));if(!v.context)return false;
        v.document=v.context->GetDocument(0);return LunaRmlVending::Bind(v,k);
    }
    inline bool HasFile(const char* path)
    {auto* f=Rml::GetFileInterface();if(!f)return false;const auto h=f->Open(path);if(!h)return false;f->Close(h);return true;}
    inline void Reset(View& v){if(v.document){v.context->UnloadDocument(v.document);v.document=nullptr;v.context->Update();}}
    inline bool Ensure(Kind k,int sw,int sh,View& v)
    {
        if(!Fits(k,sw,sh)||!LunaRmlDx9::IsReady())return false;
        if(Current(k,v))return true;
        if(!v.context)v.context=Rml::CreateContext(Key(k),Rml::Vector2i(sw,sh));
        if(!v.context)return false;
        static bool failed[3]={};static DWORD failTime[3]={};const int i=int(k);
        if(failed[i]&&GetTickCount()-failTime[i]<1500)return false;
        Reset(v);const char* path=k==Goods?"3DDATA/UI/RML/vending_goods.rml":"3DDATA/UI/RML/vending.rml";
        const bool theme=HasFile("3DDATA/UI/RCSS/theme.rcss");
        if(theme&&HasFile(path)&&HasFile("3DDATA/UI/RCSS/vending.rcss"))
        {
            v.document=v.context->LoadDocument(path);
            if(LunaRmlVending::Bind(v,k)){v.document->Show();failed[i]=false;return true;}
        }
        Reset(v);auto markup=k==Goods?GoodsFallback():ShopFallback();
        if(!theme)
        {
            const std::string link="<link type=\"text/rcss\" href=\"../RCSS/theme.rcss\" />";
            const auto pos=markup.find(link);if(pos!=std::string::npos)markup.erase(pos,link.size());
        }
        v.document=v.context->LoadDocumentFromMemory(markup,path);
        if(LunaRmlVending::Bind(v,k)){v.document->Show();failed[i]=false;return true;}
        Reset(v);failed[i]=true;failTime[i]=GetTickCount();return false;
    }
    inline void Place(Rml::Element* e,Box b,int border=0)
    {Px(e,"left",b.x-1);Px(e,"top",b.y-1);Px(e,"width",b.w-2*border);Px(e,"height",b.h-2*border);}
    inline void Button(Rml::Element* e,Box b,int hit,const Chrome& c,bool enabled=true,bool selected=false)
    {
        Place(e,b,1);Px(e,"line-height",b.h-2);
        e->SetClass("selected",selected);e->SetClass("hover",enabled&&c.hover==hit);
        e->SetClass("pressed",enabled&&c.hover==hit&&c.pressed==hit);e->SetClass("disabled",!enabled);
    }
    inline void Position(const View& v,Kind k,const Chrome& c,POINT pos,const std::string& caption)
    {
        auto* panel=v.Get("panel");Px(panel,"left",pos.x);Px(panel,"top",pos.y);Px(panel,"width",Width(k)-2);Px(panel,"height",Height(k)-2);
        Px(v.Get("divider"),"width",Width(k)-24);Text(v.Get("caption"),caption);
        Button(v.Get("close"),CloseBox(k),Close,c);
    }
    struct ShopInfo{int sell=0,buy=0,wishes=0;bool opened=false,selected=false,exhibition=false,focus=false;};
    inline void Shop(const View& v,Kind k,const Chrome& c,POINT pos,int tab,const ShopInfo& info,const char* title)
    {
        const bool own=k==Owner;
        Position(v,k,c,pos,"Vending Shop");
        auto* status=v.Get("status");Place(status,{216,11,91,20});LunaRmlVending::Show(status,own);
        Text(status,info.opened?"OPEN":"CLOSED");status->SetClass("open",info.opened);
        auto* label=v.Get("name_label");Place(label,{12,42,324,18});Text(label,own?"Shop name":"Shop");
        LunaRmlVending::Show(v.Get("name_field"),own);
        Place(v.Get("name_field"),NameBox,1);v.Get("name_field")->SetClass("focused",info.focus&&!info.opened);
        v.Get("name_field")->SetClass("locked",info.opened);
        LunaRmlVending::Show(v.Get("name_text"),!own||info.opened);
        Place(v.Get("name_text"),own?Box{20,63,306,25}:Box{12,59,324,40});
        Text(v.Get("name_text"),LunaRmlSkill::Escape(title&&*title?title:"Personal Shop"));
        Button(v.Get("sale"),SaleBox,Sale,c,true,tab==0);Button(v.Get("buy"),BuyBox,Buy,c,true,tab==1);
        Text(v.Get("sale"),std::string(own?"Sale":"For sale")+"  "+std::to_string(info.sell)+"/30");
        Text(v.Get("buy"),std::string(own?"Buy":"Buying")+"  "+std::to_string(info.buy)+"/30");
        Place(v.Get("grid"),GridBox,1);
        auto* hint=v.Get("hint");LunaRmlVending::Show(v.Get("order"),own&&tab==1);
        LunaRmlVending::Show(v.Get("offline"),own);LunaRmlVending::Show(v.Get("toggle"),own);
        Place(hint,{13,385,own&&tab==1?154:322,28});
        if(own)
        {
            const bool any=info.sell>0||info.buy>0;
            const std::string message=info.opened?"Stop vending to edit items.":tab==0?"Drag items from your inventory to list them for sale.":
                info.selected?(info.exhibition?"Selected: active order":"Selected: wishlist item"):(std::to_string(info.wishes)+" wish items. Green = buy order.");
            Text(hint,message);
            Button(v.Get("order"),OrderBox,Order,c,OwnerEnabled(Order,info.opened,any,info.selected));
            Text(v.Get("order"),info.exhibition?"Remove buy order":"Add buy order");
            Button(v.Get("offline"),OfflineBox,Offline,c,OwnerEnabled(Offline,info.opened,any,info.selected));
            Button(v.Get("toggle"),ToggleBox,Toggle,c,OwnerEnabled(Toggle,info.opened,any,info.selected));
            auto* toggle=v.Get("toggle");toggle->SetClass("primary",!info.opened);toggle->SetClass("danger",info.opened);
            Text(toggle,info.opened?"Stop vending":"Start vending");
        }
        else Text(hint,tab==0?"Drag an item to your inventory to buy it.":"Drag an item from your inventory here to sell it.");
    }
    inline void Slot(const View& v,int i,bool filled,bool selected,bool order,bool hover)
    {
        auto* e=v.Get(Id(i));Place(e,SlotBox(i),1);e->SetClass("filled",filled);
        e->SetClass("selected",selected);e->SetClass("order",order);e->SetClass("hover",hover);
    }
    inline void GoodsStyle(const View& v,const Chrome& c,POINT pos,bool buy,const char* name,bool priceFocus,bool qtyFocus)
    {
        Position(v,Goods,c,pos,buy?"Buy order":"List item for sale");
        Place(v.Get("goods_slot"),{GoodsIcon.x-2,GoodsIcon.y-2,44,44},1);
        Place(v.Get("goods_item"),{68,49,258,41});Text(v.Get("goods_item"),LunaRmlSkill::Escape(name&&*name?name:"Item"));
        Place(v.Get("price_label"),{12,104,314,18});Place(v.Get("quantity_label"),{12,162,314,18});
        Place(v.Get("price"),GoodsPriceBox,1);Place(v.Get("quantity"),GoodsQuantityBox,1);
        v.Get("price")->SetClass("focused",priceFocus);v.Get("quantity")->SetClass("focused",qtyFocus);
        Button(v.Get("cancel"),GoodsCancelBox,Close,c);Button(v.Get("confirm"),GoodsConfirmBox,Confirm,c);
        Text(v.Get("confirm"),buy?"Add buy order":"Add to sale");
    }
}
