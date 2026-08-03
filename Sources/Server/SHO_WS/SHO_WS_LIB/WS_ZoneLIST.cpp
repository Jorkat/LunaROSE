#include "stdAFX.h"
#include "IO_STB.h"
#include "WS_ZoneLIST.h"
#include "../../SHO_GS/SHO_GS_LIB/ETC_Math.h"
#include "CWS_Server.h"
#include "SHO_WS_LIB.h"
#include "WS_ThreadSQL.h"


//---------------------------------------------------------------------------------------
tPOINTF WS_Zone::Get_RevivePOS(tPOINTF PosCUR)
{
	tagEVENTPOS* pEventPos = NULL;
	tagEVENTPOS* pNearestPos = NULL;

	float fDist = 0.0f;
	float fNearestDist = (float)MAX_DWORD;

	tagHASH<tagEVENTPOS*>* pHashNode =
		m_pPosLIST->Search(this->m_HashKeyRevivePOS);

	pEventPos = pHashNode ? pHashNode->m_DATA : NULL;

	while (pEventPos)
	{
		fDist = ::distance_square(
			PosCUR,
			pEventPos->m_Position);

		if (fDist < fNearestDist)
		{
			fNearestDist = fDist;
			pNearestPos = pEventPos;
		}

		pHashNode =
			m_pPosLIST->SearchContinue(
				pHashNode,
				this->m_HashKeyRevivePOS);

		pEventPos =
			pHashNode ? pHashNode->m_DATA : NULL;
	}

	if (pNearestPos == NULL)
	{
		// If no revive position exists, use the zone start position.
		if (m_pStartPOS)
			return m_pStartPOS->m_Position;

		tPOINTF fallbackPos;
		fallbackPos.x = 0.0f;
		fallbackPos.y = 0.0f;

		LogString(
			0xffff,
			"[WS ZONE ERROR] No revive position and no start position available.\n");

		return fallbackPos;
	}

	return pNearestPos->m_Position;
}


//---------------------------------------------------------------------------------------
WS_ZoneLIST::~WS_ZoneLIST()
{
	SAFE_DELETE_ARRAY(m_pZONE);

	t_HASHKEY HashKEY;
	tagEVENTPOS* pEventPOS = NULL;

	while (m_PosLIST.GetFirst(&HashKEY, &pEventPOS))
	{
		SAFE_DELETE(pEventPOS);
		m_PosLIST.Delete(HashKEY);
	}
}


//---------------------------------------------------------------------------------------
void WS_ZoneLIST::Set_WorldVAR(short nVarIDX, short nValue)
{
	classPACKET* pCPacket = Packet_AllocNLock();

	if (!pCPacket)
		return;

	CWorldVAR::Set_WorldVAR(nVarIDX, nValue);

	pCPacket->m_HEADER.m_wType = WSV_SET_WORLD_VAR;
	pCPacket->m_HEADER.m_nSize = sizeof(srv_SET_WORLD_VAR);

	pCPacket->m_srv_SET_WORLD_VAR.m_nVarIDX = nVarIDX;
	pCPacket->m_srv_SET_WORLD_VAR.m_nValue[0] = nValue;

	g_pListSERVER->Send_ToWORLD(pCPacket);

	Packet_ReleaseNUnlock(pCPacket);

	this->Save_WorldVAR();
}


//---------------------------------------------------------------------------------------
bool WS_ZoneLIST::Save_WorldVAR()
{
	if (g_pThreadSQL == NULL)
	{
		LogString(
			0xffff,
			"[WS WORLDVAR ERROR] SQL thread is NULL.\n");

		return false;
	}

	return g_pThreadSQL->Save_WorldVAR(
		this->m_pVAR,
		sizeof(tagWorldVAR));
}


