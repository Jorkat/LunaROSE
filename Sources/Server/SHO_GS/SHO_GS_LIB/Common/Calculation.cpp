#include "stdAFX.h"

#ifdef __SERVER
#include "NET_Prototype.h"
#else
#include "NET_Prototype.h"
#include "../CObjUSER.h"
#endif

#include "Calculation.h"

#ifdef	__SERVER
#include "ZoneLIST.H"
#else
short Get_WorldDROP_M()
{
	return 100;
}
short Get_WorldDROP()
{
	return 300;
}
short Get_WorldEXP()
{
	return 300;
}
short Get_WorldREWARD()
{
	return 100;
}
#endif

extern bool IsTAIWAN();
//extern bool IsIROSE ();

//-------------------------------------------------------------------------------------------------
__int64 CCal::Get_NeedRawEXP(int iLevel)
{
	// 필요 경험치
	if (iLevel > MAX_LEVEL)
		iLevel = MAX_LEVEL;

	if (iLevel <= 15)
		return (__int64)((iLevel + 3) * (iLevel + 5) * (iLevel + 10) * 0.7f);

	if (iLevel <= 60)
		return (__int64)((iLevel - 5) * (iLevel + 2) * (iLevel + 2) * 2.2f);

	if (iLevel <= 113)
		return (__int64)((iLevel - 11) * (iLevel) * (iLevel + 4) * 2.5f);

	if (iLevel <= 150)
		return (__int64)((iLevel - 31) * (iLevel - 20) * (iLevel + 4) * 3.8f);

	if (iLevel <= 178)
		return (iLevel - 67) * (iLevel - 20) * (iLevel - 10) * 6;

	if (iLevel <= 198)
		return (iLevel - 67) * (iLevel - 20) * (iLevel - 10) * (iLevel - 172);

	return (iLevel - 67) * (iLevel - 24) * (iLevel - 22) * (iLevel - 150) - 25440;
}

//-------------------------------------------------------------------------------------------------
int CCal::Get_RewardVALUE(BYTE btEquation, int S_REWARD, CUserDATA* pUSER, short nDupCNT)
{
	int iR = 0;

	switch (btEquation) {
	case 0:	// 경험치 기준값 우선 
		iR = ((S_REWARD + 30) * (pUSER->GetCur_CHARM() + 10) * (::Get_WorldREWARD()) * (pUSER->GetCur_FAME() + 20) /
			(pUSER->GetCur_LEVEL() + 70) / 30000) + S_REWARD;
		break;
	case 1:	// 경험치 레벨비율
		iR = S_REWARD * (pUSER->GetCur_LEVEL() + 3) * (pUSER->GetCur_LEVEL() + pUSER->GetCur_CHARM() / 2 + 40) * (::Get_WorldREWARD()) / 10000;
		break;
	case 2:	// 돈 횟수
		iR = S_REWARD * nDupCNT;
		break;
	case 3:	// 돈 기준값
	case 5:	// 아이템 기준값
		iR = ((S_REWARD + 20) * (pUSER->GetCur_CHARM() + 10) * (::Get_WorldREWARD()) * (pUSER->GetCur_FAME() + 20) /
			(pUSER->GetCur_LEVEL() + 70) / 30000) + S_REWARD;
		break;
	case 4:	// 돈 레벨 비율
		iR = (S_REWARD + 2) * (pUSER->GetCur_LEVEL() + pUSER->GetCur_CHARM() + 40) * (pUSER->GetCur_FAME() + 40) * (::Get_WorldREWARD()) / 140000;
		break;
	case 6:	// 아이템 레벨비율
		iR = ((S_REWARD + 20) * (pUSER->GetCur_LEVEL() + pUSER->GetCur_CHARM()) * (pUSER->GetCur_FAME() + 20) * (::Get_WorldREWARD()) / 3000000) + S_REWARD;
		break;
	}

	return iR;
}

//-------------------------------------------------------------------------------------------------

