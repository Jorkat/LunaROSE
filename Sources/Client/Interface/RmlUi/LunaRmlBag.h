#pragma once
#include "LunaRmlBagLayout.h"
#include "LunaRmlBagFallback.h"
#include "LunaRmlSkill.h"

namespace LunaRmlBag
{
    using LunaRmlSkill::View;
    using LunaRmlSkill::Px;
    using LunaRmlSkill::Text;
    using LunaRmlSkill::Show;

    inline std::wstring Fold(const std::string& text)
    {
        if(text.empty())return {};
        const UINT configured=CTControlMgr::GetInstance()->GetCodePage();
        const UINT cp=configured?configured:GetACP();
        const int n=MultiByteToWideChar(cp,0,text.data(),static_cast<int>(text.size()),nullptr,0);
        if(n<=0)return {};
        std::wstring wide(n,L'\0');
        if(MultiByteToWideChar(cp,0,text.data(),static_cast<int>(text.size()),&wide[0],n)!=n)return {};
        CharLowerBuffW(&wide[0],static_cast<DWORD>(wide.size()));return wide;
    }
    inline std::wstring Query(const std::string& raw)
    {
        auto q=Fold(raw);const auto a=q.find_first_not_of(L" \t\r\n");
        return a==std::wstring::npos?std::wstring():q.substr(a,q.find_last_not_of(L" \t\r\n")-a+1);
    }
    inline std::string Id(const char* prefix,int i){return std::string(prefix)+std::to_string(i);}
    inline bool Bind(const View& v)
    {
        if(!v.document)return false;
        for(const char* id:{"panel","caption","close","divider","search","placeholder","clear","grid","empty","count","range","up","down","track","thumb"})
            if(!v.Get(id))return false;
        for(int i=0;i<Slots;++i)if(!v.Get(Id("tile_",i))||!v.Get(Id("qty_",i)))return false;
        return true;
    }
    inline bool Current(View& v)
    {
        v.context=nullptr;v.document=nullptr;
        if(!LunaRmlDx9::IsReady())return false;
        v.context=Rml::GetContext("lunarose_bag_preview");
        if(!v.context)return false;
        v.document=v.context->GetDocument(0);return LunaRmlBag::Bind(v);
    }
    inline bool HasFile(const char* path)
    {
        auto* f=Rml::GetFileInterface();if(!f)return false;
        auto h=f->Open(path);if(!h)return false;f->Close(h);return true;
    }
    inline void Reset(View& v){if(v.document){v.context->UnloadDocument(v.document);v.document=nullptr;v.context->Update();}}
    inline bool Ensure(int sw,int sh,View& v)
    {
        if(!Fits(sw,sh)||!LunaRmlDx9::IsReady())return false;
        if(Current(v))return true;
        if(!v.context)v.context=Rml::CreateContext("lunarose_bag_preview",Rml::Vector2i(sw,sh));
        if(!v.context)return false;
        static bool failed=false;static DWORD failTime=0;
        if(failed&&GetTickCount()-failTime<1500)return false;
        Reset(v);const char* path="3DDATA/UI/RML/bag_preview.rml";
        const bool theme=HasFile("3DDATA/UI/RCSS/theme.rcss");
        if(theme&&HasFile(path)&&HasFile("3DDATA/UI/RCSS/bag_preview.rcss"))
        {
            v.document=v.context->LoadDocument(path);
            if(LunaRmlBag::Bind(v)){v.document->Show();failed=false;return true;}
        }
        Reset(v);auto markup=FallbackDocument();
        if(!theme)
        {
            const std::string link="<link type=\"text/rcss\" href=\"../RCSS/theme.rcss\" />";
            const auto pos=markup.find(link);if(pos!=std::string::npos)markup.erase(pos,link.size());
        }
        v.document=v.context->LoadDocumentFromMemory(markup,path);
        if(LunaRmlBag::Bind(v)){v.document->Show();failed=false;return true;}
        Reset(v);failed=true;failTime=GetTickCount();return false;
    }
    inline void Place(Rml::Element* e,Box b,int border=0)
    {Px(e,"left",b.x-1);Px(e,"top",b.y-1);Px(e,"width",b.w-2*border);Px(e,"height",b.h-2*border);}
    inline void Button(Rml::Element* e,Box b,int action,const State& s,bool enabled=true)
    {
        Place(e,b,1);Px(e,"line-height",b.h-2);e->SetClass("hover",enabled&&s.hover==action);
        e->SetClass("pressed",enabled&&s.hover==action&&s.pressed==action);e->SetClass("disabled",!enabled);
    }
    inline void Style(const View& v,const State& s,const std::vector<Reward>& list,const std::string& title,POINT pos,bool focus)
    {
        const auto& l=s.layout;auto* panel=v.Get("panel");
        Px(panel,"left",pos.x);Px(panel,"top",pos.y);Px(panel,"width",l.w-2);Px(panel,"height",l.h-2);
        Place(v.Get("caption"),l.Caption());Text(v.Get("caption"),LunaRmlSkill::Escape(title.c_str()));
        Button(v.Get("close"),l.CloseBox(),Close,s);
        Place(v.Get("divider"),{12,51,l.w-24,1});
        Place(v.Get("search"),l.SearchBox(),1);v.Get("search")->SetClass("focused",focus);
        LunaRmlBag::Show(v.Get("placeholder"),!focus&&s.query.empty());
        Button(v.Get("clear"),l.ClearBox(),Clear,s,!s.query.empty());
        Place(v.Get("grid"),l.Grid(),1);
        const bool scrolling=s.Max()>0;
        for(const char* id:{"up","down","track","thumb"})LunaRmlBag::Show(v.Get(id),scrolling);
        if(scrolling)
        {
            Button(v.Get("up"),l.UpBox(),Up,s,s.first>0);
            Button(v.Get("down"),l.DownBox(),Down,s,s.first<s.Max());
            Place(v.Get("track"),l.TrackBox(),1);Place(v.Get("thumb"),l.ThumbBox(s.first,s.Max()),1);
            v.Get("thumb")->SetClass("hover",s.hover==Thumb);v.Get("thumb")->SetClass("pressed",s.pressed==Thumb);
        }
        const int total=int(list.size()),found=int(s.matches.size()),start=s.first*l.cols;
        std::string count=std::to_string(total)+(total==1?" item in bag":" items in bag");
        Place(v.Get("count"),{13,l.h-29,l.w-155,22});Text(v.Get("count"),count);
        Place(v.Get("range"),{l.w-150,l.h-29,137,22});
        const int end=Clamp(start+l.Capacity(),0,found);
        Text(v.Get("range"),found==0?"0 shown":std::to_string(start+1)+"-"+std::to_string(end)+" / "+std::to_string(found));
        auto* empty=v.Get("empty");Place(empty,{20,120,l.w-45,44});LunaRmlBag::Show(empty,found==0);
        Text(empty,total==0?"No items available.":"No matching items.");
        for(int i=0;i<Slots;++i)
        {
            auto* tile=v.Get(Id("tile_",i));auto* quantity=v.Get(Id("qty_",i));const int index=s.Index(i);
            LunaRmlBag::Show(tile,index>=0);LunaRmlBag::Show(quantity,index>=0&&list[index].quantity>1);
            if(index<0)continue;
            Place(tile,l.Tile(i),1);tile->SetClass("hover",s.hover==ItemBase+i);
            Place(quantity,l.Quantity(i));Text(quantity,"x"+std::to_string(list[index].quantity));
        }
    }
}
