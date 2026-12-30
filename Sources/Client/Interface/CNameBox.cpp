#include "stdafx.h"
#include "CNameBox.h"
#include "..\\Game.h"
#include "CTDrawImpl.h"
#include "IO_ImageRes.h"
#include "../../TGameCtrl/ResourceMgr.h"
#include "../Object.h"
#include "../JCommandState.h"
#include "../CClientStorage.h"
#include "../GameData/CParty.h"
#include "CClanMarkUserDefined.h"
#include "ClanMarkManager.h"
#include "CClanMarkView.h"
#include "CToolTipMgr.h"
#include "../System/CGame.h"

#include "RmlUi/LunaRmlPlayerHud.h"
#include "RmlUi/LunaRmlTargetHp.h"




///이름 표시에 사용되는 칼라
const D3DCOLOR	g_dwVioletName = D3DCOLOR_ARGB(255, 224, 149, 255);
const D3DCOLOR	g_dwPinkName = D3DCOLOR_ARGB(255, 255, 136, 200);
const D3DCOLOR	g_dwRedName = D3DCOLOR_ARGB(255, 255, 113, 107);
const D3DCOLOR	g_dwOrangeName = D3DCOLOR_ARGB(255, 255, 166, 107);
const D3DCOLOR	g_dwYellowName = D3DCOLOR_ARGB(255, 255, 228, 122);
const D3DCOLOR	g_dwGreenName = D3DCOLOR_ARGB(255, 150, 255, 122);
const D3DCOLOR	g_dwBlueName = D3DCOLOR_ARGB(255, 137, 243, 255);
const D3DCOLOR	g_dwLightBlueName = D3DCOLOR_ARGB(255, 202, 243, 255);
const D3DCOLOR	g_dwGrayName = D3DCOLOR_ARGB(255, 217, 217, 217);


const float PLAYER_NAMEPLATE_RAISE = 15.0f;



/// 클랜 레벨에 따른 표시 색상을 구하는 함수
inline DWORD GetClanNameColor(int iClanLevel)
{
	switch (iClanLevel)
	{
	case 1: return g_dwBlueName;
	case 2: return g_dwGreenName;
	case 3: return g_dwYellowName;
	case 4: return g_dwOrangeName;
	case 5: return g_dwRedName;
	case 6: return g_dwPinkName;
	case 7: return g_dwVioletName;
	default:
		break;
	}
	return g_dwGrayName;
}


D3DCOLOR g_dwNameColor[] = {
						g_dwRedName,
						g_dwYellowName,
						g_dwGreenName,
						g_dwBlueName,
						g_dwVioletName,
						g_dwGrayName
};


CNameBox::CNameBox()
{

}

CNameBox::~CNameBox()
{

}


void CNameBox::Draw(float x, float y, float z)
{
	// Transform
	D3DXMATRIX mat;
	D3DXMatrixTranslation(&mat, x - NAMEBOX_WIDTH / 2, y - NAMEBOX_HEIGHT, z);

	::setTransformSprite(mat);

	RECT rt = { 2, 2, NAMEBOX_WIDTH, NAMEBOX_HEIGHT / 2 };

	/// guild name
	if (m_strGuildName != "")
		::drawFont(g_GameDATA.m_hFONT[FONT_SMALL_BOLD], true, &rt, g_dwYELLOW, DT_LEFT, (char*)m_strGuildName.c_str());

	/// name
	SetRect(&rt, 2, NAMEBOX_WIDTH, NAMEBOX_HEIGHT / 2, NAMEBOX_HEIGHT / 2);
	::drawFont(g_GameDATA.m_hFONT[FONT_NORMAL], true, &rt, g_dwWHITE, DT_LEFT, (char*)m_strName.c_str());

}

#include "../IO_Terrain.h"
#include <it_mgr.h>
/// @bug name 가 NULL 일때는 안그리게 했다. 이건?
void CNameBox::Draw(CObjCHAR* pCharOBJ, float x, float y, float z)
{
	assert(pCharOBJ);
	if (pCharOBJ == NULL)
		return;

	char* pName = pCharOBJ->Get_NAME();

	if (pName == NULL)
		return;

	if (g_GameDATA.m_bFilmingMode)
		return;

	//---------------------------------------------------------------------------------
	/// 투명이나 위장상태일때는 아이디표시를 하지 않는다.
	//---------------------------------------------------------------------------------
	if (pCharOBJ->m_EndurancePack.GetStateFlag() & (FLAG_ING_DISGUISE | FLAG_ING_TRANSPARENT))
	{
		/// 같은팀이 아니면 완전히 안보이므로 아이디 표시도 하지 않는다.
		if (!(g_pAVATAR->Is_ALLIED(pCharOBJ) || pCharOBJ->IsA(OBJ_USER)))
			return;
	}

	bool bTargetObject = (g_UserInputSystem.GetCurrentTarget() == pCharOBJ->Get_INDEX()) ? true : false;

	switch (pCharOBJ->Get_TYPE())
	{
	case OBJ_MOB:
	{
		DrawMobName(x, y, z, pCharOBJ, bTargetObject);
		break;
	}
	case OBJ_NPC:
	{
		if (!g_ClientStorage.IsShowNpcName() || 0 == getVisibility(pCharOBJ->GetZMODEL()))
			break;

		DrawNpcName(x, y, z, pCharOBJ, bTargetObject);
		break;
	}
	case OBJ_USER:
	{
		DrawMyName(x, y, z, pName, bTargetObject);
		break;
	}
	case OBJ_AVATAR:
	{
		if (!g_ClientStorage.IsShowPcName())
			break;

		if (((CObjAVT*)pCharOBJ)->GetSpecialStateFLAG() & FLAG_SUB_HIDE)
			break;

		DrawAvatarName(x, y, z, pCharOBJ, bTargetObject);
		break;
	}
	default:
	{
		break;
	}
	}
}

