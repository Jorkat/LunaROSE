#include "stdafx.h"
#include "CTargetMonsterDlg.h"

#include "../../Game.h"
#include "../../Object.h"

#include "../CNameBox.h"
#include "../CTDrawImpl.h"
#include "../IO_ImageRes.h"

#include "../../../TGameCtrl/ResourceMgr.h"

namespace
{
	const int TARGET_MONSTER_WIDTH = 220;
	const int TARGET_MONSTER_BAR_HEIGHT = 16;

	const int TARGET_MONSTER_TOP = 55;
	const int TARGET_MONSTER_NAME_Y = 0;
	const int TARGET_MONSTER_HP_Y = 18;
	const int TARGET_MONSTER_STATUS_Y = 38;
}

CTargetMonsterDlg::CTargetMonsterDlg()
{
}

CTargetMonsterDlg::~CTargetMonsterDlg()
{
}

UINT CTargetMonsterDlg::Process(
	UINT uiMsg,
	WPARAM wParam,
	LPARAM lParam
)
{
	// Deze interface is alleen visueel en ontvangt geen input.
	return 0;
}

void CTargetMonsterDlg::Draw()
{
	CTDialog::Draw();
}