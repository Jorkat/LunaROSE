#include "stdAFX.h"
#include "util\classSTB.h"
#include "IO_Basic.h"
#include "Common\\IO_STB.h"
#include "Game.h"

CBasicDATA g_DATA;


//-------------------------------------------------------------------------------------------------
// Return the number of models available for a character body part.
//-------------------------------------------------------------------------------------------------
short CBasicDATA::GetPartModelCount(short nPartIdx, bool bIsFemale)
{
	if (nPartIdx < 0 || nPartIdx >= MAX_BODY_PART)
		return 0;

	const int iSexIndex = bIsFemale ? 1 : 0;

	if (m_pMD_CharPARTS[iSexIndex][nPartIdx])
		return m_pMD_CharPARTS[iSexIndex][nPartIdx]->GetModelCNT();

	return 0;
}


bool CBasicDATA::LoadMountSkeletons()
{
	m_MountSkeletonKeys.clear();

	char fileName[] = "3DDATA\\STB\\MountSkeletons.stb";

	if (!CVFSManager::GetSingleton().IsExistFile(fileName))
	{
		LogString(LOG_NORMAL,
			"[MOUNT WARNING] MountSkeletons.stb not found.\n");
		return false;
	}

	CGameSTB stb;

	if (!stb.Open(fileName))
		return false;

	const int rowCount = stb.GetRowCount();

	m_MountSkeletonKeys.resize(rowCount, 0);

	int loadedCount = 0;

	for (int row = 0; row < rowCount; ++row)
	{
		char* skeletonPath = stb.GetString(0, row);

		if (!skeletonPath || !skeletonPath[0])
			continue;

		if (!CVFSManager::GetSingleton().IsExistFile(skeletonPath))
		{
			LogString(LOG_NORMAL,
				"[MOUNT WARNING] Skeleton not found: %s\n",
				skeletonPath);
			continue;
		}

		m_MountSkeletonKeys[row] =
			m_SKELETON.Add_SKELETON(skeletonPath);

		++loadedCount;

		LogString(LOG_NORMAL,
			"[MOUNT OK] Part Type %d: %s\n",
			MOUNT_PART_TYPE_BASE + row,
			skeletonPath);
	}

	stb.Close();

	LogString(LOG_NORMAL,
		"[MOUNT OK] Registered %d mount skeletons.\n",
		loadedCount);

	return loadedCount > 0;
}

HNODE CBasicDATA::Get_MountSKELETON(int partType)
{
	if (partType < MOUNT_PART_TYPE_BASE)
		return 0;

	const size_t index =
		static_cast<size_t>(partType - MOUNT_PART_TYPE_BASE);

	if (index >= m_MountSkeletonKeys.size())
		return 0;

	const t_HASHKEY key = m_MountSkeletonKeys[index];

	if (!key)
		return 0;

	return m_SKELETON.Get_DATAUseKEY(key);
}


