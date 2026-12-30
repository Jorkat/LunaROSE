#pragma once
#include <cstdint>
namespace LunaClanPermissions
{
    enum Action { Invite=0, Kick, Promote, Demote, EditText, ChangeMark, StartMission, BuySkill, Count };
    constexpr unsigned char QueryCommand=0x10, SetCommand=0x11, SnapshotResult=0x77;
    enum Result { Loaded=0, Saved=1, Denied=2, DatabaseError=3 };
    constexpr int Master=6, FirstRank=1, LastRank=5;
    constexpr int Bit(int action) { return action>=0&&action<Count?1<<action:0; }
    inline bool CanTarget(int actor,int target,int action)
    {
        if(actor<FirstRank||actor>Master||target<0||target>=actor)return false;
        if(action==Promote)return target+1<actor; // never create a peer or a Master
        if(action==Demote)return target>0;
        return action==Kick;
    }
#pragma pack(push,1)
    struct Snapshot
    {
        std::uint32_t clanId;
        std::uint8_t masks[5];
        std::uint8_t result;
        std::uint8_t valid;
    };
#pragma pack(pop)
    static_assert(sizeof(Snapshot)==11,"Clan permission wire layout");
    inline bool Allowed(const Snapshot& s,int rank,int action)
    {
        const int bit=Bit(action);
        return bit && (rank==Master||(s.valid==1&&rank>=FirstRank&&rank<=LastRank&&(s.masks[rank-1]&bit)!=0));
    }
}