bool CCal::Get_DropITEM(
	int iLevelDiff,
	CObjMOB* pMobCHAR,
	tagITEM& sITEM,
	int iZoneNO,
	int iDropRate,
	int iCharm)
{
	::ZeroMemory(
		&sITEM,
		sizeof(sITEM));

	if (pMobCHAR == NULL)
		return false;

	int iDrop_VAR = 0;

	if (iLevelDiff < 0)
	{
		iLevelDiff = 0;
	}
	else if (iLevelDiff >= 10)
	{
		return false;
	}


	// ---------------------------------------------------------
	// DROP RATE
	// ---------------------------------------------------------

	if (IsTAIWAN())
	{
		// 대만 6-14 kchs
		if (iLevelDiff < 9)
		{
			iDrop_VAR =
				(int)(
					(
						::Get_WorldDROP() +
						NPC_DROP_ITEM(
							pMobCHAR->Get_CharNO()) -
						(1 + RANDOM(100)) -
						((iLevelDiff + 16) * 3.5f) -
						10 +
						iDropRate
						) *
					0.38f
					);
		}
		else
		{
			iDrop_VAR =
				(int)(
					(
						::Get_WorldDROP() +
						NPC_DROP_ITEM(
							pMobCHAR->Get_CharNO()) -
						(1 + RANDOM(100)) -
						((iLevelDiff + 20) * 5.5f) -
						10 +
						iDropRate
						) *
					0.23f
					);
		}
	}
	else
	{
		iDrop_VAR =
			(int)(
				(
					::Get_WorldDROP() +
					NPC_DROP_ITEM(
						pMobCHAR->Get_CharNO()) -
					(1 + RANDOM(100)) -
					((iLevelDiff + 16) * 3.5f) -
					10 +
					iDropRate
					) *
				0.38f
				);
	}


	if (iDrop_VAR <= 0)
	{
		// 드롭 확률 저조 !!! 생성안됨.
		return false;
	}


	// ---------------------------------------------------------
	// MONEY DROP
	// ---------------------------------------------------------

	if (1 + RANDOM(100) <=
		NPC_DROP_MONEY(
			pMobCHAR->Get_CharNO()))
	{
		int iMoney =
			(
				pMobCHAR->Get_LEVEL() +
				20
				) *
			(
				pMobCHAR->Get_LEVEL() +
				iDrop_VAR +
				40
				) *
			::Get_WorldDROP_M() /
			3200;

		if (iMoney <= 0)
			return false;

		sITEM.m_cType =
			ITEM_TYPE_MONEY;

		sITEM.m_uiMoney =
			iMoney;

		return true;
	}


	// ---------------------------------------------------------
	// DROP TABLE
	// ---------------------------------------------------------

	int iDropTBL = 0;

	if (NPC_DROP_ITEM(
		pMobCHAR->Get_CharNO()) -
		(1 + RANDOM(100)) >= 0)
	{
		iDropTBL =
			NPC_DROP_TYPE(
				pMobCHAR->Get_CharNO());
	}
	else
	{
		iDropTBL =
			iZoneNO;
	}


	int iDropTblIDX =
		(iDrop_VAR > 30)
		? RANDOM(30)
		: RANDOM(iDrop_VAR);


	int iDropITEM =
		DROPITEM_ITEMNO(
			iDropTBL,
			iDropTblIDX);


	if (iDropITEM <= 1000)
	{
		if (iDropITEM >= 1 &&
			iDropITEM <= 4)
		{
			// 다시 계산
			iDropTblIDX =
				26 +
				(iDropITEM * 5) +
				RANDOM(5);

			if (iDropTblIDX >=
				g_TblDropITEM.m_nColCnt)
			{
				return false;
			}


			iDropITEM =
				DROPITEM_ITEMNO(
					iDropTBL,
					iDropTblIDX);


			if (iDropITEM <= 1000)
			{
				return false;
			}
		}
		else
		{
			return false;
		}
	}


	// ---------------------------------------------------------
	// ITEM AANMAKEN
	// ---------------------------------------------------------

	sITEM.m_cType =
		(BYTE)(
			iDropITEM /
			1000
			);

	sITEM.m_nItemNo =
		iDropITEM %
		1000;


	int iTEMP = 0;


	// ---------------------------------------------------------
	// STACKABLE ITEMS
	// ---------------------------------------------------------

	if (sITEM.GetTYPE() >= ITEM_TYPE_ETC &&
		sITEM.GetTYPE() != ITEM_TYPE_RIDE_PART)
	{
		int iRoll =
			1 +
			RANDOM(100);


		// Base ETC quantity distribution.
		if (iRoll <= 15)
			sITEM.m_uiQuantity = 1;		// 15%

		else if (iRoll <= 40)
			sITEM.m_uiQuantity = 2;		// 25%

		else if (iRoll <= 65)
			sITEM.m_uiQuantity = 3;		// 25%

		else if (iRoll <= 82)
			sITEM.m_uiQuantity = 4;		// 17%

		else if (iRoll <= 92)
			sITEM.m_uiQuantity = 5;		// 10%

		else if (iRoll <= 96)
			sITEM.m_uiQuantity = 6;		// 4%

		else if (iRoll <= 98)
			sITEM.m_uiQuantity = 7;		// 2%

		else if (iRoll <= 99)
			sITEM.m_uiQuantity = 8;		// 1%

		else
			sITEM.m_uiQuantity = 10;		// 1%


		// Higher Drop Rate gives an extra chance
		// to increase stack quantity by +2.
		if (iDropRate > 0)
		{
			int iBonusChance =
				iDropRate *
				2;

			if (iBonusChance > 60)
				iBonusChance = 60;

			if ((1 + RANDOM(100)) <= iBonusChance)
			{
				sITEM.m_uiQuantity += 2;
			}
		}


		// ETC stack cap.
		if (sITEM.m_uiQuantity > 10)
			sITEM.m_uiQuantity = 10;
	}


	// ---------------------------------------------------------
	// USE ITEMS
	// ---------------------------------------------------------

	else if (
		sITEM.GetTYPE() >= ITEM_TYPE_USE &&
		sITEM.GetTYPE() != ITEM_TYPE_RIDE_PART)
	{
		sITEM.m_uiQuantity = 1;
	}


	// ---------------------------------------------------------
	// EQUIPMENT
	// ---------------------------------------------------------

	else
	{
		sITEM.m_uiQuantity = 1;


		short nRareType =
			ITEM_RARE_TYPE(
				sITEM.GetTYPE(),
				sITEM.GetItemNO());



		const bool bCanHaveSocket =
			sITEM.GetTYPE() == ITEM_TYPE_WEAPON ||
			sITEM.GetTYPE() == ITEM_TYPE_SUBWPN ||
			sITEM.GetTYPE() == ITEM_TYPE_JEWEL;



		if (!bCanHaveSocket &&
			(nRareType == 1 ||
				nRareType == 2))
		{
			nRareType = 0;
		}


		bool bCalculateStat = false;


		switch (nRareType)
		{
			// -------------------------------------------------
			// RARE STAT ITEM
			// -------------------------------------------------

		case 3:
		{
			sITEM.m_bHasSocket = 0;


			sITEM.m_nGEM_OP =
				100 +
				RANDOM(41);

			// Appraisal vereist.
			sITEM.m_bIsAppraisal = 0;

			break;
		}


		// -------------------------------------------------
		// GEGARANDEERDE SOCKET
		// -------------------------------------------------

		case 1:
		{
			if (bCanHaveSocket)
			{
				sITEM.m_bHasSocket = 1;

				// Socketitem mag geen random stat hebben.
				sITEM.m_nGEM_OP = 0;

				// Geen appraisal nodig.
				sITEM.m_bIsAppraisal = 1;
			}
			else
			{
				bCalculateStat = true;
			}

			break;
		}


		// -------------------------------------------------
		// SOCKETKANS
		// -------------------------------------------------

		case 2:
		{
			if (bCanHaveSocket &&
				ITEM_QUALITY(
					sITEM.GetTYPE(),
					sITEM.GetItemNO()
				) +
				60 -
				RANDOM(400) >
				0)
			{
				sITEM.m_bHasSocket = 1;

				// Socket en stat mogen nooit samen voorkomen.
				sITEM.m_nGEM_OP = 0;

				// Geen appraisal nodig.
				sITEM.m_bIsAppraisal = 1;
			}
			else
			{

				bCalculateStat = true;
			}

			break;
		}


		// -------------------------------------------------
		// NORMAAL STAT ITEM
		// -------------------------------------------------

		case 0:
		default:
		{
			bCalculateStat = true;
			break;
		}
		}


		// -----------------------------------------------------
		// RANDOM STAT BEREKENEN
		// -----------------------------------------------------

		if (bCalculateStat &&
			!sITEM.m_bHasSocket)
		{
			iTEMP =
				1 +
				RANDOM(100);



			if (sITEM.GetTYPE() !=
				ITEM_TYPE_JEWEL)
			{
				int iITEM_OP =
					(int)(
						(
							(
								pMobCHAR
								->Get_LEVEL() *
								0.4f +
								(
									NPC_DROP_ITEM(
										pMobCHAR
										->Get_CharNO()
									) -
									35
									) *
								4 +
								80 -
								iTEMP +
								iCharm
								) *
							24 /
							(
								iTEMP +
								13
								)
							) -
						100
						);


				if (iITEM_OP > 0)
				{

					const int iAppraisalChance =
						(iDropRate > 0)
						? 70
						: 35;


					if ((1 + RANDOM(100)) <=
						iAppraisalChance)
					{

						sITEM.m_nGEM_OP =
							1 +
							(RANDOM(100) * 3) +
							RANDOM(3);
					}
					else
					{
						sITEM.m_nGEM_OP = 0;
					}
				}
				else
				{
					sITEM.m_nGEM_OP = 0;
				}
			}



			if (sITEM.m_nGEM_OP != 0)
			{
				sITEM.m_bIsAppraisal = 0;
			}
			else
			{
				sITEM.m_bIsAppraisal = 1;
			}
		}


		// -----------------------------------------------------
		// SOCKET SAFETY
		// -----------------------------------------------------

		if (sITEM.m_bHasSocket)
		{
			sITEM.m_nGEM_OP = 0;
			sITEM.m_bIsAppraisal = 1;
		}


		if (!bCanHaveSocket)
		{
			sITEM.m_bHasSocket = 0;
		}


		// -----------------------------------------------------
		// DURABILITY
		// -----------------------------------------------------

		iTEMP =
			(int)(
				ITEM_DURABITY(
					sITEM.GetTYPE(),
					sITEM.GetItemNO()
				) *
				(
					pMobCHAR->Get_LEVEL() *
					0.3f +
					NPC_DROP_ITEM(
						pMobCHAR->Get_CharNO()
					) *
					2 +
					320
					) *
				0.5f /
				(
					RANDOM(100) +
					201
					)
				);


		if (iTEMP > 100)
			iTEMP = 100;

		if (iTEMP < 0)
			iTEMP = 0;


		sITEM.m_cDurability =
			(BYTE)iTEMP;


		// -----------------------------------------------------
		// LIFE
		// -----------------------------------------------------

		iTEMP =
			(int)(
				(
					NPC_DROP_ITEM(
						pMobCHAR->Get_CharNO()
					) +
					200
					) *
				80 /
				(
					31 +
					RANDOM(100)
					)
				);


		if (iTEMP > MAX_ITEM_LIFE)
			iTEMP = MAX_ITEM_LIFE;

		if (iTEMP < 0)
			iTEMP = 0;


		sITEM.m_nLife =
			iTEMP;


		// -----------------------------------------------------
		// REFINE GRADE
		// -----------------------------------------------------

		if (IsTAIWAN())
		{
			// 05.05.25 대만 오베 이후에는 재련 없다
			sITEM.m_cGrade = 0;
		}
		else
		{
			switch (sITEM.GetTYPE())
			{
			case ITEM_TYPE_WEAPON:
			case ITEM_TYPE_SUBWPN:
			case ITEM_TYPE_HELMET:
			case ITEM_TYPE_ARMOR:
			case ITEM_TYPE_GAUNTLET:
			case ITEM_TYPE_BOOTS:
			case ITEM_TYPE_RIDE_PART:
			{
				iTEMP =
					1 +
					RANDOM(100);


				int iITEM_GRADE =
					(int)(
						(
							(
								NPC_DROP_ITEM(
									pMobCHAR
									->Get_CharNO()
								) -
								5
								) *
							3 +
							150 -
							pMobCHAR
							->Get_LEVEL() *
							1.5f -
							iTEMP +
							iCharm
							) *
						0.4f /
						(
							iTEMP +
							30
							)
						) -
					1;


				if (iITEM_GRADE >= 1)
				{
					if (iITEM_GRADE >= 3)
					{
						sITEM.m_cGrade = 3;
					}
					else
					{
						sITEM.m_cGrade =
							(BYTE)iITEM_GRADE;
					}
				}

				break;
			}
			}
		}
	}
	return true;
}