//---------------------------------------------------------------------------------------
bool WS_ZoneLIST::Init(char* szBaseDIR)
{
	if (szBaseDIR == NULL)
	{
		LogString(
			0xffff,
			"[WS ZONE ERROR] Init received a NULL base directory.\n");

		return false;
	}

	m_nZoneCNT = g_TblZONE.m_nDataCnt;

	if (m_nZoneCNT < 1)
	{
		LogString(
			0xffff,
			"[WS ZONE ERROR] No zones found in LIST_ZONE.STB.\n");

		return false;
	}

	SAFE_DELETE_ARRAY(m_pZONE);

	m_pZONE = new WS_Zone[m_nZoneCNT];

	if (m_pZONE == NULL)
	{
		LogString(
			0xffff,
			"[WS ZONE ERROR] Failed to allocate %d zones.\n",
			m_nZoneCNT);

		return false;
	}

	for (short nZoneNO = 1;
		nZoneNO < m_nZoneCNT;
		++nZoneNO)
	{
		// Planet warp zone.
		if (nZoneNO == 19)
			continue;

		if (ZONE_FILE(nZoneNO) == NULL)
			continue;

		m_pZONE[nZoneNO].m_szZoneNAME =
			ZONE_NAME(nZoneNO);

		m_pZONE[nZoneNO].m_nZoneNO =
			nZoneNO;

		if (!this->LoadZONE(szBaseDIR, nZoneNO))
		{
			LogString(
				0xffff,
				"[WS ZONE ERROR] Failed to load zone %d: %s\n",
				nZoneNO,
				ZONE_FILE(nZoneNO));

			continue;
		}

		char* pStartPosName =
			ZONE_START_POS(nZoneNO);

		if (pStartPosName)
		{
			m_pZONE[nZoneNO].m_pStartPOS =
				this->Get_EventPOS(
					nZoneNO,
					pStartPosName);
		}
		else
		{
			m_pZONE[nZoneNO].m_pStartPOS =
				NULL;
		}

		char* pRevivePosName =
			ZONE_REVIVE_POS(nZoneNO);

		if (pRevivePosName)
		{
			m_pZONE[nZoneNO].m_HashKeyRevivePOS =
				::StrToHashKey(pRevivePosName);
		}
		else
		{
			m_pZONE[nZoneNO].m_HashKeyRevivePOS = 0;
		}

		if (m_pZONE[nZoneNO].m_HashKeyRevivePOS == 0)
		{
			LogString(
				0xffff,
				"[WS ZONE ERROR] Zone %d has no valid revive-position name.\n",
				nZoneNO);
		}

		if (m_pZONE[nZoneNO].m_pStartPOS)
		{
			m_pZONE[nZoneNO].m_PosREVIVE =
				m_pZONE[nZoneNO].Get_RevivePOS(
					m_pZONE[nZoneNO]
					.m_pStartPOS
					->m_Position);
		}
		else
		{
			LogString(
				0xffff,
				"[WS ZONE ERROR] Zone %d has no valid start position: %s\n",
				nZoneNO,
				pStartPosName ? pStartPosName : "(null)");
		}

		if (m_pZONE[nZoneNO].m_PosREVIVE.x == 0.0f ||
			m_pZONE[nZoneNO].m_PosREVIVE.y == 0.0f)
		{
			LogString(
				0xffff,
				"[WS ZONE WARNING] Zone %d revive position is zero: (%f, %f)\n",
				nZoneNO,
				m_pZONE[nZoneNO].m_PosREVIVE.x,
				m_pZONE[nZoneNO].m_PosREVIVE.y);
		}
	}

	return true;
}


//-------------------------------------------------------------------------------------------------
enum ZONE_LUMP_TYPE
{
	LUMP_ZONE_INFO = 0,
	LUMP_EVENT_OBJECT,
	LUMP_ZONE_TILE,
	LUMP_TILE_TYPE,
	LUMP_ECONOMY,
	LUMP_ZONE_MAX
};


