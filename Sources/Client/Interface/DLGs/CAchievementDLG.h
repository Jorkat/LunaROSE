#ifndef _CACHIEVEMENTDLG_H_
#define _CACHIEVEMENTDLG_H_

#if _MSC_VER > 1000
#pragma once
#endif

#include "TDialog.h"
#include "IScrollModel.h"

#include <vector>
#include <string>
class CTEditBox;


struct SAchievementData
{
	int iID;
	int iCategory;

	int iCurrent;
	int iRequired;

	bool bCompleted;

	int iRewardTitleID;

	int iGameScore;

	int iIconModule;
	int iIconID;

	std::string strTitle;
	std::string strDescription;
	std::string strLockedDescription;
	std::string strRewardTitle;

	SAchievementData()
	{
		iID = 0;
		iCategory = 0;

		iCurrent = 0;
		iRequired = 1;

		bCompleted = false;

		iRewardTitleID = 0;

		iGameScore = 0;

		iIconModule = 0;
		iIconID = 0;
	}
};


//-------------------------------------------------------------------------------------------------

class CAchievementScrollModel
	: public IScrollModel
{
private:
	int m_iValue;
	int m_iExtent;
	int m_iMaximum;
	int m_iMinimum;

	RECT m_rcWindow;

public:
	CAchievementScrollModel()
		: m_iValue(0),
		m_iExtent(5),
		m_iMaximum(0),
		m_iMinimum(0)
	{
		::SetRectEmpty(
			&m_rcWindow
		);
	}

	virtual int GetValue()
	{
		return m_iValue;
	}

	virtual int GetExtent()
	{
		return m_iExtent;
	}

	virtual int GetMaximum()
	{
		return m_iMaximum;
	}

	virtual int GetMinimum()
	{
		return m_iMinimum;
	}

	virtual void SetValue(
		int iValue
	)
	{
		int iMaximumValue =
			m_iMaximum -
			m_iExtent;

		if (iMaximumValue < 0)
			iMaximumValue = 0;

		if (iValue < m_iMinimum)
			iValue = m_iMinimum;

		if (iValue > iMaximumValue)
			iValue = iMaximumValue;

		m_iValue =
			iValue;
	}

	virtual void SetExtent(
		int iExtent
	)
	{
		if (iExtent < 1)
			iExtent = 1;

		m_iExtent =
			iExtent;

		SetValue(
			m_iValue
		);
	}

	virtual void SetMaximum(
		int iMaximum
	)
	{
		if (iMaximum < 0)
			iMaximum = 0;

		m_iMaximum =
			iMaximum;

		SetValue(
			m_iValue
		);
	}

	virtual void SetMinimum(
		int iMinimum
	)
	{
		m_iMinimum =
			iMinimum;

		SetValue(
			m_iValue
		);
	}

	virtual RECT GetWindowRect()
	{
		return m_rcWindow;
	}

	virtual bool IsLastItemDrawn()
	{
		return
			m_iValue +
			m_iExtent >=
			m_iMaximum;
	}

	void SetWindowRect(
		const RECT& rcWindow
	)
	{
		m_rcWindow =
			rcWindow;
	}
};


//-------------------------------------------------------------------------------------------------

class CAchievementDlg;


struct SPendingAchievementProgress
{
	int iCurrent;

	bool bCompleted;
	bool bShowPopup;

	SPendingAchievementProgress()
	{
		iCurrent = 0;

		bCompleted = false;
		bShowPopup = false;
	}
};


void StorePendingAchievementProgress(
	int iAchievementID,
	int iCurrent,
	bool bCompleted,
	bool bShowPopup
);


void ApplyPendingAchievementProgress(
	CAchievementDlg* pAchievementDlg
);


bool HasPendingAchievementPopup();


//-------------------------------------------------------------------------------------------------

class CAchievementDlg
	: public CTDialog
{
public:
	CAchievementDlg();

	virtual ~CAchievementDlg();


	CAchievementScrollModel
		m_AchievementScrollModel;


	bool m_bScrollModelConnected;


	virtual unsigned int Process(
		UINT uiMsg,
		WPARAM wParam,
		LPARAM lParam
	);


	void UpdateAchievementProgress(
		int iAchievementID,
		int iCurrent,
		bool bCompleted
	);


	void ShowCompletionPopup(
		int iAchievementID
	);


	void EnsureAchievementsLoaded();


	virtual void Draw();
    virtual void Update(POINT mouse);

	virtual void Show();

	virtual void Hide();


	enum
	{
		IID_BTN_CLOSE = 10,

		IID_BTN_ALL = 20,
		IID_BTN_GENERAL = 21,
		IID_BTN_CLAN = 22,
		IID_BTN_EVENTS = 23,
		IID_BTN_MONSTERS = 24,
		IID_BTN_QUESTS = 25,
		IID_BTN_TRANSPORT = 26,

		IID_SCROLLBAR_ACHIEVEMENTS = 30,
		IID_SCROLLBOX_ACHIEVEMENTS = 31
	};


	enum eACHIEVEMENT_CATEGORY
	{
		ACH_CATEGORY_ALL = 0,

		ACH_CATEGORY_GENERAL,
		ACH_CATEGORY_CLAN,
		ACH_CATEGORY_EVENTS,
		ACH_CATEGORY_MONSTERS,
		ACH_CATEGORY_QUESTS,
		ACH_CATEGORY_TRANSPORT
	};


protected:
	bool On_LButtonUP(
		unsigned int uiControlID
	);


	void DrawAchievementList();

	void DrawAchievements();


private:
    bool RmlPrepare();
    bool RmlDraw();
    void RmlRestore();
    void RmlSync();
    void RmlPositionSearch();
    void RmlMove(int x,int y);
    std::vector<int> RmlEntries(bool status) const;
    int RmlHit(POINT mouse);
    unsigned RmlProcess(UINT msg,WPARAM wp,LPARAM lp);

    CTEditBox* m_rmlSearch=nullptr;
    bool m_rmlActive=false;
    int m_rmlOldWidth=0,m_rmlOldHeight=0;
    int m_rmlFilter=0,m_rmlOffset=0,m_rmlSelected=0,m_rmlDetailId=0;
    int m_rmlPressed=0,m_rmlHover=0,m_rmlGrab=0,m_rmlPressedId=0;
    POINT m_rmlDrag={0,0};
    std::string m_rmlQuery;

    bool LoadAchievementsFromXML();


	int ParseCategory(
		const std::string& strCategory
	) const;


	void UpdateAchievementScrollModel();

	int GetVisibleAchievementCount() const;

	void ResetAchievementScroll();


	int m_iSelectedCategory;

	bool m_bAchievementsLoaded;


	std::vector<SAchievementData>
		m_Achievements;
};


#endif