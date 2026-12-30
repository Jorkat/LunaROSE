#pragma once
#include <cstdint>
#include <cstring>
#include "LunaClanStatBonuses.h"
namespace LunaClanStatSkillWire
{
    constexpr unsigned short RequestPacket=0x07fa,ReplyPacket=0x07fb,BonusPacket=0x07fc,InternalPacket=0x6ffe;
    constexpr unsigned char GuildQueueCommand=0xf8;
    constexpr int MaxSkills=64,HistoryRows=8;
    enum Action:std::uint8_t { Query=1,Buy=2,Donate=3,Refresh=4 };
    enum Result:std::uint8_t { Ok,NotMaster,AlreadyOwned,Insufficient,Invalid,NotMember,DatabaseError,Busy,Changed,Upgraded };
#pragma pack(push,1)
    struct Request{std::uint8_t action;std::uint32_t token;std::int32_t root,page,row;std::int64_t amount;};
    struct Queued{Request request;std::uint32_t clanId,charId;std::uint8_t contributionResult;};
    struct BonusUpdate{std::uint32_t clanId;LunaClanStatBonus::Rates rates;};
    struct Skill{std::int32_t root,row;std::int64_t progress;};
    struct History{std::int32_t root,row;std::uint8_t event;std::int64_t amount;char actor[48],date[20];};
    struct Reply{
        std::uint32_t token,clanId;
        std::uint8_t result,count,historyCount;
        std::int64_t funds;
        std::int32_t page,totalHistory;
        Skill skills[MaxSkills];History history[HistoryRows];
    };
#pragma pack(pop)
    static_assert(sizeof(Request)==25&&sizeof(Queued)==34&&sizeof(BonusUpdate)==12,"Clan skill ABI");
    static_assert(sizeof(Reply)+6<=2048,"Clan stat skill packet too large");
    inline bool Valid(const Request& r)
    {return r.token&&r.page>=0&&r.page<=1000000&&
        ((r.action==Query&&r.root==0&&r.row==0&&r.amount==0)||
         (r.action==Buy&&r.root>0&&r.row==0&&r.amount==0)||
         (r.action==Donate&&r.root>0&&r.row>0&&r.amount>0&&r.amount<=2147483647LL));}
    inline bool Valid(const Reply& r)
    {
        if(!r.token||!r.clanId||r.result>Upgraded||r.count>MaxSkills||r.historyCount>HistoryRows||
           r.funds<0||r.page<0||r.page>1000000||r.totalHistory<0)return false;
        for(int i=0;i<r.count;++i)
        {
            const auto& s=r.skills[i];if(s.root<=0||s.row<=0||s.progress<0)return false;
            for(int j=0;j<i;++j)if(r.skills[j].root==s.root)return false;
        }
        for(int i=0;i<r.historyCount;++i)
        {
            const auto& h=r.history[i];
            if(h.root<=0||h.row<=0||(h.event!=1&&h.event!=2)||h.amount<=0||!std::memchr(h.actor,0,sizeof(h.actor))||
               !std::memchr(h.date,0,sizeof(h.date)))return false;
        }
        return true;
    }
}
