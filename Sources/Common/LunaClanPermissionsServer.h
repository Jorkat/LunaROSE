#pragma once
#include "LunaClanPermissions.h"
#include <map>
#include <cstdio>

namespace LunaClanPermissionServer
{
    namespace P=LunaClanPermissions;
    // Do not trust a cached rank, a client-supplied member id, or UI state.
    template<class SQL,class User>
    bool Allowed(SQL* sql,User* user,int action,int* actualRank=nullptr)
    {
        if(!user||!user->GetClanID()||!user->m_dwDBID||!P::Bit(action))return false;
        if(!sql->QuerySQL("SELECT c.intPOS,dbo.lr_ClanRankHasPermission(c.intClanID,c.intPOS,%d) "
            "FROM dbo.tblWS_ClanCHAR c JOIN dbo.tblGS_AVATAR a ON a.txtNAME=c.txtCharNAME "
            "WHERE c.intClanID=%d AND a.intCharID=%d",P::Bit(action),(int)user->GetClanID(),(int)user->m_dwDBID)
            ||sql->GetColumnCNT()!=2||!sql->GetNextRECORD())return false;
        if(actualRank)*actualRank=sql->GetInteger(0);
        return sql->GetInteger(1)==1;
    }
    template<class SQL,class User>
    bool TargetAllowed(SQL* sql,User* user,CClan* clan,const char* name,int action)
    {
        int rank=-1;
        if(!clan||!name||!user||!strcmpi(user->Get_NAME(),name)||!Allowed(sql,user,action,&rank))return false;
        bool allowed=false;
        clan->Lock();
        for(auto* n=clan->m_ListUSER.GetHeadNode();n;n=n->GetNext())
            if(!strcmpi(n->m_VALUE.m_Name.Get(),name))
            {allowed=P::CanTarget(rank,n->m_VALUE.m_iPosition,action);break;}
        clan->Unlock();
        return allowed;
    }
    template<class SQL,class User>
    P::Snapshot Read(SQL* sql,User* user,unsigned char status)
    {
        P::Snapshot s{};s.clanId=user?user->GetClanID():0;s.result=P::DatabaseError;
        if(!s.clanId||!user->m_dwDBID)return s;
        if(!sql->QuerySQL("SELECT ISNULL(p.JuniorMask,0),ISNULL(p.SeniorMask,0),ISNULL(p.LanderMask,0),"
            "ISNULL(p.CommanderMask,0),ISNULL(p.SubMasterMask,1) "
            "FROM dbo.tblWS_ClanCHAR c JOIN dbo.tblGS_AVATAR a ON a.txtNAME=c.txtCharNAME "
            "LEFT JOIN dbo.lr_ClanRankPermissions p ON p.ClanID=c.intClanID "
            "WHERE c.intClanID=%d AND a.intCharID=%d",(int)s.clanId,(int)user->m_dwDBID)
            ||sql->GetColumnCNT()!=5||!sql->GetNextRECORD())return s;
        for(int i=0;i<5;++i){const int v=sql->GetInteger(i);if(v<0||v>255)return s;s.masks[i]=(unsigned char)v;}
        s.valid=1;s.result=status;return s;
    }
    template<class User>
    void Send(User* user,CClan* clan,const P::Snapshot& snapshot,bool all)
    {
        auto* packet=Packet_AllocNLock();if(!packet)return;
        packet->m_HEADER.m_wType=WSV_CLAN_COMMAND;
        packet->m_HEADER.m_nSize=sizeof(wsv_CLAN_COMMAND);
        packet->m_wsv_CLAN_COMMAND.m_btRESULT=P::SnapshotResult;
        P::Snapshot copy=snapshot;packet->AppendData(&copy,sizeof(copy));
        if(all&&clan)clan->SendPacketToMEMBER(packet);
        else if(user)user->SendPacket(packet);
        Packet_ReleaseNUnlock(packet);
    }
    // Existing invite replies contain an inviter name, not a server nonce.
    // Bind acceptance to a real, unexpired server-issued invitation.
    struct Invitation{DWORD inviter,clan,when;};
    inline std::map<DWORD,Invitation>& Invitations(){static std::map<DWORD,Invitation> entries;return entries;}
    template<class User>
    void Remember(User* inviter,User* target)
    {
        const DWORD now=GetTickCount();auto& entries=Invitations();
        for(auto i=entries.begin();i!=entries.end();)
            if(DWORD(now-i->second.when)>60000u)i=entries.erase(i);else ++i;
        if(entries.size()>=4096)entries.erase(entries.begin());
        entries[target->m_dwDBID]={inviter->m_dwDBID,inviter->GetClanID(),now};
    }
    template<class User>
    bool Consume(User* inviter,User* target)
    {
        if(!inviter||!target)return false;
        auto& entries=Invitations();auto i=entries.find(target->m_dwDBID);
        if(i==entries.end()||i->second.inviter!=inviter->m_dwDBID)return false;
        const auto info=i->second;entries.erase(i);
        return info.clan==inviter->GetClanID()&&DWORD(GetTickCount()-info.when)<=60000u;
    }
}
