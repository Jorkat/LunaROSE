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
	const int iBarHeight = 22;

	const int iScreenWidth =
		getScreenWidth();

	const int iBarX =
		(iScreenWidth - iBarWidth) / 2;

	const int iNameY = 140;
	const int iBarY = 160;
	const int iStatusY = iBarY + 28;

	int iFilledWidth =
		iBarWidth * iCurrentHP / iMaximumHP;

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

void CNameBox::DrawAvatarName(float x, float y, float z, CObjCHAR* pCharOBJ, bool bTargeted)
{
	DWORD dwColor = g_dwWHITE;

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
	int pLevel = pCharOBJ->Get_LEVEL();
#if defined(FRAROSE)
	if (pLevel == 255)
		dwColor = 0xFFF7FF00;
	else if (pLevel >= 200)
		dwColor = 0xFFFF8400;
#endif
	if (g_GameDATA.m_iPvPState)/// PVP 모드라면..
	{
		if (CUserInputState::IsEnemy((CObjAVT*)pCharOBJ))/// 내가 아닌 아바타라면 팀판별..
			dwColor = g_dwRED;
	}

	if (pName && strlen(pName) > 3)
	{
		if (pName[0] == '[' && pName[1] == 'G' && pName[2] == 'M' && pName[3] == ']')
		{
			dwColor = D3DCOLOR_ARGB(255, 50, 130, 246);
		}
#ifdef FRAROSE	
		if (pName[0] == '[' && pName[1] == 'D' && pName[2] == 'E' && pName[3] == 'V' && pName[4] == ']')
		{
			dwColor = g_dwPINK;
		}

		if (pName[0] == '[' && pName[1] == 'E' && pName[2] == 'V' && pName[3] == 'E' && pName[4] == 'N' && pName[5] == 'T' && pName[6] == ']')
		{
			dwColor = g_dwGREEN;
		}
		if (pName[0] == '[' && pName[1] == 'C' && pName[2] == 'H' && pName[3] == 'A' && pName[4] == 'M' && pName[5] == 'P' && pName[6] == 'I' && pName[7] == 'O' && pName[8] == 'N' && pName[9] == ']')
		{
			dwColor = 0xFFBB001C;
		}
#endif
	}

	SIZE size;

	if (g_ClientStorage.IsShowPartyMemberHpGuage() && CParty::GetInstance().IsPartyMember(g_pObjMGR->Get_ServerObjectIndex(pCharOBJ->Get_INDEX())))
	{
		int iWidthBackImage = 115;
		int iWidthGuage = 115;
		int iHeightGuage = 14;

		size.cx = iWidthBackImage;
		size.cy = iHeightGuage;

		float fGuageDrawX = x - iWidthBackImage / 2;
		float fGuageDrawY = y - NAMEBOX_HEIGHT / 2 + 4 - PLAYER_NAMEPLATE_RAISE;

		g_DrawImpl.Draw(fGuageDrawX, fGuageDrawY, z,
			IMAGE_RES_UI, CResourceMgr::GetInstance()->GetImageNID(IMAGE_RES_UI, "UI00_GUAGE_BG_AVATAR"),
			D3DCOLOR_ARGB(128, 255, 255, 255)
		);

		int iHP = pCharOBJ->Get_HP();
		int iMaxHP = pCharOBJ->Get_MaxHP();

		if (iHP < 0)
			iHP = 0;

		int iWidth = 0;
		if (iMaxHP > 0)
			iWidth = iWidthGuage * iHP / iMaxHP;

		g_DrawImpl.Draw(fGuageDrawX, fGuageDrawY, z, iWidth, IMAGE_RES_UI, CResourceMgr::GetInstance()->GetImageNID(IMAGE_RES_UI, "UI00_GUAGE_RED_AVATAR"));

		RECT rt = { 0, 0, iWidthGuage, iHeightGuage };

		if (bSpecialRainbowName)
		{
			DrawFantasyRainbowPlayerName(
				g_GameDATA.m_hFONT[iNameFont],
				pName,
				rt,
				fGuageDrawX,
				fGuageDrawY,
				z,
				DT_CENTER
			);
		}
		else
		{
			::drawFont(
				g_GameDATA.m_hFONT[iNameFont],
				true,
				&rt,
				dwColor,
				DT_CENTER,
				pName
			);
		}
	}
	else
	{
		size = getFontTextExtent(g_GameDATA.m_hFONT[iNameFont], pName);
		D3DXMATRIX mat;
		D3DXMatrixTranslation(&mat, x - size.cx / 2, y - NAMEBOX_HEIGHT / 2 + 4 - PLAYER_NAMEPLATE_RAISE, z);
		::setTransformSprite(mat);

		RECT rt = { 0, 0, size.cx , size.cy };

		if (bSpecialRainbowName)
		{
			DrawFantasyRainbowPlayerName(
				g_GameDATA.m_hFONT[iNameFont],
				pName,
				rt,
				x - size.cx / 2,
				y - NAMEBOX_HEIGHT / 2 + 4 - PLAYER_NAMEPLATE_RAISE,
				z,
				DT_CENTER
			);
		}
		else
		{
			::drawFont(
				g_GameDATA.m_hFONT[iNameFont],
				true,
				&rt,
				dwColor,
				DT_CENTER,
				pName
			);
		}
	}

	CObjAVT* pAvatar = (CObjAVT*)pCharOBJ;

	short nTitleID =
		pAvatar->GetPlayerTitleID();

	if (
		nTitleID > 0 &&
		nTitleID < g_TblPLAYER_TITLES.m_nDataCnt &&
		g_TblPLAYER_TITLES.m_nColCnt >= 5
		)
	{
		const char* pszTitle =
			g_TblPLAYER_TITLES.m_ppVALUE[nTitleID][1].GetSTR();

		int iRed =
			g_TblPLAYER_TITLES.m_ppVALUE[nTitleID][2].GetINT();

		int iGreen =
			g_TblPLAYER_TITLES.m_ppVALUE[nTitleID][3].GetINT();

		int iBlue =
			g_TblPLAYER_TITLES.m_ppVALUE[nTitleID][4].GetINT();

		if (pszTitle && pszTitle[0])
		{
			if (iRed < 0) iRed = 0;
			if (iRed > 255) iRed = 255;

			if (iGreen < 0) iGreen = 0;
			if (iGreen > 255) iGreen = 255;

			if (iBlue < 0) iBlue = 0;
			if (iBlue > 255) iBlue = 255;

			DWORD dwTitleColor =
				D3DCOLOR_ARGB(
					255,
					iRed,
					iGreen,
					iBlue
				);

			char szTitleDisplay[256];

			sprintf(
				szTitleDisplay,
				"<%s>",
				pszTitle
			);

			SIZE titleSize =
				getFontTextExtent(
					g_GameDATA.m_hFONT[FONT_NORMAL_OUTLINE],
					szTitleDisplay
				);

			D3DXMATRIX matTitle;

			D3DXMatrixTranslation(&matTitle, x - titleSize.cx / 2, y - NAMEBOX_HEIGHT / 2 + 20 - PLAYER_NAMEPLATE_RAISE, z);

			::setTransformSprite(matTitle);

			RECT rtTitle = {
				0,
				0,
				titleSize.cx,
				titleSize.cy
			};

			::drawFont(
				g_GameDATA.m_hFONT[FONT_NORMAL_OUTLINE],
				true,
				&rtTitle,
				dwTitleColor,
				DT_CENTER,
				szTitleDisplay
			);
		}
	}

	if (bTargeted)
	{
		RECT rcDrawTargetMark;
		rcDrawTargetMark.left = x - size.cx / 2 - 5;
		rcDrawTargetMark.top = y - NAMEBOX_HEIGHT / 2 + 4 - PLAYER_NAMEPLATE_RAISE;
		rcDrawTargetMark.right = rcDrawTargetMark.left + size.cx + 10;
		rcDrawTargetMark.bottom = rcDrawTargetMark.top + size.cy;

		DrawTargetMark(pCharOBJ, rcDrawTargetMark, z);
	}


	if (pCharOBJ->GetClanID())
	{
		D3DVECTOR vDrawClanMark = GetClanMarkDrawPos(pCharOBJ, x, y, z);
		CClanMarkView::Draw(pCharOBJ, GetClanMarkDrawPos(pCharOBJ, x, y, z));

		D3DXMATRIX mat;
		D3DXMatrixTranslation(&mat, vDrawClanMark.x + 25, vDrawClanMark.y + 5, z);
		::setTransformSprite(mat);

		drawFont(g_GameDATA.m_hFONT[FONT_NORMAL_OUTLINE], true, 0, 0, GetClanNameColor(pCharOBJ->GetClanLevel()), pCharOBJ->GetClanName());
	}
}

