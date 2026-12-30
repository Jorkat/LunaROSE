#pragma once
#include "LunaRmlStorageLayout.h"
#include "LunaRmlStorageFallback.h"
#include "LunaRmlSkill.h"

namespace LunaRmlStorage
{
    using LunaRmlSkill::View;
    using LunaRmlSkill::Px;
    using LunaRmlSkill::Text;
    using LunaRmlSkill::Escape;
    using LunaRmlSkill::Show;

    inline std::string Id(const char* prefix,int i) { return std::string(prefix)+std::to_string(i); }
    inline bool Bind(const View& v,bool money)
    {
        if(!v.document) return false;
        for(const char* id:{"panel","caption","divider"}) if(!v.Get(id)) return false;
        if(money)
        {
            for(const char* id:{"available_label","available_value","amount_label","amount_field","cancel","ok"})
                if(!v.Get(id)) return false;
        }
        else
        {
            for(const char* id:{"owner","close","account","donate","page_status","prev","next","donate_usage","hover_fill","footer_divider","balance","balance_label","balance_value","deposit","withdraw"})
                if(!v.Get(id)) return false;
            for(int i=0;i<Pages;++i) if(!v.Get(Id("page_",i))) return false;
            for(int i=0;i<Slots;++i) if(!v.Get(Id("slot_",i))) return false;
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
    inline bool Ensure(bool money,int sw,int sh,View& v)
    {
        v.context=nullptr;v.document=nullptr;
        if(!Fits(money,sw,sh)||!LunaRmlDx9::IsReady()) return false;
        const char* key=money?"lunarose_storage_money":"lunarose_storage";
        const char* path=money?"3DDATA/UI/RML/storage_money.rml":"3DDATA/UI/RML/storage.rml";
        v.context=Rml::GetContext(key);
        if(!v.context) v.context=Rml::CreateContext(key,Rml::Vector2i(sw,sh));
        if(!v.context) return false;
        v.document=v.context->GetDocument(0);
        if(LunaRmlStorage::Bind(v,money)) return true;
        static bool failed[2]={};static DWORD failedAt[2]={};
        const int index=money?1:0;
        if(failed[index]&&GetTickCount()-failedAt[index]<1500) return false;
        Reset(v);
        const bool theme=HasFile("3DDATA/UI/RCSS/theme.rcss");
        if(theme&&HasFile(path)&&HasFile("3DDATA/UI/RCSS/storage.rcss"))
        {
            v.document=v.context->LoadDocument(path);
            if(LunaRmlStorage::Bind(v,money)) { v.document->Show();failed[index]=false;return true; }
        }
        Reset(v);
        std::string markup=money?MoneyFallback():StorageFallback();
        if(!theme)
        {
            const std::string link="<link type=\"text/rcss\" href=\"../RCSS/theme.rcss\" />";
            const size_t i=markup.find(link);
            if(i!=std::string::npos) markup.erase(i,link.size());
        }
        v.document=v.context->LoadDocumentFromMemory(markup,path);
        if(LunaRmlStorage::Bind(v,money))
        {
            v.document->Show();failed[index]=false;
            OutputDebugStringA("[LunaROSE Storage] Loaded embedded storage UI.\n");
            return true;
        }
        Reset(v);failed[index]=true;failedAt[index]=GetTickCount();
        OutputDebugStringA("[LunaROSE Storage] Rml unavailable; using legacy storage UI.\n");
        return false;
    }
    inline void Place(Rml::Element* e,Box b,int border=0)
    {
        Px(e,"left",b.x-1);Px(e,"top",b.y-1);
        Px(e,"width",b.w-2*border);Px(e,"height",b.h-2*border);
    }
    inline void ButtonState(Rml::Element* e,Box b,bool hover,bool pressed,bool selected=false,bool enabled=true)
    {
        Place(e,b,1);Px(e,"line-height",b.h-2);
        e->SetClass("is-active",selected);
        e->SetClass("is-hover",enabled&&hover);
        e->SetClass("is-pressed",enabled&&pressed);
        e->SetClass("is-disabled",!enabled);
    }
    inline void Button(Rml::Element* e,Box b,int action,int hover,int pressed,bool selected=false,bool enabled=true)
    { ButtonState(e,b,hover==action,pressed==action&&hover==action,selected,enabled); }
    inline void Slot(Rml::Element* e,int x,int y,bool filled,bool hover)
    {
        Place(e,{x-1,y-1,Icon+2,Icon+2},1);
        e->SetClass("is-filled",filled);
        e->SetClass("is-hover",hover);
    }
    inline void Position(const View& v,int x,int y)
    { Px(v.Get("panel"),"left",x);Px(v.Get("panel"),"top",y); }
    inline void PagesStyle(const View& v,bool premium,int page,int used,int hover,int pressed)
    {
        Button(v.Get("account"),AccountBox,Account,hover,pressed,!premium);
        Button(v.Get("donate"),DonateBox,Donate,hover,pressed,premium);
        Text(v.Get("page_status"),premium?"1 page":("Page "+std::to_string(page+1)+" / "+std::to_string(Pages)));
        LunaRmlStorage::Show(v.Get("prev"),!premium);
        LunaRmlStorage::Show(v.Get("next"),!premium);
        Button(v.Get("prev"),PrevBox,Prev,hover,pressed,false,Enabled(Prev,premium,page));
        Button(v.Get("next"),NextBox,Next,hover,pressed,false,Enabled(Next,premium,page));
        for(int i=0;i<Pages;++i)
        {
            auto* e=v.Get(Id("page_",i));
            LunaRmlStorage::Show(e,!premium);
            Button(e,PageBox(i),PageFirst+i,hover,pressed,page==i);
        }
        LunaRmlStorage::Show(v.Get("donate_usage"),premium);
        Text(v.Get("donate_usage"),std::to_string(used)+" / "+std::to_string(Slots)+" slots used");
    }
}
