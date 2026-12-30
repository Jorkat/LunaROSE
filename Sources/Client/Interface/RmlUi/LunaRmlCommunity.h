#pragma once
#include "LunaRmlCommunityLayout.h"
#include "LunaRmlSkill.h"
#include "LunaRmlCommunityFallback.h"

namespace LunaRmlCommunity
{
    using LunaRmlSkill::View;
    using LunaRmlSkill::Px;
    using LunaRmlSkill::Text;
    using LunaRmlSkill::Escape;
    using LunaRmlSkill::Id;
    using LunaRmlSkill::Show;

    inline const char* ContextName() { return "lunarose_community"; }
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
            OutputDebugStringA(("[LunaROSE Community] "+reason+"\n").c_str());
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
        for(const char* id:{"panel","close","empty","list_background","primary","secondary","tertiary",
            "scroll_up","scroll_down","scroll_track","scroll_thumb","tab_0","tab_1","tab_2"})
            if(!v.Get(id)) { missing=std::string("missing element ")+id;return false; }
        for(int i=0;i<Rows;++i)
            for(const char* prefix:{"row_","dot_","name_","meta_"})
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
                " is smaller than the community window (354x440).");
            return false;
        }
        if(!LunaRmlDx9::IsReady())
        { SetError("RmlUi DX9 is not ready.");return false; }

        v.context=Rml::GetContext(ContextName());
        if(!v.context)
        {
            v.context=Rml::CreateContext(ContextName(),Rml::Vector2i(w,h));
            if(!v.context) { SetError("Could not create community context.");return false; }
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

        const char* rml="3DDATA/UI/RML/community.rml";
        const bool haveRml=HasFile(rml);
        const bool haveCss=HasFile("3DDATA/UI/RCSS/community.rcss");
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
                OutputDebugStringA("[LunaROSE Community] Loaded editable community.rml.\n");
                return true;
            }
        }
        else
        {
            externalError="could not open";
            if(!haveRml) externalError+=" community.rml";
            if(!haveCss) externalError+=" community.rcss";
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
            OutputDebugStringA(("[LunaROSE Community] Embedded community window loaded; external: "+externalError+"\n").c_str());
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
        SetError("External community window: "+externalError+"; embedded community window: "+missing+".");
        return false;
    }
    inline void Place(Rml::Element* e,Box b,int border=0)
    { LunaRmlSkill::Place(e,{b.x,b.y,b.w,b.h},border); }
    inline void Button(Rml::Element* e,Box b,int action,int hover,int pressed,bool selected=false,bool enabled=true)
    { LunaRmlSkill::Button(e,{b.x,b.y,b.w,b.h},action,hover,pressed,selected,enabled); }
}