//-------------------------------------------------------------------------------------------------
// Load global 3D data.
//-------------------------------------------------------------------------------------------------
bool CBasicDATA::Load3DDATA()
{
	// Make sure stale data from an earlier load is not kept around.
	Free3DDATA();

	// Reset all character-part pointers before allocating them.
	for (short nSex = 0; nSex < 2; ++nSex)
	{
		for (short nPart = 0; nPart < MAX_BODY_PART; ++nPart)
			m_pMD_CharPARTS[nSex][nPart] = NULL;
	}

	m_pMD_CartPARTS = NULL;
	m_MatOCEAN = NULL;

	// Global model data.
	if (!m_ModelSpecial.Load("3DDATA\\Special\\LIST_DECO_SPECIAL.ZSC"))
	{
		LogString(LOG_NORMAL,
			"[3DDATA ERROR] Failed to load 3DDATA\\Special\\LIST_DECO_SPECIAL.ZSC\n");
		goto LOAD_FAILED;
	}

	if (!m_ModelEvent.Load("3DDATA\\Special\\Event_Object.ZSC"))
	{
		LogString(LOG_NORMAL,
			"[3DDATA ERROR] Failed to load 3DDATA\\Special\\Event_Object.ZSC\n");
		goto LOAD_FAILED;
	}

	if (!m_ModelFieldITEM.Load("3DDATA\\ITEM\\LIST_FieldITEM.ZSC"))
	{
		LogString(LOG_NORMAL,
			"[3DDATA ERROR] Failed to load 3DDATA\\ITEM\\LIST_FieldITEM.ZSC\n");
		goto LOAD_FAILED;
	}

	if (!m_ModelMOBnNPC.Load("3DDATA\\npc\\PART_NPC.ZSC"))
	{
		LogString(LOG_NORMAL,
			"[3DDATA ERROR] Failed to load 3DDATA\\npc\\PART_NPC.ZSC\n");
		goto LOAD_FAILED;
	}

	if (!m_MORPHER.Load("3DDATA\\STB\\LIST_MORPH_OBJECT.STB"))
	{
		LogString(LOG_NORMAL,
			"[3DDATA ERROR] Failed to load 3DDATA\\STB\\LIST_MORPH_OBJECT.STB\n");
		goto LOAD_FAILED;
	}

	// Allocate male and female character-part model containers.
	// Shared equipment is allocated only once for the male/common slot.
	for (short nSex = 0; nSex < 2; ++nSex)
	{
		for (short nPart = 0; nPart < MAX_BODY_PART; ++nPart)
		{
			if (nSex && nPart > BODY_PART_BOOTS)
				continue;

			m_pMD_CharPARTS[nSex][nPart] =
				new CModelDATA<CCharPART>;

			if (m_pMD_CharPARTS[nSex][nPart] == NULL)
			{
				LogString(LOG_NORMAL,
					"[3DDATA ERROR] Failed to allocate character model data. Sex=%d Part=%d\n",
					nSex,
					nPart);

				goto LOAD_FAILED;
			}
		}
	}

	// Male.
	if (!m_pMD_CharPARTS[0][BODY_PART_FACE]->Load(
		"3Ddata\\avatar\\LIST_mFACE.ZSC",
		BONE_IDX_HEAD))
		goto LOAD_FAILED;

	if (!m_pMD_CharPARTS[0][BODY_PART_HAIR]->Load(
		"3Ddata\\avatar\\LIST_mHAIR.ZSC",
		BONE_IDX_HEAD))
		goto LOAD_FAILED;

	if (!m_pMD_CharPARTS[0][BODY_PART_HELMET]->Load(
		"3Ddata\\avatar\\LIST_mCAP.ZSC",
		-1,
		DUMMY_IDX_CAP))
		goto LOAD_FAILED;

	if (!m_pMD_CharPARTS[0][BODY_PART_ARMOR]->Load(
		"3Ddata\\avatar\\LIST_mBODY.ZSC"))
		goto LOAD_FAILED;

	if (!m_pMD_CharPARTS[0][BODY_PART_GAUNTLET]->Load(
		"3Ddata\\avatar\\LIST_mARMS.ZSC"))
		goto LOAD_FAILED;

	if (!m_pMD_CharPARTS[0][BODY_PART_BOOTS]->Load(
		"3Ddata\\avatar\\LIST_mFOOT.ZSC"))
		goto LOAD_FAILED;

	// Female.
	if (!m_pMD_CharPARTS[1][BODY_PART_FACE]->Load(
		"3Ddata\\avatar\\LIST_wFACE.ZSC",
		BONE_IDX_HEAD))
		goto LOAD_FAILED;

	if (!m_pMD_CharPARTS[1][BODY_PART_HAIR]->Load(
		"3Ddata\\avatar\\LIST_wHAIR.ZSC",
		BONE_IDX_HEAD))
		goto LOAD_FAILED;

	if (!m_pMD_CharPARTS[1][BODY_PART_HELMET]->Load(
		"3Ddata\\avatar\\LIST_wCAP.ZSC",
		-1,
		DUMMY_IDX_CAP))
		goto LOAD_FAILED;

	if (!m_pMD_CharPARTS[1][BODY_PART_ARMOR]->Load(
		"3Ddata\\avatar\\LIST_wBODY.ZSC"))
		goto LOAD_FAILED;

	if (!m_pMD_CharPARTS[1][BODY_PART_GAUNTLET]->Load(
		"3Ddata\\avatar\\LIST_wARMS.ZSC"))
		goto LOAD_FAILED;

	if (!m_pMD_CharPARTS[1][BODY_PART_BOOTS]->Load(
		"3Ddata\\avatar\\LIST_wFOOT.ZSC"))
		goto LOAD_FAILED;

	// Shared face item.
	if (!m_pMD_CharPARTS[0][BODY_PART_FACE_ITEM]->Load(
		"3Ddata\\avatar\\LIST_FACEIEM.ZSC",
		-1,
		DUMMY_IDX_MOUSE))
	{
		LogString(LOG_NORMAL,
			"[3DDATA ERROR] Failed to load 3Ddata\\avatar\\LIST_FACEIEM.ZSC\n");

		goto LOAD_FAILED;
	}

	m_pMD_CharPARTS[1][BODY_PART_FACE_ITEM] =
		m_pMD_CharPARTS[0][BODY_PART_FACE_ITEM];

	// Shared knapsack.
	if (!m_pMD_CharPARTS[0][BODY_PART_KNAPSACK]->Load(
		"3Ddata\\avatar\\LIST_BACK.ZSC",
		-1,
		DUMMY_IDX_BACK))
		goto LOAD_FAILED;

	m_pMD_CharPARTS[1][BODY_PART_KNAPSACK] =
		m_pMD_CharPARTS[0][BODY_PART_KNAPSACK];

	// Shared right weapon.
	if (!m_pMD_CharPARTS[0][BODY_PART_WEAPON_R]->Load(
		"3Ddata\\weapon\\LIST_weapon.ZSC"))
		goto LOAD_FAILED;

	m_pMD_CharPARTS[1][BODY_PART_WEAPON_R] =
		m_pMD_CharPARTS[0][BODY_PART_WEAPON_R];

	// Shared left weapon.
	if (!m_pMD_CharPARTS[0][BODY_PART_WEAPON_L]->Load(
		"3Ddata\\weapon\\LIST_subwpn.ZSC"))
		goto LOAD_FAILED;

	m_pMD_CharPARTS[1][BODY_PART_WEAPON_L] =
		m_pMD_CharPARTS[0][BODY_PART_WEAPON_L];

	// PAT/cart parts.
	m_pMD_CartPARTS = new CModelDATA<CCharPART>;

	if (m_pMD_CartPARTS == NULL)
	{
		LogString(LOG_NORMAL,
			"[3DDATA ERROR] Failed to allocate PAT model data.\n");

		goto LOAD_FAILED;
	}

	if (!m_pMD_CartPARTS->Load("3DData\\Pat\\LIST_PAT.ZSC"))
	{
		LogString(LOG_NORMAL,
			"[3DDATA ERROR] Failed to load 3DData\\Pat\\LIST_PAT.ZSC\n");

		goto LOAD_FAILED;
	}

	// Character skeletons.
	m_SkelMALE =
		m_SKELETON.Add_SKELETON("3DDATA\\avatar\\male.zmd");

	m_SkelFEMALE =
		m_SKELETON.Add_SKELETON("3DDATA\\avatar\\female.zmd");

	// PET/PAT skeletons.
	m_SkelPET[PET_TYPE_CART01] =
		m_SKELETON.Add_SKELETON(
			"3DDATA\\Pat\\Cart\\Cart01.zmd");

	m_SkelPET[PET_TYPE_CASTLE_GEAR01] =
		m_SKELETON.Add_SKELETON(
			"3DDATA\\Pat\\CastleGear\\CastleGear02\\CastleGear02.ZMD");

#ifdef FRAROSE
	for (int i = 0; i < 20; ++i)
	{
		m_SkelPET[PET_TYPE_MOUNT01 + i] =
			m_SKELETON.Add_SKELETON(
				CStr::Printf(
					"3DDATA\\Pat\\Mount\\Mount%02i\\Mount%02i.ZMD",
					i,
					i));
	}
#endif

	// Load dynamic mount definitions
	LoadMountSkeletons();

	// Ocean material.
	m_MatOCEAN = ::loadOceanMaterial(
		"mat_ocean",
		g_GameDATA.m_hShader_ocean,
		"3DDATA\\JUNON\\Water\\ocean01_01.dds");

	if (m_MatOCEAN)
	{
		::setMaterialBlendType(m_MatOCEAN, 1);

		for (short nTexture = 2; nTexture <= 25; ++nTexture)
		{
			::pushTexture(
				m_MatOCEAN,
				CStr::Printf(
					"3DDATA\\JUNON\\Water\\ocean01_%02d.dds",
					nTexture));
		}
	}
	else
	{
		LogString(LOG_NORMAL,
			"[3DDATA WARNING] Ocean material could not be loaded.\n");
	}

	LogString(LOG_NORMAL,
		"[3DDATA OK] Global 3D data loaded successfully.\n");

	return true;


LOAD_FAILED:

	LogString(LOG_NORMAL,
		"[3DDATA ERROR] Load3DDATA failed. Releasing partially loaded data.\n");

	Free3DDATA();
	return false;
}


