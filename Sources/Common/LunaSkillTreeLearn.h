#pragma once

// Include after the project's normal STB, skill and packet declarations.
// Client -> game server only. 0x07b0 is the existing server -> client learn
// reply in the other direction. Reuse the packed level-up request payload
// with an impossible skill-slot marker; no packet-union changes required.
namespace LunaSkillTreeLearn
{
    constexpr unsigned short Request = 0x07b0;
    constexpr unsigned char Marker = 0xff;

    inline bool Valid(int id)
    { return id > 0 && id < g_SkillList.Get_SkillCNT() && id <= 32767; }

    inline bool RegularPage(int id)
    { return Valid(id) && (SKILL_TAB_TYPE(id)==1 || SKILL_TAB_TYPE(id)==2); }

    inline bool ClassSet(int id)
    {
        if (!Valid(id)) return false;
        const int c=SKILL_AVAILBLE_CLASS_SET(id);
        return c>0 && c<g_TblClass.m_nDataCnt && g_TblClass.m_ppVALUE;
    }

    inline bool Family(int id,int family)
    {
        if (!ClassSet(id) || family<1 || family>4) return false;
        const int c=SKILL_AVAILBLE_CLASS_SET(id);
        for (int i=0;i<CLASS_INCLUDE_JOB_CNT;++i)
        {
            const int job=CLASS_INCLUDE_JOB(c,i);
            if (!job) break;
            if (job/100==family) return true;
        }
        return false;
    }

    inline bool Job(int id,int actualJob)
    {
        if (!ClassSet(id) || actualJob<=0) return false;
        const int c=SKILL_AVAILBLE_CLASS_SET(id);
        for (int i=0;i<CLASS_INCLUDE_JOB_CNT;++i)
        {
            const int job=CLASS_INCLUDE_JOB(c,i);
            if (!job) break;
            if (job==actualJob) return true;
        }
        return false;
    }

    inline bool Base(int id)
    { return RegularPage(id) && SKILL_1LEV_INDEX(id)==id && SKILL_LEVEL(id)==1; }

    inline bool SafeRequirements(int id)
    {
        if (!RegularPage(id)) return false;
        const int c=SKILL_AVAILBLE_CLASS_SET(id);
        if (c<0 || c>=g_TblClass.m_nDataCnt || !g_TblClass.m_ppVALUE) return false;
        for (int i=0;i<SKILL_NEED_SKILL_CNT;++i)
        {
            const int need=SKILL_NEED_SKILL_INDEX(id,i);
            if (need && (!Valid(need) || SKILL_TAB_TYPE(need)<0 ||
                SKILL_TAB_TYPE(need)>=MAX_LEARNED_SKILL_CNT/MAX_LEARNED_SKILL_PER_PAGE))
                return false;
        }
        for (int i=0;i<SKILL_NEED_ABILITY_TYPE_CNT;++i)
        {
            const int type=SKILL_NEED_ABILITY_TYPE(id,i);
            if (type<0 || type>=AT_MAX) return false;
        }
        return true;
    }

    // Only ordinary class skills already obtainable via a learn-skill item.
    // Quest rewards, unrestricted beginner/GM skills and union skills are
    // deliberately not grantable by this new endpoint.
    inline bool Purchasable(int id)
    {
        if (!Base(id) || !ClassSet(id) || !SafeRequirements(id) ||
            SKILL_NEED_LEVELUPPOINT(id)<=0 || !g_TblUSEITEM.m_ppDATA)
            return false;
        bool classFamily=false;
        for (int f=1;f<=4;++f) if (Family(id,f)) classFamily=true;
        if (!classFamily) return false;
        for (int u=0;u<SKILL_AVAILBLE_UNION_CNT;++u)
            if (SKILL_AVAILBLE_UNION(id,u)!=0) return false;
        for (int i=1;i<g_TblUSEITEM.m_nDataCnt;++i)
            if (ITEM_TYPE(ITEM_TYPE_USE,i)==USE_ITEM_SKILL_LEARN &&
                USEITEM_SCROLL_LEARN_SKILL(i)==id) return true;
        return false;
    }
}