//-------------------------------------------------------------------------------------------------
bool WS_ZoneLIST::LoadZONE(
	char* szBaseDIR,
	short nZoneNO)
{
	if (szBaseDIR == NULL ||
		ZONE_FILE(nZoneNO) == NULL)
	{
		LogString(
			0xffff,
			"[WS ZONE ERROR] Invalid LoadZONE arguments. Zone=%d\n",
			nZoneNO);

		return false;
	}

	char* szZoneFILE =
		CStr::Printf(
			"%s%s",
			szBaseDIR,
			ZONE_FILE(nZoneNO));

	if (szZoneFILE == NULL)
	{
		LogString(
			0xffff,
			"[WS ZONE ERROR] Failed to build zone filename. Zone=%d\n",
			nZoneNO);

		return false;
	}

	FILE* fp = fopen(szZoneFILE, "rb");

	if (!fp)
	{
		g_LOG.CS_ODS(
			0xffff,
			"zone file open error:: [ %s / %s ] = %s \n",
			szBaseDIR,
			ZONE_FILE(nZoneNO),
			szZoneFILE);

		return false;
	}

	LogString(
		0xffff,
		"[WS ZONE] Loading zone %d from %s\n",
		nZoneNO,
		szZoneFILE);

	int iCount = 0;

	if (fread(
		&iCount,
		sizeof(int),
		1,
		fp) != 1)
	{
		LogString(
			0xffff,
			"[WS ZONE ERROR] Failed to read lump count from %s\n",
			szZoneFILE);

		fclose(fp);
		return false;
	}

	if (iCount < 0 ||
		iCount > LUMP_ZONE_MAX + 32)
	{
		LogString(
			0xffff,
			"[WS ZONE ERROR] Suspicious lump count %d in %s\n",
			iCount,
			szZoneFILE);

		fclose(fp);
		return false;
	}

	for (int iC = 0;
		iC < iCount;
		++iC)
	{
		int iType = 0;
		int iOffset = 0;

		if (fread(
			&iType,
			sizeof(int),
			1,
			fp) != 1 ||
			fread(
				&iOffset,
				sizeof(int),
				1,
				fp) != 1)
		{
			LogString(
				0xffff,
				"[WS ZONE ERROR] Failed to read lump %d from %s\n",
				iC,
				szZoneFILE);

			fclose(fp);
			return false;
		}

		long lCurPtr = ftell(fp);

		if (lCurPtr < 0)
		{
			LogString(
				0xffff,
				"[WS ZONE ERROR] ftell failed in %s\n",
				szZoneFILE);

			fclose(fp);
			return false;
		}

		switch (iType)
		{
		case LUMP_ZONE_INFO:
			this->ReadZoneINFO(
				fp,
				iOffset);
			break;

		case LUMP_EVENT_OBJECT:
			this->ReadEventObjINFO(
				fp,
				iOffset,
				nZoneNO);
			break;

		case LUMP_ZONE_TILE:
		case LUMP_TILE_TYPE:
		case LUMP_ECONOMY:
			break;

		default:
			LogString(
				0xffff,
				"[WS ZONE WARNING] Unknown lump type %d in zone %d\n",
				iType,
				nZoneNO);
			break;
		}

		if (fseek(
			fp,
			lCurPtr,
			SEEK_SET) != 0)
		{
			LogString(
				0xffff,
				"[WS ZONE ERROR] Failed to restore lump position in %s\n",
				szZoneFILE);

			fclose(fp);
			return false;
		}
	}

	fclose(fp);

	LogString(
		0xffff,
		"[WS ZONE OK] Loaded zone %d from %s\n",
		nZoneNO,
		szZoneFILE);

	return true;
}


