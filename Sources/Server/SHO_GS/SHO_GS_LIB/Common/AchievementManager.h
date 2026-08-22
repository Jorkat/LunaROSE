#ifndef __ACHIEVEMENT_MANAGER_H
#define __ACHIEVEMENT_MANAGER_H

#include <vector>
#include <string>

enum eAchievementConditionType
{
	ACHIEVEMENT_CONDITION_UNKNOWN = 0,
	ACHIEVEMENT_CONDITION_AND,
	ACHIEVEMENT_CONDITION_OR,
	ACHIEVEMENT_CONDITION_NOT,
	ACHIEVEMENT_CONDITION_MULTIPLE,
	ACHIEVEMENT_CONDITION_STAT,
	ACHIEVEMENT_CONDITION_CLAN_GRADE,
	ACHIEVEMENT_CONDITION_ZONE,
	ACHIEVEMENT_CONDITION_KILL,
	ACHIEVEMENT_CONDITION_ITEM
};

struct SAchievementCondition
{
	int iType;

	// Used by stat.
	int iStatID;
	BYTE btOperator;
	int iValue;

	// Used by MULTIPLE.
	int iCount;

	// Used by clan grade.
	int iClanGrade;

	// Used by zone.
	int iZoneID;

	// Used by kill.
	int iKillID;
	int iKillQuantity;

	// Used by item.
	int iItemType;
	int iItemID;
	int iItemQuantity;

	std::vector<SAchievementCondition*> Children;

	SAchievementCondition()
		: iType(ACHIEVEMENT_CONDITION_UNKNOWN),
		iStatID(0),
		btOperator(0),
		iValue(0),
		iCount(0),
		iClanGrade(0),
		iZoneID(0),
		iKillID(0),
		iKillQuantity(0),
		iItemType(0),
		iItemID(0),
		iItemQuantity(0)
	{
	}
};

struct SAchievementDefinition
{
	int iID;
	int iRewardTitleID;
	int iGameScore;
	int iIconID;
	int iIconModule;

	std::string strCategory;
	std::string strName;
	std::string strDescription;
	std::string strLockedDescription;

	SAchievementCondition* pRootCondition;

	SAchievementDefinition()
		: iID(0),
		iRewardTitleID(0),
		iGameScore(0),
		iIconID(0),
		iIconModule(0),
		pRootCondition(NULL)
	{
	}
};

class classUSER;

class CAchievementManager
{
private:
	std::vector<SAchievementDefinition> m_Achievements;

private:
	void FreeCondition(
		SAchievementCondition* pCondition
	);

	void FreeAchievements();

	bool EvaluateCondition(
		classUSER* pUSER,
		const SAchievementCondition* pCondition
	) const;

public:
	CAchievementManager();
	~CAchievementManager();

	bool LoadFromXML(
		const char* pszFileName
	);

	void CheckAchievements(
		classUSER* pUSER,
		bool bShowPopup
	);

	void OnMonsterKilled(
		classUSER* pUSER,
		int iMonsterID
	);

	int GetAchievementCount() const
	{
		return (int)m_Achievements.size();
	}

	const SAchievementDefinition*
		FindAchievementByID(
			int iAchievementID
		) const;
};

extern CAchievementManager
g_AchievementManager;

#endif