/// 몹과 나의 레벨차에 의한 몹의 이름표시 색상 구하는 함수
DWORD CNameBox::GetTargetMobNameColor(int iAvatarLv, int iMobLv)
{
	DWORD dwColor = g_dwRED;
	int iDiffLv = iAvatarLv - iMobLv;

	if (iDiffLv <= -23)
		dwColor = g_dwVioletName;
	else if (iDiffLv <= -16)
		dwColor = g_dwPinkName;
	else if (iDiffLv <= -10)
		dwColor = g_dwRedName;
	else if (iDiffLv <= -4)
		dwColor = g_dwOrangeName;
	else if (iDiffLv <= 3)
		dwColor = g_dwYellowName;
	else if (iDiffLv <= 8)
		dwColor = g_dwGreenName;
	else if (iDiffLv <= 14)
		dwColor = g_dwBlueName;
	else if (iDiffLv <= 21)
		dwColor = g_dwLightBlueName;
	else
		dwColor = g_dwGrayName;

	return dwColor;
}

/// NPC는 나의 퀘스트 보유및 처리 결과에 따른 이모티콘을 추가로 표시한다.
void CNameBox::DrawNpcName(float x, float y, float z, CObjCHAR* pCharOBJ, bool bTargeted)
{
	/// 이코티콘 이미지의 사이즈 상수
	const int		emoticon_width = 72;
	const int		emoticon_height = 62;


	bool	bDrawQuestEmoticon = false;
	int		QuestEmoticonGid = 0;

	CObjNPC* pNpc = (CObjNPC*)pCharOBJ;
	switch (pNpc->m_nQuestSignal)
	{
	case 1:
		bDrawQuestEmoticon = true;
		QuestEmoticonGid = CResourceMgr::GetInstance()->GetImageNID(0, "QUEST_EMOTICON_POSSIBLE");
		break;
	case 2:
		bDrawQuestEmoticon = true;
		QuestEmoticonGid = CResourceMgr::GetInstance()->GetImageNID(0, "QUEST_EMOTICON_ING");
		break;
	case 3:
		bDrawQuestEmoticon = true;
		QuestEmoticonGid = CResourceMgr::GetInstance()->GetImageNID(0, "QUEST_EMOTICON_COMPLETE");
		break;
	default:
		bDrawQuestEmoticon = false;
		break;
	}


	const char* pName = pCharOBJ->Get_NAME();
	assert(pName);

	DWORD dwColor = g_dwGREEN;

	std::string strNpcFullName = pName;
	std::string strNpcJob;
	std::string strNpcName;

	D3DXMATRIX mat;

	if (bDrawQuestEmoticon)
		g_DrawImpl.Draw(x - emoticon_width, y - emoticon_height, z, 0, QuestEmoticonGid, D3DCOLOR_ARGB(255, 255, 255, 255));


	int iPos = strNpcFullName.find_first_of(']', 0);
	if (iPos != std::string::npos)
	{
		strNpcJob = strNpcFullName.substr(0, iPos + 1);
		if (iPos < strNpcFullName.size())
			strNpcName = strNpcFullName.substr(iPos + 1, strNpcFullName.size() - iPos - 1);


		D3DXMatrixTranslation(&mat, x - NAMEBOX_WIDTH / 2, y - 60, z);
		::setTransformSprite(mat);
		RECT rc = { 2, 2, NAMEBOX_WIDTH, 20 };

		if (!strNpcJob.empty())
			::drawFont(g_GameDATA.m_hFONT[FONT_NORMAL_OUTLINE], true, &rc, D3DCOLOR_ARGB(255, 255, 206, 174), DT_CENTER, strNpcJob.c_str());

		if (!strNpcName.empty())
		{
			SetRect(&rc, 2, 20, NAMEBOX_WIDTH, 40);
			::drawFont(g_GameDATA.m_hFONT[FONT_NORMAL_OUTLINE], true, &rc, D3DCOLOR_ARGB(255, 231, 255, 174), DT_CENTER, strNpcName.c_str());
		}

		if (bTargeted)
		{
			RECT rcDrawName;
			rcDrawName.left = rc.left + x - NAMEBOX_WIDTH / 2;
			rcDrawName.top = rc.top + y - 60;
			rcDrawName.right = rcDrawName.left + NAMEBOX_WIDTH;
			rcDrawName.bottom = rcDrawName.top + 18;

			DrawTargetMark(pCharOBJ, rcDrawName, z);
		}
	}
	else
	{
		D3DXMatrixTranslation(&mat, x - NAMEBOX_WIDTH / 2, y - NAMEBOX_HEIGHT, z);
		::setTransformSprite(mat);
		RECT rc = { 2, 2, NAMEBOX_WIDTH, NAMEBOX_HEIGHT / 2 };

		::drawFont(g_GameDATA.m_hFONT[FONT_NORMAL_BOLD], true, &rc, dwColor, DT_CENTER, strNpcFullName.c_str());

		if (bTargeted)
		{
			RECT rcDrawName;
			rcDrawName.left = rc.left + x - NAMEBOX_WIDTH / 2;
			rcDrawName.top = rc.top + y - NAMEBOX_HEIGHT;
			rcDrawName.right = rcDrawName.left + NAMEBOX_WIDTH;
			rcDrawName.bottom = rcDrawName.top + NAMEBOX_HEIGHT / 2;

			DrawTargetMark(pCharOBJ, rcDrawName, z);
		}
	}
}