/*

bool CCal::Get_DropITEM(int iLevelDiff, CObjMOB* pMobCHAR, tagITEM& sITEM, int iZoneNO, int iDropRate, int iCharm)
{
	int iDrop_VAR;

	if (iLevelDiff < 0)
		iLevelDiff = 0;
	else
		if (iLevelDiff >= 10)
			return false;


	iDrop_VAR = (int)((::Get_WorldDROP() + NPC_DROP_ITEM(pMobCHAR->Get_CharNO()) - (1 + RANDOM(100)) - ((iLevelDiff + 16) * 3.5f) - 10 + iDropRate) * 0.38f); // * ( NPC_DROP_MONEY( pMobCHAR->Get_CharNO() ) + 30 ) / 130;

	if (iDrop_VAR <= 0) {
		// 드롭 확률 저조 !!! 생성안됨.
		return false;
	}

	if (1 + RANDOM(100) <= NPC_DROP_MONEY(pMobCHAR->Get_CharNO())) {
		// 돈생성
		// DROP_MONEY_Q = { (MOP_LV + 20) * (MOP_LV + DROP_ VAR +40) * WORLD_DROP_M / 3200 }
		int iMoney = (pMobCHAR->Get_LEVEL() + 20) * (pMobCHAR->Get_LEVEL() + iDrop_VAR + 40) * ::Get_WorldDROP_M() / 3200;
		if (iMoney <= 0)
			return false;

		sITEM.m_cType = ITEM_TYPE_MONEY;
		sITEM.m_uiMoney = iMoney;

		return true;
	}

	int iDropTBL;
	if (NPC_DROP_ITEM(pMobCHAR->Get_CharNO()) - (1 + RANDOM(100)) >= 0) {
		iDropTBL = NPC_DROP_TYPE(pMobCHAR->Get_CharNO());
	}
	else {
		iDropTBL = iZoneNO;
	}

	int iDropTblIDX = (iDrop_VAR > 30) ? RANDOM(30) : RANDOM(iDrop_VAR);
	int iDropITEM = DROPITEM_ITEMNO(iDropTBL, iDropTblIDX);
	if (iDropITEM <= 1000) {
		if (iDropITEM >= 1 && iDropITEM <= 4) {
			// 다시 계산
			iDropTblIDX = 26 + (iDropITEM * 5) + RANDOM(5);
			if (iDropTblIDX >= g_TblDropITEM.m_nColCnt) {
				// 테이블 컬럼 갯수 초과...
				return false;
			}
			iDropITEM = DROPITEM_ITEMNO(iDropTBL, iDropTblIDX);
			if (iDropITEM <= 1000) {
				// 없다 !
				return false;
			}
		}
		else {
			// 없다 !
			return false;
		}
	}

	::ZeroMemory(&sITEM, sizeof(sITEM));
	sITEM.m_cType = (BYTE)(iDropITEM / 1000);
	sITEM.m_nItemNo = iDropITEM % 1000;

	int iTEMP;
	if (sITEM.GetTYPE() >= ITEM_TYPE_ETC && sITEM.GetTYPE() != ITEM_TYPE_RIDE_PART) { // ITEM_TYPE_RIDE_PART은 제외해야 함
		// 기타 아이템일경우 갯수 계산, 그외는 무조건 1
		// DROP_ITEM_Q = 1 + { (MOP_LV+10)/8 + RAN(1~100)/4 } * 1 / { DROP_VAR + 4 } 

		if (iCharm <= 299)
		{
			sITEM.m_uiQuantity = 1 + RANDOM(3) + ((pMobCHAR->Get_LEVEL() + 10) / 9 + (1 + RANDOM(20)) + iDropRate) / (iDrop_VAR + 4);
		}
		else if (iCharm >= 300)
		{
			sITEM.m_uiQuantity = 1 + RANDOM(4) + ((pMobCHAR->Get_LEVEL() + 10) / 9 + (1 + RANDOM(20)) + iDropRate) / (iDrop_VAR + 4);
		}
		else
		{
			sITEM.m_uiQuantity = 1 + RANDOM(2) + ((pMobCHAR->Get_LEVEL() + 10) / 9 + (1 + RANDOM(20)) + iDropRate) / (iDrop_VAR + 4);
		}




		if (sITEM.m_uiQuantity > 10)
			sITEM.m_uiQuantity = 10;
	}
	else
		if (sITEM.GetTYPE() >= ITEM_TYPE_USE && sITEM.GetTYPE() != ITEM_TYPE_RIDE_PART) { // ITEM_TYPE_RIDE_PART은 제외해야 함
			sITEM.m_uiQuantity = 1;
		}
		else {
			// 소켓 갯수 :: 05.05.25 대만 오베이후에는 드롭 아이템에 소켓 없다.
			// short nRareType = IsTAIWAN() ? 0 : ITEM_RARE_TYPE( sITEM.GetTYPE(), sITEM.GetItemNO() );
			short nRareType = ITEM_RARE_TYPE(sITEM.GetTYPE(), sITEM.GetItemNO());

			switch (nRareType) {
			case 3:	// 대만 레어 아이템 
				sITEM.m_nGEM_OP = 100 + RANDOM(41);
				break;
			case 1:	// 무조건

				sITEM.m_bHasSocket = sITEM.m_nGEM_OP ? 0 : 1;
				sITEM.m_bIsAppraisal = sITEM.m_nGEM_OP ? 0 : 1;
				break;
			case 2:	// 계산
				if (ITEM_QUALITY(sITEM.GetTYPE(), sITEM.GetItemNO()) + 60 - RANDOM(400) > 0) {
					sITEM.m_bHasSocket = sITEM.m_nGEM_OP ? 0 : 1;
					sITEM.m_bIsAppraisal = sITEM.m_nGEM_OP ? 0 : 1;
					break;
				}
			case 0:
			{
				iTEMP = 1 + RANDOM(100);
				if (sITEM.GetTYPE() != ITEM_TYPE_JEWEL) {
					// 장비는 각 stb의 기본 품질 값을 설정.
					int iITEM_OP = (int)(((pMobCHAR->Get_LEVEL() * 0.4f + (NPC_DROP_ITEM(pMobCHAR->Get_CharNO()) - 35) * 4 + 80 - iTEMP + iCharm) * 24 / (iTEMP + 13)) - 100);
					if (iITEM_OP > 0)
					{

						if (pMobCHAR->Get_LEVEL() < 230)
							sITEM.m_nGEM_OP = iITEM_OP % (pMobCHAR->Get_LEVEL() + 70);
						else
							sITEM.m_nGEM_OP = iITEM_OP % 301;

						sITEM.m_bIsAppraisal = sITEM.m_nGEM_OP ? 0 : 1;
					}
				}
				break;
			}
			}

			// 내구도 결정
			iTEMP = (int)(ITEM_DURABITY(sITEM.GetTYPE(), sITEM.GetItemNO()) * (pMobCHAR->Get_LEVEL() * 0.3f + NPC_DROP_ITEM(pMobCHAR->Get_CharNO()) * 2 + 320) * 0.5f / (RANDOM(100) + 201));
			if (iTEMP > 100) iTEMP = 100;
			sITEM.m_cDurability = iTEMP;

			// 수명 결정
			iTEMP = (int)((NPC_DROP_ITEM(pMobCHAR->Get_CharNO()) + 200) * 80 / (31 + RANDOM(100)));
			if (iTEMP > MAX_ITEM_LIFE) iTEMP = MAX_ITEM_LIFE;
			sITEM.m_nLife = iTEMP;


			switch (sITEM.GetTYPE())
			{
			case ITEM_TYPE_WEAPON:
			case ITEM_TYPE_SUBWPN:
			case ITEM_TYPE_HELMET:
			case ITEM_TYPE_ARMOR:
			case ITEM_TYPE_GAUNTLET:
			case ITEM_TYPE_BOOTS:
			case ITEM_TYPE_RIDE_PART:
			{
				// 제련등급 결정.
				iTEMP = 1 + RANDOM(100);
				// ITEM_GRADE = [ { (DROP_ITEM-5)*3 + 150 - MOB_LV*1.5 - TEMP + CHA } * 0.4 / ( TEMP + 30 ) ] - 1
				int iITEM_GRADE = (int)(((NPC_DROP_ITEM(pMobCHAR->Get_CharNO()) - 5) * 3 + 150 - pMobCHAR->Get_LEVEL() * 1.5f - iTEMP + iCharm) * 0.4f / (iTEMP + 30)) - 1;
				if (iITEM_GRADE >= 1) {
					if (iITEM_GRADE >= 3)
						sITEM.m_cGrade = 3;
					else
						sITEM.m_cGrade = iITEM_GRADE;
				}
				break;
			}
			}

		}
	return true;
}
*/