//-------------------------------------------------------------------------------------------------
void WS_ZoneLIST::ReadZoneINFO(
	FILE* fp,
	long lOffset)
{
	if (fp == NULL ||
		lOffset < 0)
	{
		LogString(
			0xffff,
			"[WS ZONE ERROR] Invalid ReadZoneINFO arguments.\n");

		return;
	}

	if (fseek(
		fp,
		lOffset,
		SEEK_SET) != 0)
	{
		LogString(
			0xffff,
			"[WS ZONE ERROR] ReadZoneINFO seek failed.\n");

		return;
	}

	int iValue = 0;
	float fValue = 0.0f;

	// Skip zone-info version/value.
	if (fseek(
		fp,
		sizeof(int),
		SEEK_CUR) != 0)
	{
		return;
	}

	int iWidth = 0;
	int iHeight = 0;

	if (fread(
		&iWidth,
		sizeof(int),
		1,
		fp) != 1 ||
		fread(
			&iHeight,
			sizeof(int),
			1,
			fp) != 1 ||
		fread(
			&iValue,
			sizeof(int),
			1,
			fp) != 1 ||
		fread(
			&fValue,
			sizeof(float),
			1,
			fp) != 1)
	{
		LogString(
			0xffff,
			"[WS ZONE ERROR] Failed to read zone information.\n");

		return;
	}

	if (iValue <= 0 ||
		fValue <= 0.0f)
	{
		LogString(
			0xffff,
			"[WS ZONE ERROR] Invalid zone grid data. Width=%d Height=%d GridPerPatch=%d GridSize=%f\n",
			iWidth,
			iHeight,
			iValue,
			fValue);

		return;
	}

	m_nGridPerPATCH = iValue;
	m_nGridSIZE = (short)fValue;
	m_nPatchSIZE = m_nGridSIZE * m_nGridPerPATCH;

	LogString(
		0xffff,
		"[WS ZONE INFO] Width=%d Height=%d GridPerPatch=%d GridSize=%d PatchSize=%d\n",
		iWidth,
		iHeight,
		m_nGridPerPATCH,
		m_nGridSIZE,
		m_nPatchSIZE);
}


//-------------------------------------------------------------------------------------------------
void WS_ZoneLIST::ReadEventObjINFO(
	FILE* fp,
	long lOffset,
	short nZoneNO)
{
	if (fp == NULL ||
		lOffset < 0 ||
		nZoneNO < 0 ||
		nZoneNO >= m_nZoneCNT)
	{
		LogString(
			0xffff,
			"[WS ZONE ERROR] Invalid ReadEventObjINFO arguments. Zone=%d\n",
			nZoneNO);

		return;
	}

	if (fseek(
		fp,
		lOffset,
		SEEK_SET) != 0)
	{
		LogString(
			0xffff,
			"[WS ZONE ERROR] ReadEventObjINFO seek failed. Zone=%d\n",
			nZoneNO);

		return;
	}

	int iEventPosCNT = 0;

	if (fread(
		&iEventPosCNT,
		sizeof(int),
		1,
		fp) != 1)
	{
		LogString(
			0xffff,
			"[WS ZONE ERROR] Failed to read event-position count. Zone=%d\n",
			nZoneNO);

		return;
	}

	if (iEventPosCNT < 0 ||
		iEventPosCNT > 100000)
	{
		LogString(
			0xffff,
			"[WS ZONE ERROR] Suspicious event-position count %d. Zone=%d\n",
			iEventPosCNT,
			nZoneNO);

		return;
	}

	for (int iC = 0;
		iC < iEventPosCNT;
		++iC)
	{
		float fX = 0.0f;
		float fY = 0.0f;
		float fZ = 0.0f;

		if (fread(
			&fX,
			sizeof(float),
			1,
			fp) != 1 ||
			fread(
				&fZ,
				sizeof(float),
				1,
				fp) != 1 ||
			fread(
				&fY,
				sizeof(float),
				1,
				fp) != 1)
		{
			LogString(
				0xffff,
				"[WS ZONE ERROR] Failed to read event position %d. Zone=%d\n",
				iC,
				nZoneNO);

			return;
		}

		fX +=
			(
				MAP_COUNT_PER_ZONE_AXIS / 2 *
				(
					nGRID_SIZE *
					GRID_COUNT_PER_PATCH_AXIS *
					PATCH_COUNT_PER_MAP_AXIS
					)
				+
				(
					nGRID_SIZE *
					GRID_COUNT_PER_PATCH_AXIS *
					PATCH_COUNT_PER_MAP_AXIS
					) / 2
				);

		fY +=
			(
				MAP_COUNT_PER_ZONE_AXIS / 2 *
				(
					nGRID_SIZE *
					GRID_COUNT_PER_PATCH_AXIS *
					PATCH_COUNT_PER_MAP_AXIS
					)
				+
				(
					nGRID_SIZE *
					GRID_COUNT_PER_PATCH_AXIS *
					PATCH_COUNT_PER_MAP_AXIS
					) / 2
				);

		BYTE btStrLen = 0;

		if (fread(
			&btStrLen,
			sizeof(BYTE),
			1,
			fp) != 1)
		{
			LogString(
				0xffff,
				"[WS ZONE ERROR] Failed to read event-name length. Zone=%d Index=%d\n",
				nZoneNO,
				iC);

			return;
		}

		char* szName = CStr::GetString();

		if (szName == NULL)
		{
			LogString(
				0xffff,
				"[WS ZONE ERROR] CStr::GetString returned NULL.\n");

			return;
		}

		if (btStrLen > 0)
		{
			if (fread(
				szName,
				sizeof(char),
				btStrLen,
				fp) != btStrLen)
			{
				LogString(
					0xffff,
					"[WS ZONE ERROR] Failed to read event name. Zone=%d Index=%d\n",
					nZoneNO,
					iC);

				return;
			}
		}

		szName[btStrLen] = 0;

		t_HASHKEY HashKEY =
			StrToHashKey(szName);

		tagEVENTPOS* pEventPOS =
			this->Add_EventPOS(
				HashKEY,
				nZoneNO,
				szName,
				fX,
				fY);

		if (pEventPOS &&
			this->m_pZONE[nZoneNO].m_pPosLIST)
		{
			this->m_pZONE[nZoneNO]
				.m_pPosLIST
				->Insert(
					HashKEY,
					pEventPOS);
		}
	}
}