void CNameBox::DrawMobName(float x, float y, float z, CObjCHAR* pCharOBJ, bool bTargeted)
{
	DWORD dwColor = GetTargetMobNameColor(g_pAVATAR->Get_LEVEL(), pCharOBJ->Get_LEVEL());

	/// 소환몹일경우에는 무조건 파란색
	if (pCharOBJ->m_EndurancePack.GetStateFlag() & FLAG_ING_DEC_LIFE_TIME)
		dwColor = g_dwBlueName;


	const char* pName = pCharOBJ->Get_NAME();
	int iWidthBackImage = 100;
	int iWidthGuage = 100;

	if (bTargeted)
	{
		g_DrawImpl.Draw(x - iWidthBackImage / 2, y - NAMEBOX_HEIGHT / 2 + 4, z, IMAGE_RES_UI, CResourceMgr::GetInstance()->GetImageNID(IMAGE_RES_UI, "UI00_GUAGE_BACKGROUND"));

		int iHP = pCharOBJ->Get_HP();

		if (iHP < 0)
			iHP = 0;

		int iMaxHP = pCharOBJ->Get_MaxHP();
		int iWidth = 0;
		if (iMaxHP > 0)
			iWidth = iWidthGuage * iHP / iMaxHP;


		g_DrawImpl.Draw(x - iWidthGuage / 2, y - NAMEBOX_HEIGHT / 2 + 4, z, iWidth, IMAGE_RES_UI, CResourceMgr::GetInstance()->GetImageNID(IMAGE_RES_UI, "UI00_GUAGE_RED"));


		char* pszMobName = pCharOBJ->Get_NAME();
		if (pszMobName)
		{
			SIZE size = getFontTextExtent(g_GameDATA.m_hFONT[FONT_NORMAL_OUTLINE], pszMobName);

			RECT rcDrawName;
			rcDrawName.left = x - size.cx / 2 - 5;
			rcDrawName.top = y - NAMEBOX_HEIGHT / 2 - 16;
			rcDrawName.right = x + size.cx / 2 + 5;
			rcDrawName.bottom = rcDrawName.top + size.cy;

			RECT rc = { iWidthGuage / 2 - size.cx / 2 - 5, -18, iWidthGuage / 2 + size.cx / 2 + 5, 0 };

			::drawFont(g_GameDATA.m_hFONT[FONT_NORMAL_OUTLINE], true, &rc, dwColor, DT_CENTER, pszMobName);

			DrawTargetMark(pCharOBJ, rcDrawName, z);
		}

	}
	else
	{

		SIZE size = getFontTextExtent(g_GameDATA.m_hFONT[FONT_NORMAL_OUTLINE], pCharOBJ->Get_NAME());

		D3DXMATRIX mat;
		D3DXMatrixTranslation(&mat, x - size.cx / 2, y - NAMEBOX_HEIGHT / 2 + 4, z);
		::setTransformSprite(mat);

		RECT rc = { 0, 0, size.cx, 18 };
		::drawFont(g_GameDATA.m_hFONT[FONT_NORMAL_OUTLINE], true, &rc, dwColor, DT_CENTER, pCharOBJ->Get_NAME());
	}
}

void CNameBox::DrawCurrentTargetMonsterInfo()
{
	if (g_pObjMGR == NULL)
		return;

	if (g_pAVATAR == NULL)
		return;

	const int iTargetIndex =
		g_UserInputSystem.GetCurrentTarget();

	if (
		iTargetIndex < MIN_OBJECTS ||
		iTargetIndex >= MAX_CLIENT_OBJECTS
		)
	{
		return;
	}

	CObjCHAR* pTarget =
		g_pObjMGR->Get_CharOBJ(
			iTargetIndex,
			false
		);

	if (pTarget == NULL)
		return;

	// Alleen echte monsters tonen.
	// Spelers, jezelf en NPC's krijgen dus geen centrale HP-balk.
	if (!pTarget->IsA(OBJ_MOB))
		return;

	// Geen balk meer tonen wanneer het monster dood is.
	if (pTarget->Get_HP() <= 0)
		return;

	DrawTargetMonsterInfo(pTarget);
}

static void FormatNumberWithDots(
	int iValue,
	char* pszBuffer,
	size_t iBufferSize
)
{
	if (pszBuffer == NULL || iBufferSize == 0)
		return;

	char szRaw[32];

	sprintf_s(
		szRaw,
		sizeof(szRaw),
		"%d",
		iValue
	);

	std::string strNumber =
		szRaw;

	std::string strFormatted;

	int iDigitCount = 0;

	for (
		int i = static_cast<int>(strNumber.length()) - 1;
		i >= 0;
		--i
		)
	{
		strFormatted.insert(
			strFormatted.begin(),
			strNumber[i]
		);

		++iDigitCount;

		if (
			i > 0 &&
			iDigitCount % 3 == 0
			)
		{
			strFormatted.insert(
				strFormatted.begin(),
				'.'
			);
		}
	}

	strncpy_s(
		pszBuffer,
		iBufferSize,
		strFormatted.c_str(),
		_TRUNCATE
	);
}