//-------------------------------------------------------------------------------------------------
// iGiveDamage = 공격자가준 데미지
__int64 CCal::Get_EXP(CObjCHAR* pAtkCHAR, CObjCHAR* pDefCHAR, int iGiveDamage)
{
	__int64 iGAB, iEXP;

	iGAB = pAtkCHAR->Get_LEVEL() - pDefCHAR->Get_LEVEL();
	if (IsTAIWAN()) // 대만 6-13 kchs
	{
		if (iGiveDamage > pDefCHAR->Get_MaxHP() * 1.15f)
			iGiveDamage = (int)(pDefCHAR->Get_MaxHP() * 1.15f);

		if (iGAB <= 3) {
			iEXP = (__int64)((float)((pDefCHAR->Get_LEVEL() + 3) * pDefCHAR->Get_GiveEXP() *
				(iGiveDamage + pDefCHAR->Get_MaxHP() / 15.f + 30)) * ::Get_WorldEXP() / (pDefCHAR->Get_MaxHP()) / 370.f);
		}
		else if (iGAB >= 4 && iGAB < 9) {
			iEXP = (__int64)((float)((pDefCHAR->Get_LEVEL() + 3) * pDefCHAR->Get_GiveEXP() *
				(iGiveDamage + pDefCHAR->Get_MaxHP() / 15.f + 30)) * ::Get_WorldEXP() / pDefCHAR->Get_MaxHP() / (iGAB + 3) / 60.f);
		}
		else {
			// 대만 6-13 kchs
			iEXP = (__int64)((float)((pDefCHAR->Get_LEVEL() + 3) * pDefCHAR->Get_GiveEXP() *
				(iGiveDamage + pDefCHAR->Get_MaxHP() / 15.f + 30)) * ::Get_WorldEXP() / pDefCHAR->Get_MaxHP() / (iGAB + 3) / 180.f);
		}
	}
	else
	{
		if (iGAB <= 3) {
			iEXP = (__int64)((float)((pDefCHAR->Get_LEVEL() + 3) * pDefCHAR->Get_GiveEXP() *
				(iGiveDamage + pDefCHAR->Get_MaxHP() / 15.f + 30)) * ::Get_WorldEXP() / (pDefCHAR->Get_MaxHP()) / 370.f);
		}
		else {
			iEXP = (__int64)((float)((pDefCHAR->Get_LEVEL() + 3) * pDefCHAR->Get_GiveEXP() *
				(iGiveDamage + pDefCHAR->Get_MaxHP() / 15.f + 30)) * ::Get_WorldEXP() / pDefCHAR->Get_MaxHP() / (iGAB + 3) / 60.f);
		}

	}

	if (iEXP < 1)
		iEXP = 1;

	return iEXP;
}


//-------------------------------------------------------------------------------------------------
// 공격 성공도
int CCal::Get_SuccessRATE(CObjCHAR* pATK, CObjCHAR* pDEF)	// , int &iCriticalSUC )
{
	int iRAND1, iRAND2;
	int iSuccess;

	if (pATK->IsUSER()) {
		if (pDEF->IsUSER()) {
			// PVP일경우 성공 확률...
			iRAND1 = 1 + RANDOM(100);
			if (IsTAIWAN())
			{
				// 대만 2005.06.08 kchs
				iSuccess = (int)(90 - ((pATK->Get_HIT() + pDEF->Get_AVOID()) / pATK->Get_HIT()) * 40.f + iRAND1);
			}
			else
			{
				// SUC= [40-{(A_HIT+D_AVO)/ D_AVO }*60+RAN(1~100)] (대만 2005.06.01)
				iSuccess = (int)(40 - ((pATK->Get_HIT() + pDEF->Get_AVOID()) / pATK->Get_AVOID()) * 60.f + iRAND1);	// (IROSE2005.05.13)
			}

		}
		else {
			iRAND1 = 1 + RANDOM(50);//1+RANDOM(100) * 0.6f;
			iRAND2 = 1 + RANDOM(60);//1+RANDOM(100) * 0.7f;
			iSuccess = (int)((pATK->Get_LEVEL() + 10) - pDEF->Get_LEVEL() * 1.1f + (iRAND1/* *0.6f */));
			if (iSuccess <= 0)
				return 0;

			return (int)(iSuccess * (pATK->Get_HIT() * 1.1f - pDEF->Get_AVOID() * 0.93f + iRAND2 /* *0.7f */ + 5 + pATK->Get_LEVEL() * 0.2f) / 80.f);
		}
	}
	else {
		if (IsTAIWAN()) {
			iRAND1 = 1 + RANDOM(100);
			iSuccess = 138 - ((float)(pATK->Get_HIT() + pDEF->Get_AVOID()) / pATK->Get_HIT()) * 75.0f + iRAND1; // 2005-7-13 kchs 
		}
		else {
			iRAND1 = 1 + RANDOM(50);//1+RANDOM(100) * 0.6f;
			iRAND2 = 1 + RANDOM(60);//1+RANDOM(100) * 0.7f;
			iSuccess = (int)((pATK->Get_LEVEL() + 10) - pDEF->Get_LEVEL() * 1.1f + (iRAND1/* *0.6f */));
			if (iSuccess <= 0)
				return 0;

			return (int)(iSuccess * (pATK->Get_HIT() * 1.1f - pDEF->Get_AVOID() * 0.93f + iRAND2 /* *0.7f */ + 5 + pATK->Get_LEVEL() * 0.2f) / 80.f);
		}
	}

	return iSuccess;
}

