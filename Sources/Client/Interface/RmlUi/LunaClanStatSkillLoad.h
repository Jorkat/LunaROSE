#pragma once
#include "LunaRmlFile.h"
#include "../../../Common/LunaClanStatSkills.h"
#include <cstdio>
namespace LunaClanStatSkillLoad
{
    inline bool EnsureLoaded(std::uint32_t now)
    {
        using namespace LunaClanStatSkills;
        auto& cat=Definitions();
        if(cat.IsLoaded())return true;
        static bool attempted=false;static std::uint32_t last=0;
        if(attempted&&now-last<5000)return false;
        attempted=true;last=now;
        auto* files=LunaRmlFile::GetInterface();
        if(!files)return cat.Fail("Clan skill file system unavailable.");
        auto h=files->Open("3DDATA/STB/LIST_CLAN_SKILLS.STB");
        if(!h)return cat.Fail("Cannot open LIST_CLAN_SKILLS.STB.");
        struct Closing{Rml::FileInterface* f;Rml::FileHandle h;~Closing(){f->Close(h);}} closing{files,h};
        if(!files->Seek(h,0,SEEK_END))return cat.Fail("Cannot seek STB.");
        const auto size=files->Tell(h);
        if(!size||size>Catalog::MaxFileSize||!files->Seek(h,0,SEEK_SET))return cat.Fail("Invalid STB size.");
        std::vector<unsigned char> bytes(size);
        if(files->Read(bytes.data(),size,h)!=size)return cat.Fail("Short STB read.");
        return cat.LoadBytes(bytes);
    }
}