void CNameBox::DrawTargetMonsterInfo(CObjCHAR* pMonster)
{
	if (pMonster == NULL)
		return;

	if (g_pAVATAR == NULL)
		return;

	// Extra veiligheid: uitsluitend monsters.
	if (!pMonster->IsA(OBJ_MOB))
		return;

	const char* pszMonsterName =
		pMonster->Get_NAME();

	if (pszMonsterName == NULL)
		return;

	int iCurrentHP =
		pMonster->Get_HP();

	int iMaximumHP =
		pMonster->Get_MaxHP();

	if (iCurrentHP < 0)
		iCurrentHP = 0;

	if (iMaximumHP <= 0)
		return;

	if (iCurrentHP > iMaximumHP)
		iCurrentHP = iMaximumHP;

	const int iBarWidth = 180;
	const int iBarHeight = LunaRmlTargetHp::BarHeight;

	const int iScreenWidth =
		getScreenWidth();

	const int iBarX =
		(iScreenWidth - iBarWidth) / 2;

	const int iNameY = LunaRmlTargetHp::NameY;
	const int iBarY = LunaRmlTargetHp::BarY;
	const int iStatusY = LunaRmlTargetHp::StatusY;

	int iFilledWidth =
		LunaRmlTargetHp::FillPixels(iCurrentHP, iMaximumHP, iBarWidth);

	DWORD dwNameColor =
		GetTargetMobNameColor(
			g_pAVATAR->Get_LEVEL(),
			pMonster->Get_LEVEL()
		);

	// Summoned monsters behouden dezelfde blauwe naamkleur.
	if (
		pMonster->m_EndurancePack.GetStateFlag() &
		FLAG_ING_DEC_LIFE_TIME
		)
	{
		dwNameColor =
			D3DCOLOR_ARGB(
				255,
				137,
				243,
				255
			);
	}

	char szCurrentHP[32];
	char szMaximumHP[32];
	char szHPText[96];

	FormatNumberWithDots(
		iCurrentHP,
		szCurrentHP,
		sizeof(szCurrentHP)
	);

	FormatNumberWithDots(
		iMaximumHP,
		szMaximumHP,
		sizeof(szMaximumHP)
	);

	sprintf_s(
		szHPText,
		sizeof(szHPText),
		"%s / %s",
		szCurrentHP,
		szMaximumHP
	);

	// RmlUi replacement for the top-center target name and health bar.
	// Keep the original status icons and mouse tooltips in both paths.
	if (LunaRmlTargetHp::Draw(pszMonsterName, dwNameColor, iCurrentHP,
		iMaximumHP, szHPText, iScreenWidth, getScreenHeight()))
	{
		DrawTargetMonsterStatusIcons(pMonster, iScreenWidth / 2, iStatusY);
		return;
	}

	// Original legacy bar if RmlUi rendering is unavailable.

	/*
		BELANGRIJK:
		CNameBox gebruikt normaal een transform voor wereldposities.

		Voor deze vaste interface zetten we een schermtransform op de
		linkerbovenhoek van de centrale balk.
	*/
	// Teken de HP-balk met absolute schermcoördinaten.
	g_DrawImpl.Draw(
		static_cast<float>(iBarX),
		static_cast<float>(iBarY),
		0.0f,
		IMAGE_RES_UI,
		CResourceMgr::GetInstance()->GetImageNID(
			IMAGE_RES_UI,
			"UI00_GUAGE_MONSTER_BACKGROUND"
		)
	);

	// Teken het gevulde gedeelte.
	g_DrawImpl.Draw(
		static_cast<float>(iBarX),
		static_cast<float>(iBarY),
		0.0f,
		iFilledWidth,
		IMAGE_RES_UI,
		CResourceMgr::GetInstance()->GetImageNID(
			IMAGE_RES_UI,
			"UI00_GUAGE_MONSTER_RED"
		)
	);

	/*
		Na g_DrawImpl.Draw() stellen we de transform opnieuw in,
		want de draw-helper kan zelf de sprite-transform veranderen.
	*/
	D3DXMATRIX matTargetInfo;

	D3DXMatrixTranslation(
		&matTargetInfo,
		static_cast<float>(iBarX),
		static_cast<float>(iNameY),
		0.0f
	);

	::setTransformSprite(matTargetInfo);

	// Monsternaam boven de HP-balk.
	RECT rcName = {
		0,
		0,
		iBarWidth,
		18
	};

	::drawFont(
		g_GameDATA.m_hFONT[FONT_OUTLINE_11_BOLD],
		true,
		&rcName,
		dwNameColor,
		DT_CENTER,
		pszMonsterName
	);

	const int iHPTextOffsetY = 3;

	RECT rcHP = {
		0,
		iBarY - iNameY + iHPTextOffsetY,
		iBarWidth,
		iBarY - iNameY + iBarHeight + iHPTextOffsetY
	};

	::drawFont(
		g_GameDATA.m_hFONT[FONT_NORMAL_OUTLINE],
		true,
		&rcHP,
		g_dwWHITE,
		DT_CENTER,
		szHPText
	);

	DrawTargetMonsterStatusIcons(
		pMonster,
		getScreenWidth() / 2,
		iStatusY
	);
}