//-------------------------------------------------------------------------------------------------
// 일반 물리 데미지 계산식...
WORD CCal::Get_BasicDAMAGE(CObjCHAR* pATK, CObjCHAR* pDEF, WORD wHitCNT, int iSuc)
{
	int iDamage, iCriSuc;

	if (IsTAIWAN())
	{
		iCriSuc =
			(int)(
				28 -
				(
					(pATK->Get_CRITICAL() / 2.f + pATK->Get_LEVEL()) /
					(pATK->Get_LEVEL() + 8)
					) * 20
				) +
			1 +
			RANDOM(100);
	}
	else
	{
		iCriSuc =
			(int)(
				(
					(1 + RANDOM(100)) * 3 +
					pATK->Get_LEVEL() +
					30
					) *
				16 /
				(pATK->Get_CRITICAL() + 70)
				);
	}


	// Hit reaction chance.
	int iHitActRATE =
		(28 - iCriSuc) *
		(pATK->Get_ATK() + 20) /
		(pDEF->Get_DEF() + 5);


	// ---------------------------------------------------------
	// CRITICAL DAMAGE
	// ---------------------------------------------------------

	if (iCriSuc < 20)
	{
		if (pATK->IsUSER() && pDEF->IsUSER())
		{
			// PvP
			if (IsTAIWAN())
			{
				iDamage =
					(int)(
						pATK->Get_ATK() *
						(pDEF->Get_LEVEL() / pATK->Get_LEVEL()) *
						(iSuc * 0.05f + 29) *
						(2.4f * pATK->Get_ATK() - pDEF->Get_DEF() + 180) /
						(
							1.1f * pDEF->Get_DEF() +
							pDEF->Get_AVOID() * 0.3f +
							50
							) /
						60.f
						);
			}
			else
			{
				iDamage =
					(int)(
						pATK->Get_ATK() *
						(iSuc * 0.05f + 35) *
						(pATK->Get_ATK() - pDEF->Get_DEF() + 430) /
						(
							(
								pDEF->Get_DEF() +
								pDEF->Get_AVOID() * 0.4f +
								10
								) *
							300
							) +
						25
						);
			}
		}
		else
		{
			// PvE
			if (IsTAIWAN())
			{
				iDamage =
					(int)(
						pATK->Get_ATK() *
						(iSuc * 0.05f + 29) *
						(2.4f * pATK->Get_ATK() - pDEF->Get_DEF() + 180) /
						(
							1.1f * pDEF->Get_DEF() +
							pDEF->Get_AVOID() * 0.3f +
							50
							) /
						85.f
						);
			}
			else
			{
				// Original non-Taiwan PvE critical formula.
				iDamage =
					(int)(
						pATK->Get_ATK() *
						(iSuc * 0.05f + 29) *
						(pATK->Get_ATK() - pDEF->Get_DEF() + 230) /
						(
							(
								pDEF->Get_DEF() +
								pDEF->Get_AVOID() * 0.3f +
								5
								) *
							100
							)
						);
			}
		}


		// Additional damage.
		if (FLAG_ING_DUMMY_DAMAGE &
			pATK->GetIngDurationStateFLAG())
		{
			iDamage +=
				(int)(
					iDamage *
					SKILL_POWER(
						pATK->GetIngDurationStateSKILL(
							ING_DUMMY_DAMAGE
						)
					) /
					100.f
					);
		}


		iDamage *= wHitCNT;


		if (iDamage < 10)
		{
			iDamage = 10;
		}
		else
		{
			if (pATK->IsUSER() && pDEF->IsUSER())
			{
				int iMaxDmg =
					(int)(
						pDEF->Get_MaxHP() *
						0.35f
						);

				if (iDamage > iMaxDmg)
					iDamage = iMaxDmg;
			}
			else
			{
				if (iDamage > MAX_DAMAGE)
					iDamage = MAX_DAMAGE;
			}
		}


		iDamage |= DMG_BIT_CRITICAL;
	}


	// ---------------------------------------------------------
	// NORMAL DAMAGE
	// ---------------------------------------------------------

	else
	{
		if (pATK->IsUSER() && pDEF->IsUSER())
		{
			// PvP
			if (IsTAIWAN())
			{
				iDamage =
					(int)(
						pATK->Get_ATK() *
						(pDEF->Get_LEVEL() / pATK->Get_LEVEL()) *
						(iSuc * 0.03f + 26) *
						(1.8f * pATK->Get_ATK() - pDEF->Get_DEF() + 150) /
						(
							1.1f * pDEF->Get_DEF() +
							pDEF->Get_AVOID() * 0.4f +
							50
							) /
						126.f
						);
			}
			else
			{
				iDamage =
					(int)(
						pATK->Get_ATK() *
						(iSuc * 0.05f + 25) *
						(pATK->Get_ATK() - pDEF->Get_DEF() + 400) /
						(
							(
								pDEF->Get_DEF() +
								pDEF->Get_AVOID() * 0.4f +
								5
								) *
							420
							) +
						20
						);
			}
		}
		else
		{
			// PvE
			if (IsTAIWAN())
			{
				// LunaROSE working basic PvE fix.
				// Original divisor: 145
				// New divisor: 45
				iDamage =
					(int)(
						pATK->Get_ATK() *
						(iSuc * 0.03f + 26) *
						(1.8f * pATK->Get_ATK() - pDEF->Get_DEF() + 150) /
						(
							1.1f * pDEF->Get_DEF() +
							pDEF->Get_AVOID() * 0.4f +
							50
							) /
						45.f
						);
			}
			else
			{
				// Original non-Taiwan PvE formula.
				iDamage =
					(int)(
						pATK->Get_ATK() *
						(iSuc * 0.03f + 26) *
						(pATK->Get_ATK() - pDEF->Get_DEF() + 250) /
						(
							(
								pDEF->Get_DEF() +
								pDEF->Get_AVOID() * 0.4f +
								5
								) *
							145
							)
						);
			}
		}


		// Additional damage.
		if (FLAG_ING_DUMMY_DAMAGE &
			pATK->GetIngDurationStateFLAG())
		{
			iDamage +=
				(int)(
					iDamage *
					SKILL_POWER(
						pATK->GetIngDurationStateSKILL(
							ING_DUMMY_DAMAGE
						)
					) /
					100.f
					);
		}


		iDamage *= wHitCNT;


		if (iDamage < 5)
		{
			iDamage = 5;
		}
		else
		{
			if (pATK->IsUSER() && pDEF->IsUSER())
			{
				int iMaxDmg =
					(int)(
						pDEF->Get_MaxHP() *
						0.25f
						);

				if (iDamage > iMaxDmg)
					iDamage = iMaxDmg;
			}
			else
			{
				if (iDamage > MAX_DAMAGE)
					iDamage = MAX_DAMAGE;
			}
		}
	}


	return
		(iHitActRATE >= 10)
		? (DMG_BIT_HITTED | iDamage)
		: iDamage;
}

