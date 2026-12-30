#pragma once
#include "../../../Common/LunaClanStatBonuses.h"
#include <map>
#include <mutex>
namespace LunaClanStatRateCache
{
    struct Entry {
        LunaClanStatBonus::Rates rates{};
        std::uint32_t requested=0,loaded=0;
        bool pending=false,ready=false,dirty=false;
    };
    inline std::mutex& Mutex(){static std::mutex m;return m;}
    inline std::map<std::uint32_t,Entry>& Entries(){static std::map<std::uint32_t,Entry> m;return m;}
    // Zone thread schedules one request per clan, even with multiple members online.
    inline bool Request(std::uint32_t clan,std::uint32_t now)
    {
        if(!clan)return false;
        std::lock_guard<std::mutex> lock(Mutex());auto& entries=Entries();
        // Reclaim stale inactive cache entries.
        if(entries.size()>256){
            for(auto it=entries.begin();it!=entries.end();)
                if(now-it->second.requested>120000)it=entries.erase(it);else ++it;
        }
        auto& e=entries[clan];
        if(e.pending&&now-e.requested<8000)return false;
        if(!e.pending&&e.ready&&!e.dirty&&now-e.loaded<4000)return false;
        if(e.requested&&now-e.requested<1000)return false;
        e.requested=now;e.pending=true;e.dirty=false;return true;
    }
    inline void Publish(std::uint32_t clan,std::uint32_t now,const LunaClanStatBonus::Rates& rates,bool ok)
    {
        std::lock_guard<std::mutex> lock(Mutex());auto& e=Entries()[clan];
        e.pending=false;e.ready=ok;e.loaded=now;e.rates=ok?rates:LunaClanStatBonus::Rates{};
    }
    inline void Invalidate(std::uint32_t clan)
    {
        std::lock_guard<std::mutex> lock(Mutex());auto& e=Entries()[clan];e.dirty=true;e.requested=0;e.pending=false;
    }
    inline LunaClanStatBonus::Rates Read(std::uint32_t clan,std::uint32_t now)
    {
        if(!clan)return {};
        std::lock_guard<std::mutex> lock(Mutex());auto it=Entries().find(clan);
        return it!=Entries().end()&&it->second.ready&&now-it->second.loaded<15000?it->second.rates:LunaClanStatBonus::Rates{};
    }
}