void CNameBox::DrawTargetMonsterStatusIcons(
	CObjCHAR* pMonster,
	int iCenterX,
	int iDrawY
)
{
	if (pMonster == NULL)
		return;

	CTDrawImpl* pDrawObj =
		g_itMGR.GetDrawImplPtr();

	if (pDrawObj == NULL)
		return;

	const int iIconWidth = 20;
	const int iIconHeight = 20;
	const int iIconSpacing = 2;

	std::vector<CEnduranceProperty*> OrderedEntities;

	// ------------------------------------------------------------
	// Eerst alle negatieve effecten verzamelen.
	// STATE_PRIFITS_LOSSES == 1 betekent een debuff.
	// ------------------------------------------------------------
	for (int i = 0; i < ING_MAX_STATUS; ++i)
	{
		CEnduranceProperty* pEntity =
			pMonster->m_EndurancePack.GetEntity(i);

		if (pEntity == NULL)
			continue;

		if (pEntity->IsExpired())
			continue;

		const int iStateSTBNO =
			pEntity->GetStateSTBNO();

		if (iStateSTBNO <= 0)
			continue;

		if (STATE_PRIFITS_LOSSES(iStateSTBNO) != 1)
			continue;

		if (pEntity->GetIconNO() <= 0)
			continue;

		OrderedEntities.push_back(pEntity);
	}

	// ------------------------------------------------------------
	// Daarna alle positieve effecten verzamelen.
	// STATE_PRIFITS_LOSSES == 0 betekent een buff.
	// ------------------------------------------------------------
	for (int i = 0; i < ING_MAX_STATUS; ++i)
	{
		CEnduranceProperty* pEntity =
			pMonster->m_EndurancePack.GetEntity(i);

		if (pEntity == NULL)
			continue;

		if (pEntity->IsExpired())
			continue;

		const int iStateSTBNO =
			pEntity->GetStateSTBNO();

		if (iStateSTBNO <= 0)
			continue;

		if (STATE_PRIFITS_LOSSES(iStateSTBNO) != 0)
			continue;

		if (pEntity->GetIconNO() <= 0)
			continue;

		OrderedEntities.push_back(pEntity);
	}

	if (OrderedEntities.empty())
		return;

	const int iTotalIconCount =
		static_cast<int>(OrderedEntities.size());

	const int iTotalWidth =
		(iTotalIconCount * iIconWidth) +
		((iTotalIconCount - 1) * iIconSpacing);

	int iDrawX =
		iCenterX - iTotalWidth / 2;

	POINT ptMouse;

	CGame::GetInstance().Get_MousePos(
		ptMouse
	);

	for (
		std::vector<CEnduranceProperty*>::iterator iter =
		OrderedEntities.begin();

		iter != OrderedEntities.end();

		++iter
		)
	{
		CEnduranceProperty* pEntity =
			*iter;

		if (pEntity == NULL)
			continue;

		const int iStateSTBNO =
			pEntity->GetStateSTBNO();

		const int iIconNO =
			pEntity->GetIconNO();

		RECT rcIcon;

		rcIcon.left =
			iDrawX;

		rcIcon.top =
			iDrawY;

		rcIcon.right =
			rcIcon.left + iIconWidth;

		rcIcon.bottom =
			rcIcon.top + iIconHeight;

		// --------------------------------------------------------
		// Resterende tijd berekenen.
		// We gebruiken dezelfde berekening als de normale buffs.
		// --------------------------------------------------------
		const int iElapsedTime =
			static_cast<int>(
				g_GameDATA.GetGameTime() -
				pEntity->GetStartTime()
				);

		const int iEnduranceTime =
			pEntity->GetEnduranceTime() * 1000;

		int iRemainingTime =
			iEnduranceTime - iElapsedTime;

		if (iRemainingTime < 0)
			iRemainingTime = 0;

		int iVisibility = 255;

		// Laat het icoon knipperen tijdens de laatste 10 seconden.
		if (iRemainingTime < 10000)
		{
			iVisibility =
				((iRemainingTime / 200) & 1)
				? 255
				: 0;
		}

		pDrawObj->Draw(
			rcIcon.left,
			rcIcon.top,
			IMAGE_RES_STATE_ICON,
			iIconNO,
			D3DCOLOR_RGBA(
				255,
				255,
				255,
				iVisibility
			)
		);

		// --------------------------------------------------------
		// Tooltip tonen wanneer de muis boven het icoon staat.
		// --------------------------------------------------------
		if (PtInRect(&rcIcon, ptMouse))
		{
			const int iTotalSeconds =
				iRemainingTime / 1000;

			const int iHours =
				iTotalSeconds / 3600;

			const int iMinutes =
				(iTotalSeconds % 3600) / 60;

			const int iSeconds =
				iTotalSeconds % 60;

			char szTimeRemaining[64];

			if (iHours > 0)
			{
				sprintf(
					szTimeRemaining,
					"%dh %dm %ds ",
					iHours,
					iMinutes,
					iSeconds
				);
			}
			else
			{
				sprintf(
					szTimeRemaining,
					"%dm %ds ",
					iMinutes,
					iSeconds
				);
			}

			CInfo Tooltip;

			Tooltip.Clear();

			Tooltip.AddString(
				STATE_NAME(iStateSTBNO)
			);

			Tooltip.AddMultiColorString(
				szTimeRemaining,
				g_dwBlueToolTip,
				"remaining.",
				g_dwWHITE,
				"",
				g_dwWHITE,
				"",
				g_dwWHITE
			);

			POINT ptTooltip;

			ptTooltip.x =
				rcIcon.left;

			ptTooltip.y =
				rcIcon.top -
				Tooltip.GetHeight();

			Tooltip.SetPosition(
				ptTooltip
			);

			CToolTipMgr::GetInstance().RegistInfo(
				Tooltip
			);
		}

		iDrawX +=
			iIconWidth + iIconSpacing;
	}
}

static DWORD GetFantasyRainbowPixelColor(
	float fPixelX,
	float fPixelY,
	float fTime
)
{
	/*
		FantasyROSE-style moving diagonal RGB bands.

		X - (Y * slope) makes the bands run like:\n
		\\\\\\\\\\\\

		Subtracting time moves the pattern smoothly from left to right.
	*/
	const float fPhase =
		(
			fPixelX -
			(fPixelY * 0.85f) -
			(fTime * 22.0f)
			) * 0.20f;

	const BYTE byRed =
		static_cast<BYTE>(
			(sinf(fPhase) * 0.5f + 0.5f) * 255.0f
			);

	const BYTE byGreen =
		static_cast<BYTE>(
			(sinf(fPhase + 2.094395f) * 0.5f + 0.5f) * 255.0f
			);

	const BYTE byBlue =
		static_cast<BYTE>(
			(sinf(fPhase + 4.188790f) * 0.5f + 0.5f) * 255.0f
			);

	return D3DCOLOR_ARGB(
		255,
		byRed,
		byGreen,
		byBlue
	);
}

