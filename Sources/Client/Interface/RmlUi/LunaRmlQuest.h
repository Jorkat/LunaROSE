#pragma once
#include "LunaRmlQuestLayout.h"
#include "LunaRmlSkill.h"
#include "LunaRmlQuestFallback.h"

namespace LunaRmlQuest
{
    using LunaRmlSkill::View;
    using LunaRmlSkill::Px;
    using LunaRmlSkill::Text;
    using LunaRmlSkill::Escape;
    using LunaRmlSkill::Id;
    using LunaRmlSkill::Show;

    inline const char* ContextName() { return "lunarose_quest_journal"; }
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
            OutputDebugStringA(("[LunaROSE Quest] "+reason+"\n").c_str());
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
        for(const char* id:{"panel","close","total","empty","quest_title","detail","quest_description",
            "item_label","timer","timer_track","timer_fill","give_up",
            "list_up","list_down","list_track","list_thumb",
            "detail_up","detail_down","detail_track","detail_thumb"})
            if(!v.Get(id)) { missing=std::string("missing element ")+id;return false; }
        for(int i=0;i<Rows;++i)
            for(const char* prefix:{"row_","name_","icon_"})
            {
                const auto id=Id(prefix,i);
                if(!v.Get(id)) { missing="missing element "+id;return false; }
            }
        for(int i=0;i<ItemSlots;++i)
            for(const char* prefix:{"slot_","quantity_"})
            {
                const auto id=Id(prefix,i);
                if(!v.Get(id)) { missing="missing element "+id;return false; }
            }
        missing.clear();
        return true;
    }
    inline bool Ensure(int w,int h,View& v)
    {
        if(!Fits(w,h))
        {
            SetError("Screen size "+std::to_string(w)+"x"+std::to_string(h)+
                " is smaller than the quest journal (676x436).");
            return false;
        }
        if(!LunaRmlDx9::IsReady())
        { SetError("RmlUi DX9 is not ready.");return false; }

        v.context=Rml::GetContext(ContextName());
        if(!v.context)
        {
            v.context=Rml::CreateContext(ContextName(),Rml::Vector2i(w,h));
            if(!v.context) { SetError("Could not create quest context.");return false; }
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

        const char* rml="3DDATA/UI/RML/quest.rml";
        const bool haveRml=HasFile(rml);
        const bool haveCss=HasFile("3DDATA/UI/RCSS/quest.rcss");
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
                OutputDebugStringA("[LunaROSE Quest] Loaded editable quest.rml.\n");
                return true;
            }
        }
        else
        {
            externalError="could not open";
            if(!haveRml) externalError+=" quest.rml";
            if(!haveCss) externalError+=" quest.rcss";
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
            OutputDebugStringA(("[LunaROSE Quest] Embedded journal loaded; external: "+externalError+"\n").c_str());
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
        SetError("External journal: "+externalError+"; embedded journal: "+missing+".");
        return false;
    }
    inline void Place(Rml::Element* e,Box b,int border=0)
    { LunaRmlSkill::Place(e,{b.x,b.y,b.w,b.h},border); }
    inline void Button(Rml::Element* e,Box b,int action,int hover,int pressed,bool selected=false,bool enabled=true)
    { LunaRmlSkill::Button(e,{b.x,b.y,b.w,b.h},action,hover,pressed,selected,enabled); }
    inline Rml::String Description(const char* text)
    {
        // Escape the localized STB data before inserting markup. Preserve
        // both the legacy {BR} marker and ordinary CR/LF line breaks.
        const Rml::String raw=Escape(text);
        Rml::String out;
        for(size_t i=0;i<raw.size();++i)
        {
            if(raw.compare(i,4,"{BR}")==0)
            { out+="<br />";i+=3; }
            else if(raw[i]=='\r'||raw[i]=='\n')
            {
                if(raw[i]=='\r'&&i+1<raw.size()&&raw[i+1]=='\n') ++i;
                out+="<br />";
            }
            else out+=raw[i];
        }
        return out;
    }
}
