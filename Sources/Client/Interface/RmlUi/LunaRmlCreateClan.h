#pragma once
#include "LunaRmlCreateClanLayout.h"
#include "LunaRmlCreateClanFallback.h"
#include "LunaRmlSkill.h"

namespace LunaRmlCreateClan
{
    using LunaRmlSkill::View;
    using LunaRmlSkill::Text;
    using LunaRmlSkill::Px;
    using LunaRmlSkill::Show;

    inline std::string Key(int layer,const char* suffix)
    {return std::string(layer==Symbol?"symbol_":"back_")+suffix;}
    inline std::string TileId(int layer,int i)
    {return Key(layer,std::to_string(i).c_str());}
    inline bool Bind(const View& v)
    {
        if(!v.document)return false;
        for(const char* id:{"panel","caption","close","divider","name_label","name_field","name_hint",
            "slogan_label","slogan_field","slogan_hint","preview_card","preview_label","preview_slot",
            "random","footer_line","require_label","level","money","cancel","confirm"})
            if(!v.Get(id))return false;
        for(int layer=0;layer<2;++layer)
        {
            for(const char* suffix:{"label","grid","prev","page","next"})
                if(!v.Get(Key(layer,suffix)))return false;
            for(int i=0;i<PerPage;++i)if(!v.Get(TileId(layer,i)))return false;
        }
        return true;
    }
    inline bool Current(View& v)
    {
        v.context=nullptr;v.document=nullptr;
        if(!LunaRmlDx9::IsReady())return false;
        v.context=Rml::GetContext("lunarose_create_clan");
        if(!v.context)return false;
        v.document=v.context->GetDocument(0);
        return LunaRmlCreateClan::Bind(v);
    }
    inline bool HasFile(const char* path)
    {auto* f=Rml::GetFileInterface();if(!f)return false;const auto h=f->Open(path);if(!h)return false;f->Close(h);return true;}
    inline void Reset(View& v)
    {if(v.document){v.context->UnloadDocument(v.document);v.document=nullptr;v.context->Update();}}
    inline bool Ensure(int sw,int sh,View& v)
    {
        if(!Fits(sw,sh)||!LunaRmlDx9::IsReady())return false;
        if(Current(v))return true;
        if(!v.context)v.context=Rml::CreateContext("lunarose_create_clan",Rml::Vector2i(sw,sh));
        if(!v.context)return false;
        static bool failed=false;static DWORD failTime=0;
        if(failed&&GetTickCount()-failTime<1500)return false;
        const char* path="3DDATA/UI/RML/create_clan.rml";
        const bool theme=HasFile("3DDATA/UI/RCSS/theme.rcss");
        Reset(v);
        if(theme&&HasFile(path)&&HasFile("3DDATA/UI/RCSS/create_clan.rcss"))
        {
            v.document=v.context->LoadDocument(path);
            if(LunaRmlCreateClan::Bind(v)){v.document->Show();failed=false;return true;}
        }
        Reset(v);
        std::string markup=FallbackDocument();
        if(!theme)
        {
            const std::string link="<link type=\"text/rcss\" href=\"../RCSS/theme.rcss\" />";
            const auto i=markup.find(link);if(i!=std::string::npos)markup.erase(i,link.size());
        }
        v.document=v.context->LoadDocumentFromMemory(markup,path);
        if(LunaRmlCreateClan::Bind(v)){v.document->Show();failed=false;return true;}
        Reset(v);failed=true;failTime=GetTickCount();return false;
    }
    inline bool CanUse()
    {View v;return Fits(::getScreenWidth(),::getScreenHeight())&&Current(v);}
    inline void Place(Rml::Element* e,Box b,int border=0)
    {Px(e,"left",b.x-1);Px(e,"top",b.y-1);Px(e,"width",b.w-2*border);Px(e,"height",b.h-2*border);}
    inline void Button(Rml::Element* e,Box b,int action,const State& s)
    {
        Place(e,b,1);Px(e,"line-height",b.h-2);
        const bool enabled=Enabled(s,action);
        e->SetClass("hover",enabled&&s.hover==action);
        e->SetClass("pressed",enabled&&s.hover==action&&s.pressed==action);
        e->SetClass("disabled",!enabled);
    }
    inline void Requirement(Rml::Element* e,bool met)
    {e->SetClass("met",met);e->SetClass("unmet",!met);}
    inline void DrawView(const View& v,const State& s,POINT pos,int symbol,int back,
        bool nameFocus,bool sloganFocus,bool nameEmpty,bool sloganEmpty,bool levelMet,bool moneyMet)
    {
        auto* panel=v.Get("panel");
        Px(panel,"left",pos.x);Px(panel,"top",pos.y);Px(panel,"width",Width-2);Px(panel,"height",Height-2);
        Place(v.Get("divider"),{12,37,516,1});
        Button(v.Get("close"),CloseBox,Close,s);
        Place(v.Get("name_label"),{12,46,348,18});Place(v.Get("name_field"),NameBox,1);
        Place(v.Get("name_hint"),{20,70,330,18});Show(v.Get("name_hint"),nameEmpty&&!nameFocus);
        Place(v.Get("slogan_label"),{12,100,348,18});Place(v.Get("slogan_field"),SloganBox,1);
        Place(v.Get("slogan_hint"),{20,124,330,18});Show(v.Get("slogan_hint"),sloganEmpty&&!sloganFocus);
        v.Get("name_field")->SetClass("focused",nameFocus);
        v.Get("slogan_field")->SetClass("focused",sloganFocus);
        Place(v.Get("preview_card"),PreviewCard,1);Place(v.Get("preview_label"),{376,50,152,18});
        Place(v.Get("preview_slot"),PreviewBox,1);Button(v.Get("random"),RandomBox,Randomize,s);
        for(int layer=0;layer<2;++layer)
        {
            const int selected=layer==Symbol?symbol:back;
            Place(v.Get(Key(layer,"label")),{GridX(layer),198,248,20});
            const auto grid=GridBox(layer);
            Place(v.Get(Key(layer,"grid")),{grid.x-3,grid.y-3,grid.w+6,grid.h+6},1);
            for(int i=0;i<PerPage;++i)
            {
                const int id=IdAt(s.count[layer],s.page[layer],i);
                auto* e=v.Get(TileId(layer,i));Place(e,TileBox(layer,i),1);
                e->SetClass("filled",id!=0);e->SetClass("selected",id!=0&&id==selected);
                e->SetClass("hover",id!=0&&s.hover==CellAction(layer,i));
            }
            Button(v.Get(Key(layer,"prev")),PrevBox(layer),layer==Symbol?SymbolPrev:BackPrev,s);
            Button(v.Get(Key(layer,"next")),NextBox(layer),layer==Symbol?SymbolNext:BackNext,s);
            auto* page=v.Get(Key(layer,"page"));Place(page,PageBox(layer));Text(page,PageText(s.count[layer],s.page[layer]));
        }
        Place(v.Get("footer_line"),{12,382,516,1});
        Place(v.Get("require_label"),{12,389,286,18});
        Place(v.Get("level"),{12,408,94,18});Requirement(v.Get("level"),levelMet);
        Place(v.Get("money"),{114,408,176,18});Requirement(v.Get("money"),moneyMet);
        Button(v.Get("cancel"),CancelBox,Cancel,s);Button(v.Get("confirm"),ConfirmBox,Confirm,s);
    }
}