static void DrawFantasyRainbowPlayerName(
	HNODE hFont,
	const char* pName,
	const RECT& rt,
	float fOriginX,
	float fOriginY,
	float fZ,
	DWORD dwFormat
)
{
	if (pName == NULL || pName[0] == '\0')
		return;

	LPDIRECT3DDEVICE9 pDevice =
		reinterpret_cast<LPDIRECT3DDEVICE9>(
			::getDevice()
			);

	if (pDevice == NULL)
	{
		::drawFont(
			hFont,
			true,
			const_cast<RECT*>(&rt),
			g_dwWHITE,
			dwFormat,
			pName
		);
		return;
	}

	SIZE textSize =
		getFontTextExtent(
			hFont,
			pName
		);

	if (textSize.cx <= 0 || textSize.cy <= 0)
		return;

	const int iRectWidth =
		rt.right - rt.left;

	const int iRectHeight =
		rt.bottom - rt.top;

	int iTextLeft = rt.left;

	if (dwFormat & DT_CENTER)
	{
		iTextLeft +=
			(iRectWidth - textSize.cx) / 2;
	}

	const int iTextTop = rt.top;

	int iVisibleWidth = textSize.cx;
	int iVisibleHeight = textSize.cy;

	if (iVisibleWidth > iRectWidth)
		iVisibleWidth = iRectWidth;

	if (iVisibleHeight > iRectHeight)
		iVisibleHeight = iRectHeight;

	if (iVisibleWidth <= 0 || iVisibleHeight <= 0)
		return;

	/*
		BELANGRIJK:
		g_DrawImpl.Draw() batcht sprites. De HP-balk kan dus nog in de
		sprite queue staan wanneer we hier aankomen. Flush eerst ALLES
		voordat we de scissor-test inschakelen, anders wordt ook de
		HP-balk door onze kleine RGB-cellen weggeknipt.
	*/
	::flushSprite();

	D3DXMATRIX mat;

	D3DXMatrixTranslation(
		&mat,
		fOriginX,
		fOriginY,
		fZ
	);

	::setTransformSprite(mat);

	DWORD dwOldScissorEnable = FALSE;
	RECT rcOldScissor = { 0, 0, 0, 0 };

	pDevice->GetRenderState(
		D3DRS_SCISSORTESTENABLE,
		&dwOldScissorEnable
	);

	pDevice->GetScissorRect(
		&rcOldScissor
	);

	pDevice->SetRenderState(
		D3DRS_SCISSORTESTENABLE,
		TRUE
	);

	const int iCellWidth = 2;
	const int iCellHeight = 2;

	const float fTime =
		static_cast<float>(GetTickCount()) / 1000.0f;

	const int iScreenWidth = getScreenWidth();
	const int iScreenHeight = getScreenHeight();

	for (int iY = 0; iY < iVisibleHeight; iY += iCellHeight)
	{
		for (int iX = 0; iX < iVisibleWidth; iX += iCellWidth)
		{
			RECT rcScissor;

			rcScissor.left =
				static_cast<LONG>(
					fOriginX + iTextLeft + iX
					);

			rcScissor.top =
				static_cast<LONG>(
					fOriginY + iTextTop + iY
					);

			rcScissor.right =
				rcScissor.left + iCellWidth;

			rcScissor.bottom =
				rcScissor.top + iCellHeight;

			if (rcScissor.left < 0)
				rcScissor.left = 0;

			if (rcScissor.top < 0)
				rcScissor.top = 0;

			if (rcScissor.right > iScreenWidth)
				rcScissor.right = iScreenWidth;

			if (rcScissor.bottom > iScreenHeight)
				rcScissor.bottom = iScreenHeight;

			if (
				rcScissor.right <= rcScissor.left ||
				rcScissor.bottom <= rcScissor.top
				)
			{
				continue;
			}

			pDevice->SetScissorRect(
				&rcScissor
			);

			const DWORD dwRainbowColor =
				GetFantasyRainbowPixelColor(
					static_cast<float>(iX),
					static_cast<float>(iY),
					fTime
				);

			::drawFont(
				hFont,
				true,
				const_cast<RECT*>(&rt),
				dwRainbowColor,
				dwFormat,
				pName
			);

			/*
				D3DXSprite batches draw calls. Flush before changing the
				scissor rectangle so every RGB cell keeps its own clip.
			*/
			::flushSprite();
		}
	}

	pDevice->SetScissorRect(
		&rcOldScissor
	);

	pDevice->SetRenderState(
		D3DRS_SCISSORTESTENABLE,
		dwOldScissorEnable
	);
}

struct PlayerNameplateLayout
{
	float hpY;
	float titleY;
	float nameY;
	float clanY;
};

static PlayerNameplateLayout GetPlayerNameplateLayout(
	float bottom, bool showHP, int titleHeight,
	int nameHeight, int clanHeight)
{
	const float gap = 2.0f;

	PlayerNameplateLayout layout = {};

	if (showHP)
	{
		bottom -= 14.0f;
		layout.hpY = bottom;
		bottom -= gap;
	}

	if (titleHeight > 0)
	{
		bottom -= titleHeight;
		layout.titleY = bottom;
		bottom -= gap;
	}

	bottom -= nameHeight;
	layout.nameY = bottom;

	if (clanHeight > 0)
	{
		bottom -= gap + clanHeight;
		layout.clanY = bottom;
	}

	return layout;
}

static int NameplateRowHeight(const SIZE& size)
{
	return size.cy > 16 ? static_cast<int>(size.cy) : 16;
}