//---------------------------------------------------------------------------------------
tagEVENTPOS* WS_ZoneLIST::Add_EventPOS(
	t_HASHKEY HashKEY,
	short nZoneNO,
	char* szPosName,
	float fXPos,
	float fYPos)
{
	if (szPosName == NULL)
	{
		LogString(
			0xffff,
			"[WS ZONE ERROR] Add_EventPOS received a NULL name. Zone=%d\n",
			nZoneNO);

		return NULL;
	}

	LogString(
		0xffff,
		"[[[ Zone %d:%s Pos:: ( %f, %f ) ]]]\n",
		nZoneNO,
		szPosName,
		fXPos,
		fYPos);

	tagEVENTPOS* pEventPos =
		new tagEVENTPOS;

	if (pEventPos == NULL)
	{
		LogString(
			0xffff,
			"[WS ZONE ERROR] Failed to allocate event position. Zone=%d Name=%s\n",
			nZoneNO,
			szPosName);

		return NULL;
	}

	pEventPos->m_nZoneNO = nZoneNO;
	pEventPos->m_Position.x = fXPos;
	pEventPos->m_Position.y = fYPos;
	pEventPos->m_Name.Set(szPosName);

	m_PosLIST.Insert(
		HashKEY,
		pEventPos);

	return pEventPos;
}


//---------------------------------------------------------------------------------------
tagEVENTPOS* WS_ZoneLIST::Get_EventPOS(
	short nZoneNO,
	char* szPosName)
{
	if (szPosName == NULL)
		return NULL;

	t_HASHKEY HashKEY =
		StrToHashKey(szPosName);

	tagHASH<tagEVENTPOS*>* pHashNode =
		m_PosLIST.Search(HashKEY);

	while (pHashNode)
	{
		if (pHashNode->m_DATA &&
			pHashNode->m_DATA->m_nZoneNO == nZoneNO)
		{
			return pHashNode->m_DATA;
		}

		pHashNode =
			m_PosLIST.SearchContinue(
				pHashNode,
				HashKEY);
	}

	return NULL;
}


//---------------------------------------------------------------------------------------
//---------------------------------------------------------------------------------------
//---------------------------------------------------------------------------------------
//---------------------------------------------------------------------------------------