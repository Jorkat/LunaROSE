#ifndef __C_TARGET_MONSTER_DLG_H__
#define __C_TARGET_MONSTER_DLG_H__

#include "TDialog.h"

class CObjCHAR;

class CTargetMonsterDlg : public CTDialog
{
public:
	CTargetMonsterDlg();
	virtual ~CTargetMonsterDlg();

	virtual void Draw();
	virtual UINT Process(
		UINT uiMsg,
		WPARAM wParam,
		LPARAM lParam
	);

private:
	CObjCHAR* GetTargetMonster() const;

	void DrawMonsterName(
		CObjCHAR* pMonster,
		int iCenterX,
		int iDrawY
	);

	void DrawMonsterHP(
		CObjCHAR* pMonster,
		int iCenterX,
		int iDrawY
	);

	void DrawMonsterStatusIcons(
		CObjCHAR* pMonster,
		int iCenterX,
		int iDrawY
	);
};

#endif