static void DrawNameplateText(
	HNODE font,
	const char* text,
	const SIZE& size,
	float left,
	float top,
	float z,
	DWORD color,
	bool rainbow = false)
{
	if (!text || !text[0] || size.cx <= 0 || size.cy <= 0)
		return;

	D3DXMATRIX mat;

	D3DXMatrixTranslation(&mat, left, top, z);
	::setTransformSprite(mat);

	RECT rt = { 0, 0, size.cx, size.cy };

	if (rainbow)
	{
		DrawFantasyRainbowPlayerName(
			font, text, rt, left, top, z, DT_CENTER
		);
	}
	else
	{
		::drawFont(
			font, true, &rt, color, DT_CENTER, text
		);
	}
}

static void DrawPlayerNameplate(
	CNameBox& owner,
	CObjAVT* avatar,
	float x,
	float y,
	float z,
	const char* name,
	bool targeted,
	bool showHP,
	DWORD nameColor,
	bool rainbow,
	int nameFont)
{
	const HNODE normalFont =
		g_GameDATA.m_hFONT[FONT_NORMAL_OUTLINE];

	const HNODE playerFont =
		g_GameDATA.m_hFONT[nameFont];

	const SIZE nameSize =
		getFontTextExtent(playerFont, name);

	const int nameHeight =
		NameplateRowHeight(nameSize);

	// Player title
	std::string title;

	DWORD titleColor = g_dwWHITE;
	SIZE titleSize = {};
	int titleHeight = 0;

	const short titleID = avatar->GetPlayerTitleID();

	if (titleID > 0 &&
		titleID < g_TblPLAYER_TITLES.m_nDataCnt &&
		g_TblPLAYER_TITLES.m_nColCnt >= 5)
	{
		const char* text =
			g_TblPLAYER_TITLES.m_ppVALUE[titleID][1].GetSTR();

		if (text && text[0])
		{
			title = "<";
			title += text;
			title += ">";

			int red =
				g_TblPLAYER_TITLES.m_ppVALUE[titleID][2].GetINT();

			int green =
				g_TblPLAYER_TITLES.m_ppVALUE[titleID][3].GetINT();

			int blue =
				g_TblPLAYER_TITLES.m_ppVALUE[titleID][4].GetINT();

			if (red < 0) red = 0;
			if (red > 255) red = 255;

			if (green < 0) green = 0;
			if (green > 255) green = 255;

			if (blue < 0) blue = 0;
			if (blue > 255) blue = 255;

			titleColor = D3DCOLOR_ARGB(
				255, red, green, blue
			);

			titleSize = getFontTextExtent(
				normalFont, title.c_str()
			);

			titleHeight = NameplateRowHeight(titleSize);
		}
	}

	// Clan
	const HNODE clanFont =
		g_GameDATA.m_hFONT[FONT_NORMAL_OUTLINE];

	const bool showClan = avatar->GetClanID() != 0;

	const char* clan =
		showClan ? avatar->GetClanName() : nullptr;

	SIZE clanSize = {};

	if (clan && clan[0])
		clanSize = getFontTextExtent(clanFont, clan);

	const int clanMarkWidth = 20;
	const int clanGap = clanSize.cx > 0 ? 5 : 0;

	const int clanHeight = showClan
		? (clanSize.cy > 20 ? static_cast<int>(clanSize.cy) : 20)
		: 0;

	// Nameplate position
	const float bottom =
		y - NAMEBOX_HEIGHT / 2 + 4
		- PLAYER_NAMEPLATE_RAISE + 32.0f;

	const PlayerNameplateLayout layout =
		GetPlayerNameplateLayout(
			bottom,
			showHP,
			titleHeight,
			nameHeight,
			clanHeight
		);

	// HP bar
	if (showHP)
	{
		LunaRmlPlayerHud::DrawWorldHpBar(
			x - 115.0f / 2.0f,
			layout.hpY,
			z,
			avatar->Get_HP(),
			avatar->Get_MaxHP()
		);
	}

	// Title
	if (titleHeight > 0)
	{
		DrawNameplateText(
			normalFont,
			title.c_str(),
			titleSize,
			x - titleSize.cx / 2.0f,
			layout.titleY +
			(titleHeight - titleSize.cy) / 2.0f,
			z,
			titleColor
		);
	}

	// Character name
	const float nameX =
		x - nameSize.cx / 2.0f;

	const float nameY =
		layout.nameY +
		(nameHeight - nameSize.cy) / 2.0f;

	DrawNameplateText(
		playerFont,
		name,
		nameSize,
		nameX,
		nameY,
		z,
		nameColor,
		rainbow
	);

	// Clan mark + clan name
	if (showClan)
	{
		// Center the clan text on the character, not the combined text/mark.
		const float clanTextX = x - clanSize.cx / 2.0f;

		D3DVECTOR markPos;

		markPos.x = clanSize.cx > 0
			? clanTextX - clanMarkWidth - clanGap
			: x - clanMarkWidth / 2.0f;
		markPos.y = layout.clanY +
			(clanHeight - 20) / 2.0f;
		markPos.z = z;

		CClanMarkView::Draw(avatar, markPos);

		DrawNameplateText(
			clanFont,
			clan,
			clanSize,
			clanTextX,
			layout.clanY +
			(clanHeight - clanSize.cy) / 2.0f,
			z,
			GetClanNameColor(avatar->GetClanLevel())
		);
	}

	// Target indicators
	if (targeted)
	{
		RECT target =
		{
			static_cast<LONG>(nameX - 5),
			static_cast<LONG>(nameY),
			static_cast<LONG>(nameX + nameSize.cx + 5),
			static_cast<LONG>(nameY + nameSize.cy)
		};

		owner.DrawTargetMark(avatar, target, z);
	}
}