//-------------------------------------------------------------------------------------------------
// 마법 데미지
WORD CCal::Get_MagicDAMAGE(CObjCHAR* pATK, CObjCHAR* pDEF, WORD wHitCNT, int iSuc)
{
	int iDamage, iCriSuc;

	iCriSuc = (int)(
		((1 + RANDOM(100)) * 3 + pATK->Get_LEVEL() + 30) *
		16 /
		(pATK->Get_CRITICAL() + 70)
		);

	// Hit reaction chance.
	int iHitActRATE =
		(28 - iCriSuc) *
		(pATK->Get_ATK() + 20) /
		(pDEF->Get_RES() + 5);


	// ---------------------------------------------------------
	// CRITICAL DAMAGE
	// ---------------------------------------------------------

	if (iCriSuc < 20)
	{
		if (pATK->IsUSER() && pDEF->IsUSER())
		{
			// PvP critical magic damage.
			if (IsTAIWAN())
			{
				iDamage = (int)(
					pATK->Get_ATK() *
					(pDEF->Get_LEVEL() / pATK->Get_LEVEL()) *
					(iSuc * 0.05f + 25) *
					(2.4f * pATK->Get_ATK() - pDEF->Get_DEF() + 180) /
					(1.1f * pDEF->Get_RES() + pDEF->Get_AVOID() * 0.3f + 50) /
					60.f
					);
			}
			else
			{
				iDamage = (int)(
					pATK->Get_ATK() *
					(iSuc * 0.08f + 33) *
					(pATK->Get_ATK() - pDEF->Get_DEF() + 340) /
					(
						(pDEF->Get_RES() + pDEF->Get_AVOID() * 0.3f + 20) *
						360
						) +
					25
					);
			}
		}
		else
		{
			// PvE critical magic damage.
			if (IsTAIWAN())
			{
				iDamage = (int)(
					pATK->Get_ATK() *
					(iSuc * 0.05f + 25) *
					(2.4f * pATK->Get_ATK() - pDEF->Get_DEF() + 180) /
					(1.1f * pDEF->Get_RES() + pDEF->Get_AVOID() * 0.3f + 50) /
					30.f
					);
			}
			else
			{
				// LunaROSE PvE critical magic/basic ranged attack.
				// Old divisor: 200
				// New divisor: 60
				iDamage = (int)(
					pATK->Get_ATK() *
					(iSuc * 0.05f + 33) *
					(pATK->Get_ATK() - pDEF->Get_DEF() * 0.8f + 310) /
					(
						(pDEF->Get_RES() + pDEF->Get_AVOID() * 0.3f + 5) *
						60
						)
					);
			}
		}


		// Additional damage skill.
		if (FLAG_ING_DUMMY_DAMAGE &
			pATK->GetIngDurationStateFLAG())
		{
			iDamage += (int)(
				iDamage *
				SKILL_POWER(
					pATK->GetIngDurationStateSKILL(
						ING_DUMMY_DAMAGE
					)
				) /
				100.f
				);
		}


		iDamage *= wHitCNT;


		if (iDamage < 10)
		{
			iDamage = 10;
		}
		else
		{
			if (pATK->IsUSER() && pDEF->IsUSER())
			{
				int iMaxDmg =
					(int)(
						pDEF->Get_MaxHP() *
						0.35f
						);

				if (iDamage > iMaxDmg)
					iDamage = iMaxDmg;
			}
			else
			{
				if (iDamage > MAX_DAMAGE)
					iDamage = MAX_DAMAGE;
			}
		}


		iDamage |= DMG_BIT_CRITICAL;
	}


	// ---------------------------------------------------------
	// NORMAL DAMAGE
	// ---------------------------------------------------------

	else
	{
		if (pATK->IsUSER() && pDEF->IsUSER())
		{
			// PvP normal magic damage.
			if (IsTAIWAN())
			{
				iDamage = (int)(
					pATK->Get_ATK() *
					(pDEF->Get_LEVEL() - pATK->Get_LEVEL()) *
					(iSuc * 0.03f + 25) *
					(1.8f * pATK->Get_ATK() - pDEF->Get_DEF() + 150) /
					(1.1f * pDEF->Get_RES() + pDEF->Get_AVOID() * 0.4f + 50) /
					80.f
					);
			}
			else
			{
				iDamage = (int)(
					pATK->Get_ATK() *
					(iSuc * 0.06f + 29) *
					(pATK->Get_ATK() - pDEF->Get_DEF() * 0.8f + 350) /
					(
						(pDEF->Get_RES() + pDEF->Get_AVOID() * 0.3f + 5) *
						640
						) +
					20
					);
			}
		}
		else
		{
			// PvE normal magic damage.
			if (IsTAIWAN())
			{
				iDamage = (int)(
					pATK->Get_ATK() *
					(iSuc * 0.03f + 25) *
					(1.8f * pATK->Get_ATK() - pDEF->Get_DEF() + 150) /
					(1.1f * pDEF->Get_RES() + pDEF->Get_AVOID() * 0.4f + 50) /
					40.f
					);
			}
			else
			{
				// LunaROSE PvE normal magic/basic ranged attack.
				// Old divisor: 280
				// New divisor: 85
				iDamage = (int)(
					pATK->Get_ATK() *
					(iSuc * 0.03f + 30) *
					(pATK->Get_ATK() - pDEF->Get_DEF() * 0.8f + 280) /
					(
						(pDEF->Get_RES() + pDEF->Get_AVOID() * 0.3f + 5) *
						85
						)
					);
			}
		}


		// Additional damage skill.
		if (FLAG_ING_DUMMY_DAMAGE &
			pATK->GetIngDurationStateFLAG())
		{
			iDamage += (int)(
				iDamage *
				SKILL_POWER(
					pATK->GetIngDurationStateSKILL(
						ING_DUMMY_DAMAGE
					)
				) /
				100.f
				);
		}


		iDamage *= wHitCNT;


		if (iDamage < 5)
		{
			iDamage = 5;
		}
		else
		{
			if (pATK->IsUSER() && pDEF->IsUSER())
			{
				int iMaxDmg =
					(int)(
						pDEF->Get_MaxHP() *
						0.25f
						);

				if (iDamage > iMaxDmg)
					iDamage = iMaxDmg;
			}
			else
			{
				if (iDamage > MAX_DAMAGE)
					iDamage = MAX_DAMAGE;
			}
		}
	}


	return
		(iHitActRATE >= 10)
		? (DMG_BIT_HITTED | iDamage)
		: iDamage;
}

//-------------------------------------------------------------------------------------------------
WORD CCal::Get_DAMAGE(CObjCHAR* pATK, CObjCHAR* pDEF, WORD wHitCNT)
{
	int iSuc = Get_SuccessRATE(pATK, pDEF);

	if (iSuc < 20) {
		if ((int)(1 + RANDOM(100) + (pATK->Get_LEVEL() - pDEF->Get_LEVEL()) * 0.6f) < 94)
			return 0;
	}

	if (IsTAIWAN()) {
		// 공격 모션에 타점은 무조건 1개로 취급~
		wHitCNT = 1;
	}

	if (pATK->IsMagicDAMAGE())
		return Get_MagicDAMAGE(pATK, pDEF, wHitCNT, iSuc);

	return Get_BasicDAMAGE(pATK, pDEF, wHitCNT, iSuc);
}

//-------------------------------------------------------------------------------------------------
int CCal::Get_WeaponSkillDAMAGE(
	CObjCHAR* pATK,
	CObjCHAR* pDEF,
	short nSkillIDX,
	int iSuccess)
{
	int iDamage;

	// Weapon skill damage
	if (pATK->IsUSER() && pDEF->IsUSER())
	{
		// PvP: moderate increase
		iDamage = (int)(
			(SKILL_POWER(nSkillIDX) / 100.f) *
			(pDEF->Get_LEVEL() / pATK->Get_LEVEL()) *
			pATK->Get_ATK() *
			(iSuccess * 0.03f + 26) *
			(1.8f * pATK->Get_ATK() - pDEF->Get_DEF() + 150) /
			(1.1f * pDEF->Get_DEF() + pDEF->Get_AVOID() * 0.4f + 50) /
			85.f
			);
	}
	else
	{
		// PvE: stronger increase
		iDamage = (int)(
			(SKILL_POWER(nSkillIDX) / 100.f) *
			pATK->Get_ATK() *
			(iSuccess * 0.03f + 26) *
			(1.8f * pATK->Get_ATK() - pDEF->Get_DEF() + 150) /
			(1.1f * pDEF->Get_DEF() + pDEF->Get_AVOID() * 0.4f + 50) /
			40.f
			);
	}

	return iDamage;
}