//-------------------------------------------------------------------------------------------------
// Free global 3D data.
//-------------------------------------------------------------------------------------------------
void CBasicDATA::Free3DDATA()
{
	if (m_MatOCEAN)
	{
		::unloadMaterial(m_MatOCEAN);
		m_MatOCEAN = NULL;
	}

	m_MORPHER.Free();

	m_ModelFieldITEM.Free();
	m_ModelMOBnNPC.Free();

	m_ModelSpecial.Free();
	m_ModelEvent.Free();

	// Delete only the owning pointers.
	// Female shared slots above BODY_PART_BOOTS point to the male/common objects
	// and must not be deleted a second time.
	for (short nSex = 0; nSex < 2; ++nSex)
	{
		for (short nPart = 0; nPart < MAX_BODY_PART; ++nPart)
		{
			if (nSex && nPart > BODY_PART_BOOTS)
				continue;

			SAFE_DELETE(m_pMD_CharPARTS[nSex][nPart]);
		}
	}

	// Clear every pointer, including non-owning shared female aliases.
	for (short nSex = 0; nSex < 2; ++nSex)
	{
		for (short nPart = 0; nPart < MAX_BODY_PART; ++nPart)
			m_pMD_CharPARTS[nSex][nPart] = NULL;
	}

	SAFE_DELETE(m_pMD_CartPARTS);

	m_MountSkeletonKeys.clear();
	m_SKELETON.Free();

	m_SkelMALE = 0;
	m_SkelFEMALE = 0;

}


