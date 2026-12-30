#pragma once
#include <cstdint>
#include <cstring>

namespace LunaClanMissionWire
{
    constexpr unsigned short RequestPacket=0x07f8, ReplyPacket=0x07f9;
    constexpr unsigned short InternalPacket=0x6fff;
    constexpr unsigned char GuildQueueCommand=0xf7, FundsRefresh=0x06;
    constexpr int MaxActive=64, PartCapacity=32;
    enum Action : std::uint8_t { Query=1, Activate=2, MonsterKilled=3, Donate=4 };
    enum Result : std::uint8_t { Ok=0, NotMaster=1, WrongGrade=2, AlreadyActive=3,
        Unsupported=4, DatabaseError=5, NotMember=6, LimitReached=7, InvalidMission=8,
        Insufficient=9, MissionChanged=10, ExcessAmount=11, Busy=12 };
#pragma pack(push,1)
    struct Request {
        std::uint8_t action; std::uint32_t token; std::int32_t missionId;
        std::int64_t amount, cycleId;
    };
    // GS-only: contributionResult/completed are set after zone-thread processing.
    struct Queued { Request request; std::uint32_t clanId, charId;
        std::uint8_t contributionResult, completed; };
    struct Entry {
        std::int32_t missionId; std::int64_t progress, goal, reward, cycleId;
        std::int32_t targetId; std::uint8_t missionType;
    };
    struct Reply {
        std::uint32_t token, clanId;
        std::uint8_t result, count, completed;
        std::int64_t funds;
        Entry entries[MaxActive];
    };
    // Fixed-size fragments fit the existing 2048-byte network packet.
    struct ReplyPart {
        std::uint32_t token, clanId;
        std::uint8_t result, count, completed, offset, total;
        std::int64_t funds;
        Entry entries[PartCapacity];
    };
#pragma pack(pop)
    static_assert(sizeof(Request)==25,"Mission request ABI");
    static_assert(sizeof(Queued)==35,"Mission queue ABI");
    static_assert(sizeof(Entry)==41,"Mission entry ABI");
    static_assert(sizeof(ReplyPart)+6<=2048,"Mission reply exceeds packet size");
    inline bool ValidRequest(const Request& req)
    {
        if(!req.token) return false;
        if(req.action==Query) return req.missionId==0&&req.amount==0&&req.cycleId==0;
        if(req.action==Activate) return req.missionId>0&&req.amount==0&&req.cycleId==0;
        return req.action==Donate&&req.missionId>0&&req.amount>0&&req.cycleId>0;
    }
    inline bool ValidEntry(const Entry& e)
    {
        return e.missionId>0&&e.progress>=0&&e.goal>0&&e.progress<e.goal&&e.reward>=0&&
            e.cycleId>0&&((e.missionType==2&&e.targetId==0)||
            ((e.missionType==1||e.missionType==3)&&e.targetId>0));
    }
    inline bool ValidReply(const Reply& reply)
    {
        if(!reply.token||!reply.clanId||reply.count>MaxActive||reply.result>Busy||
           reply.funds<0||reply.completed>1) return false;
        for(int i=0;i<reply.count;++i)
        {
            if(!ValidEntry(reply.entries[i])) return false;
            for(int j=0;j<i;++j)
                if(reply.entries[j].missionId==reply.entries[i].missionId||
                   reply.entries[j].cycleId==reply.entries[i].cycleId) return false;
        }
        return true;
    }
    inline ReplyPart Part(const Reply& reply,int offset)
    {
        ReplyPart p{};
        p.token=reply.token;p.clanId=reply.clanId;p.result=reply.result;
        p.completed=reply.completed;p.funds=reply.funds;p.total=reply.count;
        p.offset=static_cast<std::uint8_t>(offset);
        const int remaining=reply.count-offset;
        p.count=static_cast<std::uint8_t>(remaining<PartCapacity?remaining:PartCapacity);
        for(int i=0;i<p.count;++i) p.entries[i]=reply.entries[offset+i];
        return p;
    }
    inline bool ValidPart(const ReplyPart& p)
    {
        if(!p.token||!p.clanId||p.result>Busy||p.completed>1||p.funds<0||
           p.total>MaxActive||p.count>PartCapacity||p.offset>p.total||
           p.offset+p.count>p.total||(p.offset!=0&&p.offset!=PartCapacity)||
           p.count!=(p.total-p.offset<PartCapacity?p.total-p.offset:PartCapacity)) return false;
        for(int i=0;i<p.count;++i) if(!ValidEntry(p.entries[i])) return false;
        return true;
    }
}