int CCal::Get_MagicSkillDAMAGE(
	CObjCHAR* pATK,
	CObjCHAR* pDEF,
	short nSkillIDX,
	int iSuccess)
{
	int iDamage;

	// Magic skill damage
	if (pATK->IsUSER() && pDEF->IsUSER())
	{
		// PvP: moderate increase
		iDamage = (int)(
			(SKILL_POWER(nSkillIDX) / 100.f) *
			(pDEF->Get_LEVEL() / pATK->Get_LEVEL()) *
			pATK->Get_ATK() *
			(iSuccess * 0.03f + 25) *
			(1.8f * pATK->Get_ATK() - pDEF->Get_DEF() + 150) /
			(1.1f * pDEF->Get_RES() + pDEF->Get_AVOID() * 0.4f + 50) /
			80.f
			);
	}
	else
	{
		// PvE: stronger increase
		iDamage = (int)(
			(SKILL_POWER(nSkillIDX) / 100.f) *
			pATK->Get_ATK() *
			(iSuccess * 0.03f + 25) *
			(1.8f * pATK->Get_ATK() - pDEF->Get_DEF() + 150) /
			(1.1f * pDEF->Get_RES() + pDEF->Get_AVOID() * 0.4f + 50) /
			40.f
			);
	}

	return iDamage;
}