//-------------------------------------------------------------------------------------------------
// Load zone-specific models.
//-------------------------------------------------------------------------------------------------
bool CBasicDATA::LoadZoneData(short nZoneNO)
{
	// Prevent old zone data from leaking into the new zone.
	FreeZoneData();

	char* pCnstTable = ZONE_CNST_TABLE(nZoneNO);
	char* pObjectTable = ZONE_OBJECT_TABLE(nZoneNO);

	if (pCnstTable == NULL || pCnstTable[0] == 0)
	{
		LogString(LOG_NORMAL,
			"[ZONE DATA ERROR] Zone %d has no valid construction table.\n",
			nZoneNO);

		return false;
	}

	if (pObjectTable == NULL || pObjectTable[0] == 0)
	{
		LogString(LOG_NORMAL,
			"[ZONE DATA ERROR] Zone %d has no valid object table.\n",
			nZoneNO);

		return false;
	}

	if (m_ModelCNST.Load(pCnstTable) == false)
	{
		LogString(LOG_NORMAL,
			"[ZONE DATA ERROR] Failed to load construction table for zone %d: %s\n",
			nZoneNO,
			pCnstTable);

		FreeZoneData();
		return false;
	}

	if (m_ModelDECO.Load(pObjectTable) == false)
	{
		LogString(LOG_NORMAL,
			"[ZONE DATA ERROR] Failed to load object table for zone %d: %s\n",
			nZoneNO,
			pObjectTable);

		FreeZoneData();
		return false;
	}

	LogString(LOG_NORMAL,
		"[ZONE DATA OK] Loaded zone %d models. CNST=%s, DECO=%s\n",
		nZoneNO,
		pCnstTable,
		pObjectTable);

	return true;
}


//-------------------------------------------------------------------------------------------------
// Free zone-specific models.
//-------------------------------------------------------------------------------------------------
void CBasicDATA::FreeZoneData()
{
	m_ModelDECO.Free();
	m_ModelCNST.Free();
}


//-------------------------------------------------------------------------------------------------