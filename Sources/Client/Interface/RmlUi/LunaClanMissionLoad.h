#pragma once
#include "LunaRmlFile.h"
#include "../../../Common/LunaClanMissions.h"
#include <cstdio>

namespace LunaClanMissionLoad
{
    // Use LunaROSE's existing LRFS-aware RmlUi asset reader, which uses
    // an independent trigger-VFS object and Seek/Tell (not GetSize).
    // No implicit default missions or disk bypass: the installed STB is
    // always the definition source.
    inline bool Load()
    {
        auto& catalogue=LunaClanMissions::Definitions();
        if(catalogue.IsLoaded()) return true;
        auto* files=LunaRmlFile::GetInterface();
        if(!files) return catalogue.Fail("Clan mission file system is unavailable.");
        const auto handle=files->Open("3DDATA/STB/LIST_CLAN_MISSION.STB");
        if(!handle) return catalogue.Fail("Cannot open 3DDATA/STB/LIST_CLAN_MISSION.STB.");
        struct Close
        {
            Rml::FileInterface* files;
            Rml::FileHandle handle;
            ~Close(){files->Close(handle);}
        } close{files,handle};
        if(!files->Seek(handle,0,SEEK_END))
            return catalogue.Fail("Cannot seek within LIST_CLAN_MISSION.STB.");
        const auto size=files->Tell(handle);
        if(!size||size>LunaClanMissions::Catalog::MaxFileSize)
            return catalogue.Fail("Invalid LIST_CLAN_MISSION.STB file size.");
        if(!files->Seek(handle,0,SEEK_SET))
            return catalogue.Fail("Cannot rewind LIST_CLAN_MISSION.STB.");
        std::vector<unsigned char> bytes(size);
        if(files->Read(bytes.data(),bytes.size(),handle)!=bytes.size())
            return catalogue.Fail("Short read of LIST_CLAN_MISSION.STB.");
        return catalogue.LoadBytes(bytes);
    }

    // Startup can precede VFS availability; retry only while the user is
    // in the Missions tab and only until a valid catalogue has loaded.
    inline bool EnsureLoaded(std::uint32_t now)
    {
        if(LunaClanMissions::Definitions().IsLoaded()) return true;
        static bool attempted=false;
        static std::uint32_t last=0;
        if(!attempted||now-last>=5000u)
        {
            attempted=true;last=now;
            return Load();
        }
        return false;
    }
}