WORD CCal::Get_SkillDAMAGE(
	CObjCHAR* pATK,
	CObjCHAR* pDEF,
	short nSkillIDX,
	WORD wHitCNT)
{
	int iDamage;

	if (IsTAIWAN())
	{
		wHitCNT = 1;
	}

	switch (SKILL_DAMAGE_TYPE(nSkillIDX))
	{
	case 1: // Weapon skill
	{
		int iRAND1 = 1 + RANDOM(60);
		int iRAND2 = 1 + RANDOM(70);

		int iSuccess =
			(int)(
				(
					(pATK->Get_LEVEL() + 20) -
					pDEF->Get_LEVEL() +
					iRAND1
					) *
				(
					pATK->Get_HIT() -
					pDEF->Get_AVOID() * 0.6f +
					iRAND2 +
					10
					) /
				110.f
				);

		if (IsTAIWAN())
		{
			if (iSuccess < 20)
				return 0;

			iDamage =
				Get_WeaponSkillDAMAGE(
					pATK,
					pDEF,
					nSkillIDX,
					iSuccess
				);
		}
		else
		{
			if (iSuccess < 20)
			{
				if (iSuccess < 10)
					return 0;

				iDamage =
					(int)(
						(
							(SKILL_POWER(nSkillIDX) * 0.4f) *
							(pATK->Get_ATK() + 50) *
							(
								(1 + RANDOM(30)) +
								pATK->Get_SENSE() * 1.2f +
								340
								)
							) /
						(
							pDEF->Get_DEF() +
							pDEF->Get_RES() +
							20
							) /
						(
							250 +
							pDEF->Get_LEVEL() -
							pATK->Get_LEVEL()
							) +
						20
						);
			}
			else
			{
				if (pATK->IsUSER() &&
					pDEF->IsUSER())
				{
					// PvP
					iDamage =
						(int)(
							(
								(
									SKILL_POWER(nSkillIDX) +
									pATK->Get_ATK() * 0.2f
									) *
								(pATK->Get_ATK() + 60) *
								(
									(1 + RANDOM(30)) +
									pATK->Get_SENSE() * 0.7f +
									370
									)
								) *
							0.01f *
							(
								320 -
								pDEF->Get_LEVEL() +
								pATK->Get_LEVEL()
								) /
							(
								pDEF->Get_DEF() +
								pDEF->Get_RES() * 0.8f +
								pDEF->Get_AVOID() * 0.4f +
								40
								) /
							1050.f +
							60
							);
				}
				else
				{
					// PvE
					iDamage =
						(int)(
							(
								(
									SKILL_POWER(nSkillIDX) +
									pATK->Get_ATK() * 0.2f
									) *
								(pATK->Get_ATK() + 60) *
								(
									(1 + RANDOM(30)) +
									pATK->Get_SENSE() * 0.7f +
									370
									)
								) *
							0.01f *
							(
								120 -
								pDEF->Get_LEVEL() +
								pATK->Get_LEVEL()
								) /
							(
								pDEF->Get_DEF() +
								pDEF->Get_RES() * 0.8f +
								pDEF->Get_AVOID() * 0.4f +
								20
								) /
							85.f +
							20
							);
				}
			}
		}

		break;
	}


	case 2: // Magic skill
	{
		int iRAND1 = 1 + RANDOM(50);
		int iRAND2 = 1 + RANDOM(70);

		int iSuccess =
			(int)(
				(
					(pATK->Get_LEVEL() + 30) -
					pDEF->Get_LEVEL() +
					iRAND1
					) *
				(
					pATK->Get_HIT() -
					pDEF->Get_AVOID() * 0.56f +
					iRAND2 +
					10
					) /
				110.f
				);

		if (IsTAIWAN())
		{
			iDamage =
				Get_MagicSkillDAMAGE(
					pATK,
					pDEF,
					nSkillIDX,
					iSuccess
				);
		}
		else
		{
			if (iSuccess < 20)
			{
				if (iSuccess < 8)
					return 0;

				iDamage =
					(int)(
						(
							SKILL_POWER(nSkillIDX) *
							(
								pATK->Get_ATK() * 0.8f +
								pATK->Get_INT() +
								80
								) *
							(
								(1 + RANDOM(30)) +
								pATK->Get_SENSE() * 1.3f +
								280
								) *
							0.2f
							) /
						(
							pDEF->Get_DEF() * 0.3f +
							pDEF->Get_RES() +
							30
							) /
						(
							250 +
							pDEF->Get_LEVEL() -
							pATK->Get_LEVEL()
							) +
						20
						);
			}
			else
			{
				if (pATK->IsUSER() &&
					pDEF->IsUSER())
				{
					// PvP
					iDamage =
						(int)(
							(
								(
									SKILL_POWER(nSkillIDX) +
									50
									) *
								(
									pATK->Get_ATK() * 0.8f +
									pATK->Get_INT() * 1.2f +
									100
									) *
								(
									(1 + RANDOM(30)) +
									pATK->Get_SENSE() * 0.7f +
									350
									) *
								0.01f
								) *
							(
								380 -
								pDEF->Get_LEVEL() +
								pATK->Get_LEVEL()
								) /
							(
								pDEF->Get_DEF() * 0.4f +
								pDEF->Get_RES() +
								pDEF->Get_AVOID() * 0.3f +
								60
								) /
							1650.f +
							60
							);
				}
				else
				{
					// PvE
					iDamage =
						(int)(
							(
								SKILL_POWER(nSkillIDX) *
								(
									pATK->Get_ATK() * 0.8f +
									pATK->Get_INT() * 1.2f +
									100
									) *
								(
									(1 + RANDOM(30)) +
									pATK->Get_SENSE() * 0.7f +
									350
									) *
								0.01f
								) *
							(
								150 -
								pDEF->Get_LEVEL() +
								pATK->Get_LEVEL()
								) /
							(
								pDEF->Get_DEF() * 0.3f +
								pDEF->Get_RES() +
								pDEF->Get_AVOID() * 0.3f +
								60
								) /
							110.f +
							20
							);
				}
			}
		}

		break;
	}


	case 3: // Unarmed skill
	{
		int iRAND1 = 1 + RANDOM(80);
		int iRAND2 = 1 + RANDOM(50);

		int iSuccess =
			(int)(
				(
					(pATK->Get_LEVEL() + 10) -
					pDEF->Get_LEVEL() +
					iRAND1
					) *
				(
					pATK->Get_HIT() -
					pDEF->Get_AVOID() * 0.5f +
					iRAND2 +
					50
					) /
				90.f
				);

		if (iSuccess < 20)
		{
			if (iSuccess < 6)
				return 0;

			iDamage =
				(int)(
					(
						SKILL_POWER(nSkillIDX) *
						(
							SKILL_POWER(nSkillIDX) +
							pATK->Get_INT() +
							80
							) *
						(
							(1 + RANDOM(30)) +
							pATK->Get_SENSE() * 2 +
							290
							) *
						0.2f
						) /
					(
						pDEF->Get_DEF() * 0.2f +
						pDEF->Get_RES() +
						30
						) /
					(
						250 +
						pDEF->Get_LEVEL() -
						pATK->Get_LEVEL()
						) +
					20
					);
		}
		else
		{
			if (pATK->IsUSER() &&
				pDEF->IsUSER())
			{
				// PvP
				iDamage =
					(int)(
						(
							(
								35 +
								SKILL_POWER(nSkillIDX)
								) *
							(
								SKILL_POWER(nSkillIDX) +
								pATK->Get_INT() +
								140
								) *
							(
								(1 + RANDOM(30)) +
								pATK->Get_SENSE() +
								380
								) *
							0.01f
							) *
						(
							400 -
							pDEF->Get_LEVEL() +
							pATK->Get_LEVEL()
							) /
						(
							pDEF->Get_DEF() * 0.5f +
							pDEF->Get_RES() * 1.2f +
							pDEF->Get_AVOID() * 0.4f +
							20
							) /
						2250.f +
						40
						);
			}
			else
			{
				// PvE
				iDamage =
					(int)(
						(
							(
								35 +
								SKILL_POWER(nSkillIDX)
								) *
							(
								SKILL_POWER(nSkillIDX) +
								pATK->Get_INT() +
								140
								) *
							(
								(1 + RANDOM(30)) +
								pATK->Get_SENSE() +
								380
								) *
							0.01f
							) *
						(
							150 -
							pDEF->Get_LEVEL() +
							pATK->Get_LEVEL()
							) /
						(
							pDEF->Get_DEF() * 0.35f +
							pDEF->Get_RES() * 1.2f +
							pDEF->Get_AVOID() * 0.4f +
							10
							) /
						230.f +
						20
						);
			}
		}

		break;
	}


	default:
	{
		int iRAND1 = 1 + RANDOM(80);
		int iRAND2 = 1 + RANDOM(50);

		int iSuccess =
			(int)(
				(
					(pATK->Get_LEVEL() + 8) -
					pDEF->Get_LEVEL() +
					iRAND1
					) *
				(
					pATK->Get_HIT() -
					pDEF->Get_AVOID() * 0.6f +
					iRAND2 +
					50
					) /
				90.f
				);

		if (iSuccess < 20)
		{
			if (iSuccess < 10)
				return 0;

			iDamage =
				(int)(
					(
						(
							SKILL_POWER(nSkillIDX) +
							40
							) *
						(pATK->Get_ATK() + 40) *
						(
							(1 + RANDOM(30)) +
							pATK->Get_CRITICAL() * 0.2f +
							40
							)
						) *
					0.4f /
					(
						pDEF->Get_DEF() +
						pDEF->Get_RES() * 0.3f +
						pDEF->Get_AVOID() * 0.4f +
						10
						) /
					80.f +
					5
					);
		}
		else
		{
			if (pATK->IsUSER() &&
				pDEF->IsUSER())
			{
				// PvP
				iDamage =
					(int)(
						(
							(
								SKILL_POWER(nSkillIDX) +
								pATK->Get_CRITICAL() * 0.15f +
								40
								) *
							pATK->Get_ATK() *
							(
								(1 + RANDOM(30)) +
								pATK->Get_CRITICAL() * 0.32f +
								35
								)
							) *
						0.01f *
						(
							350 -
							pDEF->Get_LEVEL() +
							pATK->Get_LEVEL()
							) /
						(
							pDEF->Get_DEF() +
							pDEF->Get_RES() * 0.3f +
							pDEF->Get_AVOID() * 0.4f +
							35
							) /
						270.f +
						20
						);
			}
			else
			{
				if (IsTAIWAN())
				{
					iDamage =
						(int)(
							(
								(
									SKILL_POWER(nSkillIDX) +
									pATK->Get_CRITICAL() * 0.15f +
									40
									) *
								(pATK->Get_ATK() + 70) *
								(
									(1 + RANDOM(30)) +
									pATK->Get_CRITICAL() * 0.34f +
									35
									)
								) *
							0.01f *
							(
								200 -
								pDEF->Get_LEVEL() +
								pATK->Get_LEVEL()
								) /
							(
								pDEF->Get_DEF() +
								pDEF->Get_RES() * 0.5f +
								pDEF->Get_AVOID() * 0.4f +
								40
								) /
							65.f +
							20
							);
				}
				else
				{
					iDamage =
						(int)(
							(
								(
									SKILL_POWER(nSkillIDX) +
									pATK->Get_CRITICAL() * 0.15f +
									40
									) *
								pATK->Get_ATK() *
								(
									(1 + RANDOM(30)) +
									pATK->Get_CRITICAL() * 0.32f +
									35
									)
								) *
							0.01f *
							(
								120 -
								pDEF->Get_LEVEL() +
								pATK->Get_LEVEL()
								) /
							(
								pDEF->Get_DEF() +
								pDEF->Get_RES() * 0.3f +
								pDEF->Get_AVOID() * 0.4f +
								10
								) /
							45.f +
							20
							);
				}
			}
		}

		break;
	}
	}


	// Additional skill damage.
	if (FLAG_ING_DUMMY_DAMAGE &
		pATK->GetIngDurationStateFLAG())
	{
		iDamage +=
			(int)(
				iDamage *
				SKILL_POWER(
					pATK->GetIngDurationStateSKILL(
						ING_DUMMY_DAMAGE
					)
				) /
				100.f
				);
	}


	iDamage *= wHitCNT;


	// PvP safety cap.
	if (pATK->IsUSER() &&
		pDEF->IsUSER())
	{
		int iMaxDmg =
			(int)(
				pDEF->Get_MaxHP() *
				0.45f
				);

		if (iDamage > iMaxDmg)
			iDamage = iMaxDmg;
	}
	else
	{
		if (iDamage > MAX_DAMAGE)
			iDamage = MAX_DAMAGE;
	}


	// Hit reaction chance.
	int iHitActRATE =
		iDamage *
		(1 + RANDOM(100) + 100) /
		(pDEF->Get_AVOID() + 40) /
		14;


	return
		(iHitActRATE >= 10)
		? (DMG_BIT_HITTED | iDamage)
		: iDamage;
}


//-------------------------------------------------------------------------------------------------
int CCal::Get_SkillAdjustVALUE(CObjUSER* pCHAR, short nSkillIDX, short nCol, int iSpellerINT)
{
	int iAbilityValue;

#ifndef	__SERVER
	iAbilityValue = pCHAR->GetCur_AbilityValue(SKILL_INCREASE_ABILITY(nSkillIDX, nCol));
#else
	iAbilityValue = pCHAR->Get_AbilityValue(SKILL_INCREASE_ABILITY(nSkillIDX, nCol));
#endif

	return (short)(iAbilityValue * SKILL_CHANGE_ABILITY_RATE(nSkillIDX, nCol) / 100.f + SKILL_INCREASE_ABILITY_VALUE(nSkillIDX, nCol) * (iSpellerINT + 300) / 315.f);
}

//-------------------------------------------------------------------------------------------------
//-------------------------------------------------------------------------------------------------
//-------------------------------------------------------------------------------------------------