void CNameBox::DrawMyName(float x, float y, float z, const char* pName, bool bTargeted)
{
	int iWidthBackImage = 115;
	int iWidthGuage = 115;
	int iHeightGuage = 14;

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

	float fGuageDrawX = x - iWidthBackImage / 2;
	float fGuageDrawY = y - NAMEBOX_HEIGHT / 2 + 4 - PLAYER_NAMEPLATE_RAISE;

	g_DrawImpl.Draw(fGuageDrawX, fGuageDrawY, z,
		IMAGE_RES_UI, CResourceMgr::GetInstance()->GetImageNID(IMAGE_RES_UI, "UI00_GUAGE_BG_AVATAR"),
		D3DCOLOR_ARGB(128, 255, 255, 255)
	);

	int iHP = g_pAVATAR->Get_HP();
	if (iHP < 0)
		iHP = 0;

	int iWidth = iWidthGuage * g_pAVATAR->Get_PercentHP() / 100;

	g_DrawImpl.Draw(fGuageDrawX, fGuageDrawY, z, iWidth, IMAGE_RES_UI, CResourceMgr::GetInstance()->GetImageNID(IMAGE_RES_UI, "UI00_GUAGE_RED_AVATAR"));

	RECT rt = { 0, 0, iWidthGuage, iHeightGuage };

	DWORD dwNameColor = g_dwWHITE;

	if (bSpecialRainbowName)
	{
		DrawFantasyRainbowPlayerName(
			g_GameDATA.m_hFONT[iNameFont],
			pName,
			rt,
			fGuageDrawX,
			fGuageDrawY,
			z,
			DT_CENTER
		);
	}
	else
	{
		::drawFont(
			g_GameDATA.m_hFONT[iNameFont],
			true,
			&rt,
			dwNameColor,
			DT_CENTER,
			pName
		);
	}

	DWORD dwColor = g_dwWHITE;

	if (pName && strlen(pName) > 3)
	{
		if (pName[0] == '[' && pName[1] == 'G' && pName[2] == 'M' && pName[3] == ']')
		{
			dwColor = D3DCOLOR_ARGB(255, 50, 130, 246);
		}
	}

	short nTitleID = g_pAVATAR->GetPlayerTitleID();

	if (
		nTitleID > 0 &&
		nTitleID < g_TblPLAYER_TITLES.m_nDataCnt &&
		g_TblPLAYER_TITLES.m_nColCnt >= 5
		)
	{
		const char* pszTitle =
			g_TblPLAYER_TITLES.m_ppVALUE[nTitleID][1].GetSTR();

		int iRed =
			g_TblPLAYER_TITLES.m_ppVALUE[nTitleID][2].GetINT();

		int iGreen =
			g_TblPLAYER_TITLES.m_ppVALUE[nTitleID][3].GetINT();

		int iBlue =
			g_TblPLAYER_TITLES.m_ppVALUE[nTitleID][4].GetINT();

		if (pszTitle && pszTitle[0] != '\0')
		{
			if (iRed < 0) iRed = 0;
			if (iRed > 255) iRed = 255;

			if (iGreen < 0) iGreen = 0;
			if (iGreen > 255) iGreen = 255;

			if (iBlue < 0) iBlue = 0;
			if (iBlue > 255) iBlue = 255;

			DWORD dwTitleColor = D3DCOLOR_ARGB(
				255,
				iRed,
				iGreen,
				iBlue
			);

			RECT rtTitle = {
				0,
				18,
				iWidthGuage,
				34
			};

			char szTitleDisplay[256];

			sprintf(
				szTitleDisplay,
				"<%s>",
				pszTitle
			);

			::drawFont(
				g_GameDATA.m_hFONT[FONT_NORMAL_OUTLINE],
				true,
				&rtTitle,
				dwTitleColor,
				DT_CENTER,
				szTitleDisplay
			);
		}
	}



	//---------------------------------------------------------------------------------------------
	/// 클랜에 소속되어 있다면..
	if (g_pAVATAR->GetClanID())
	{
		D3DVECTOR vDrawClanMark = GetClanMarkDrawPos(g_pAVATAR, x, y, z);
		CClanMarkView::Draw(g_pAVATAR, vDrawClanMark);

		D3DXMATRIX mat;
		D3DXMatrixTranslation(&mat, vDrawClanMark.x + 25, vDrawClanMark.y + 5, 0.0f);
		::setTransformSprite(mat);

		drawFont(g_GameDATA.m_hFONT[FONT_NORMAL_OUTLINE], true, 0, 0, GetClanNameColor(g_pAVATAR->GetClanLevel()), g_pAVATAR->GetClanName());
	}

	if (bTargeted)
	{
		RECT rcDrawTargetMark = { fGuageDrawX, fGuageDrawY, fGuageDrawX + iWidthGuage, fGuageDrawY + iHeightGuage };
		DrawTargetMark(g_pAVATAR, rcDrawTargetMark, z);
	}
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
	SIZE size = getFontTextExtent(g_GameDATA.m_hFONT[FONT_NORMAL_OUTLINE], pszClanName);

	D3DVECTOR vDrawPos;

	vDrawPos.x = x - size.cx / 2 - 25;
	vDrawPos.y = y - NAMEBOX_HEIGHT / 2 - 20 - PLAYER_NAMEPLATE_RAISE;
	vDrawPos.z = z;

	return vDrawPos;
}