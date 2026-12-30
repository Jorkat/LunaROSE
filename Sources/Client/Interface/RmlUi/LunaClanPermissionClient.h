#pragma once
#include "../../../Common/LunaClanPermissions.h"
namespace LunaClanPermissionClient
{
    namespace P=LunaClanPermissions;
    class Cache
    {
        P::Snapshot data_{};
        std::uint32_t clan_=0,last_=0,pendingAt_=0;
        bool sent_=false,pending_=false;
        int result_=P::Loaded;
    public:
        void SetClan(std::uint32_t clan){if(clan!=clan_){*this=Cache{};clan_=clan;}}
        void Reset(){*this=Cache{};}
        bool Ready()const{return data_.valid==1&&data_.clanId==clan_&&clan_!=0;}
        bool Pending()const{return pending_;}
        bool MayEdit(int rank)const{return rank==P::Master&&Ready()&&!pending_;}
        bool Allowed(int rank,int action)const{return clan_&&P::Allowed(data_,rank,action);}
        bool NeedQuery(std::uint32_t now)
        {
            if(pending_&&std::uint32_t(now-pendingAt_)>=5000u){pending_=false;result_=P::DatabaseError;sent_=false;}
            if(!clan_||pending_||(sent_&&std::uint32_t(now-last_)<5000u))return false;
            last_=now;sent_=true;return true;
        }
        void BeginSet(std::uint32_t now){pending_=true;pendingAt_=now;}
        void Apply(const P::Snapshot& s)
        {
            if(!clan_||s.clanId!=clan_||s.result>P::DatabaseError||s.valid>1)return;
            result_=s.result;if(s.result!=P::Loaded)pending_=false;
            if(s.valid)data_=s;
            else {data_={};}
        }
        const char* Status(int rank)const
        {
            if(pending_)return "Saving permissions...";
            if(result_==P::DatabaseError)return "Permission server unavailable. Retrying...";
            if(!Ready())return "Loading clan permissions...";
            if(result_==P::Denied)return "Permission change denied.";
            return rank==P::Master?"Click a checkbox to grant or revoke. Changes save instantly.":"Permissions are managed by your Clan Leader.";
        }
    };
    inline Cache& State(){static Cache state;return state;}
}
