#pragma once
#include "LunaClanContribution.h"

// Read the committed values, not the delta carried in a notification. This
// makes concurrent awards from multiple game channels and duplicate notifications
// safe: the World Server always displays the latest database state.
template<class SQL>
static bool LunaRefreshClanContribution(CClan* clan, SQL* sql)
{
    if (!clan || !sql) return false;
    if (!sql->QuerySQL(
        "SELECT ISNULL(c.intPOINT,0), RTRIM(m.txtCharNAME), ISNULL(m.intPOINT,0) "
        "FROM dbo.tblWS_CLAN c LEFT JOIN dbo.tblWS_ClanCHAR m ON m.intClanID=c.intID "
        "WHERE c.intID=%d", (int)clan->m_dwClanID) || sql->GetColumnCNT()!=3)
        return false;

    bool found=false, changed=false;
    clan->Lock();
    while (sql->GetNextRECORD())
    {
        found=true;
        const int points=sql->GetInteger(0);
        if (clan->m_iClanSCORE!=points)
        {
            clan->m_iClanSCORE=points;
            changed=true;
        }
        char* name=sql->GetStrPTR(1);
        if (!name || !*name) continue;
        const int contribution=sql->GetInteger(2);
        for (auto* node=clan->m_ListUSER.GetHeadNode(); node; node=node->GetNext())
        {
            CClanUSER& member=node->m_VALUE;
            if (strcmpi(member.m_Name.Get(),name)!=0) continue;
            if (member.m_iContribute!=contribution)
            {
                member.m_iContribute=contribution;
                clan->Send_MemberSTATUS(&member,LunaClanContribution::MemberPoints);
                changed=true;
            }
            break;
        }
    }
    clan->Unlock();

    // Send_UpdateInfo copies each member's contribution into the online user
    // and propagates tag_MY_CLAN to their Game Server as well as their client.
    if (found && changed) clan->Send_UpdateInfo();
    return found;
}