// Use the same name colors for the local avatar and for remote players.
static DWORD GetPlayerNameColor(const char* name, int level, bool enemy)
{
	DWORD color = level == 210 ? 0xFFFF8400 : g_dwWHITE;

#if defined(FRAROSE)
	// Retain the additional legacy colors in builds that enable them.
	if (level == 255)
		color = 0xFFF7FF00;
	else if (level >= 200)
		color = 0xFFFF8400;
#endif

	// Hostile players keep their existing PvP indicator.
	if (enemy)
		color = g_dwRED;

	// Staff prefixes retain priority over the level and PvP colors.
	if (name && strncmp(name, "[GM]", 4) == 0)
		return D3DCOLOR_ARGB(255, 50, 130, 246);

#if defined(FRAROSE)
	if (name && strncmp(name, "[DEV]", 5) == 0)
		return g_dwPINK;
	if (name && strncmp(name, "[EVENT]", 7) == 0)
		return g_dwGREEN;
	if (name && strncmp(name, "[CHAMPION]", 10) == 0)
		return 0xFFBB001C;
#endif

	return color;
}

void CNameBox::DrawAvatarName(float x, float y, float z, CObjCHAR* pCharOBJ, bool bTargeted)
{
	const char* pName = pCharOBJ->Get_NAME();

	const bool bSpecialRainbowName =
		pName &&
		(
			_stricmp(pName, "Joris") == 0 ||
			_stricmp(pName, "Tim") == 0
			);

	const int iNameFont =
		bSpecialRainbowName
		? FONT_OUTLINE_11_BOLD
		: FONT_NORMAL_OUTLINE;

	const bool enemy = g_GameDATA.m_iPvPState &&
		CUserInputState::IsEnemy(static_cast<CObjAVT*>(pCharOBJ));
	const DWORD dwColor = GetPlayerNameColor(pName, pCharOBJ->Get_LEVEL(), enemy);

	const bool showHP =
		g_ClientStorage.IsShowPartyMemberHpGuage() &&
		CParty::GetInstance().IsPartyMember(
			g_pObjMGR->Get_ServerObjectIndex(
				pCharOBJ->Get_INDEX()
			)
		);

	DrawPlayerNameplate(
		*this,
		static_cast<CObjAVT*>(pCharOBJ),
		x,
		y,
		z,
		pName,
		bTargeted,
		showHP,
		dwColor,
		bSpecialRainbowName,
		iNameFont
	);
}


void CNameBox::DrawMyName(
	float x, float y, float z,
	const char* pName, bool bTargeted)
{
	const bool bSpecialRainbowName =
		pName &&
		(
			_stricmp(pName, "Joris") == 0 ||
			_stricmp(pName, "Tim") == 0
			);

	const int iNameFont =
		bSpecialRainbowName
		? FONT_OUTLINE_11_BOLD
		: FONT_NORMAL_OUTLINE;

	const DWORD dwColor = GetPlayerNameColor(
		pName, g_pAVATAR ? g_pAVATAR->Get_LEVEL() : 0, false);

	DrawPlayerNameplate(
		*this,
		g_pAVATAR,
		x,
		y,
		z,
		pName,
		bTargeted,
		true,
		dwColor,
		bSpecialRainbowName,
		iNameFont
	);
}

void CNameBox::DrawTargetMark(CObjCHAR* pChar, RECT& rcDrawName, float z)
{
	assert(pChar);
	if (pChar == NULL) return;

	int iTargetMarkImageID = CResourceMgr::GetInstance()->GetImageNID(IMAGE_RES_UI, "UI00_TARGETMARK");
	int iTargetMarkWidth = 16;
	int iTargetMarkHeight = 15;
	int iModuleID = IMAGE_RES_UI;

	if (pChar->IsA(OBJ_MOB) && NPC_TYPE(pChar->Get_CharNO()))
	{
		iTargetMarkImageID = NPC_TYPE(pChar->Get_CharNO());
		iTargetMarkWidth = 19;
		iTargetMarkHeight = 19;
		iModuleID = IMAGE_RES_TARGETMARK;
	}

	float fTargetMarkDrawY = (float)(rcDrawName.top + (rcDrawName.bottom - rcDrawName.top) / 2 - iTargetMarkHeight / 2);

	g_DrawImpl.Draw((float)(rcDrawName.left - iTargetMarkWidth),
		fTargetMarkDrawY,
		z,
		iModuleID,
		iTargetMarkImageID);

	g_DrawImpl.DrawRotateY((float)(rcDrawName.right + iTargetMarkWidth),
		fTargetMarkDrawY,
		(float)z,
		3.14f,
		iModuleID,
		iTargetMarkImageID);
}

/// 캐릭터의 위치와 이름으로 클랜마크를 그릴 위치를 구한다.
D3DVECTOR	CNameBox::GetClanMarkDrawPos(CObjCHAR* pChar, float x, float y, float z)
{
	assert(pChar);

	const char* pszClanName = pChar->GetClanName();
	SIZE size = {};
	if (pszClanName && pszClanName[0])
		size = getFontTextExtent(g_GameDATA.m_hFONT[FONT_NORMAL_OUTLINE], pszClanName);

	D3DVECTOR vDrawPos;

	vDrawPos.x = size.cx > 0 ? x - size.cx / 2.0f - 25.0f : x - 10.0f;
	vDrawPos.y = y - NAMEBOX_HEIGHT / 2 - 20 - PLAYER_NAMEPLATE_RAISE;
	vDrawPos.z = z;

	return vDrawPos;
}