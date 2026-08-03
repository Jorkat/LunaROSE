#include "stdafx.h"
#include ".\roughMap.h"
#include "IO_Terrain.h"
#include "../Interface/it_Mgr.h"


CRoughMap::CRoughMap(void)
{
	m_hTerrainBlock = NULL;

	// Hoogtemapinformatie
	iWidth = 0;
	iHeight = 0;

	m_pHeight = NULL;

	m_iDetailLevel = 4;

	m_fWorldOffsetX = 0.0f;
	m_fWorldOffsetY = 0.0f;
}

CRoughMap::~CRoughMap(void)
{
	Free();
}

void CRoughMap::SetWorldOffset(float fX, float fY)
{
	m_fWorldOffsetX = fX;
	m_fWorldOffsetY = fY;
}

void CRoughMap::SetDetailLevel(int iLevel)
{
	m_iDetailLevel = iLevel;
}


//----------------------------------------------------------------------------------------------------
/// @param
/// @brief Hoogtemap en mapping-textuur laden
//----------------------------------------------------------------------------------------------------

bool CRoughMap::Load(char* szMapName, int iZoneMapX, int iZoneMapY)
{
	if (szMapName == NULL)
		return false;

	// Ruim eventueel eerder geladen data eerst op.
	Free();

	m_fWorldOffsetX =
		iZoneMapX * nGRID_SIZE * GRID_COUNT_PER_MAP_AXIS;

	m_fWorldOffsetY =
		iZoneMapY * nGRID_SIZE * GRID_COUNT_PER_MAP_AXIS;

	///////////////////////////////////////////////////////////////////////////////
	/// Height-map information file
	///////////////////////////////////////////////////////////////////////////////

	char* szFullPathName = CStr::Printf("%s.HIM", szMapName);

	if (szFullPathName == NULL)
		return false;

	CFileSystem* pFileSystem =
		CVFSManager::GetSingleton().GetFileSystem();

	if (pFileSystem == NULL)
		return false;

	if (pFileSystem->OpenFile(szFullPathName) == false)
	{
		CVFSManager::GetSingleton().ReturnToManager(pFileSystem);
		return false;
	}

	int fileWidth = 0;
	int fileHeight = 0;

	pFileSystem->ReadInt32(&fileWidth);
	pFileSystem->ReadInt32(&fileHeight);

	// Appended 03.07.25
	int iPatchGridCnt = 0;
	float fOnePatchSize = 0.0f;

	pFileSystem->ReadInt32(&iPatchGridCnt);
	pFileSystem->ReadFloat(&fOnePatchSize);

	if (fileWidth != VERTEX_COUNT_PER_MAP_AXIS ||
		fileHeight != VERTEX_COUNT_PER_MAP_AXIS)
	{
		pFileSystem->CloseFile();
		CVFSManager::GetSingleton().ReturnToManager(pFileSystem);

		g_itMGR.OpenMsgBox("Invalid HIM map data.");
		return false;
	}

	iWidth = fileWidth;
	iHeight = fileHeight;

	const int heightCount =
		VERTEX_COUNT_PER_MAP_AXIS *
		VERTEX_COUNT_PER_MAP_AXIS;

	m_pHeight = new float[heightCount];

	if (m_pHeight == NULL)
	{
		pFileSystem->CloseFile();
		CVFSManager::GetSingleton().ReturnToManager(pFileSystem);
		return false;
	}

	for (int iH = 0; iH < iHeight; ++iH)
	{
		for (int iW = 0; iW < iWidth; ++iW)
		{
			float fHeight = 0.0f;
			pFileSystem->ReadFloat(&fHeight);

			m_pHeight[
				iH * VERTEX_COUNT_PER_MAP_AXIS + iW
			] = fHeight;
		}
	}

	pFileSystem->CloseFile();
	CVFSManager::GetSingleton().ReturnToManager(pFileSystem);

	if (LoadEngineObject(
		szMapName,
		iZoneMapX,
		iZoneMapY) == false)
	{
		SAFE_DELETE_ARRAY(m_pHeight);

		iWidth = 0;
		iHeight = 0;

		return false;
	}

	InsertToEngine();

	return true;
}


//----------------------------------------------------------------------------------------------------
/// @param
/// @brief Map vrijgeven
//----------------------------------------------------------------------------------------------------

void CRoughMap::Free()
{
	RemoveFromEngine();
	ReleaseEngineObject();

	if (m_pHeight)
	{
		SAFE_DELETE_ARRAY(m_pHeight);
	}

	iWidth = 0;
	iHeight = 0;
}


//----------------------------------------------------------------------------------------------------
/// @param
/// @brief Engine-object laden
//----------------------------------------------------------------------------------------------------

bool CRoughMap::LoadEngineObject(
	char* szMapName,
	int iZoneMapX,
	int iZoneMapY)
{
	if (szMapName == NULL ||
		m_pHeight == NULL)
	{
		return false;
	}

	char* szFullPathName =
		CStr::Printf("%sPlanMap.dds", szMapName);

	if (szFullPathName == NULL)
		return false;

	CFileSystem* pFileSystem =
		CVFSManager::GetSingleton().GetFileSystem();

	if (pFileSystem == NULL)
		return false;

	if (pFileSystem->IsExist(szFullPathName) == false)
	{
		szFullPathName =
			"3DData\\Terrain\\default_light.dds";
	}

	CVFSManager::GetSingleton().ReturnToManager(pFileSystem);

	char* pBlockName =
		CStr::Printf("%s_Terrain_Block", szMapName);

	if (pBlockName == NULL)
		return false;

	float fMapSize =
		PATCH_COUNT_PER_MAP_AXIS * fPATCH_SIZE;

	float fMinMax[2][3] =
	{
		{
			m_fWorldOffsetX,
			m_fWorldOffsetY,
			-10000.0f
		},
		{
			m_fWorldOffsetX + fMapSize,
			m_fWorldOffsetY + fMapSize,
			10000.0f
		}
	};

	m_hTerrainBlock = ::loadTerrainBlockRough(
		pBlockName,
		fMinMax,
		VERTEX_COUNT_PER_MAP_AXIS,
		m_pHeight,
		szFullPathName,
		g_GameDATA.m_hShader_terrain_Rough,
		g_GameDATA.m_hLight);

	if (m_hTerrainBlock == NULL)
	{
		g_pCApp->ErrorBOX(
			"loadTerrainBlockRough Error",
			"ERROR");

		return false;
	}

	return true;
}


//----------------------------------------------------------------------------------------------------
/// @param
/// @brief Engine-object vrijgeven
//----------------------------------------------------------------------------------------------------

void CRoughMap::ReleaseEngineObject()
{
	if (m_hTerrainBlock)
	{
		::unloadTerrainBlock(m_hTerrainBlock);
		m_hTerrainBlock = NULL;
	}
}


//----------------------------------------------------------------------------------------------------
/// @param
/// @brief Engine-object aan scene toevoegen
//----------------------------------------------------------------------------------------------------

void CRoughMap::InsertToEngine()
{
	if (m_hTerrainBlock)
	{
		::insertToScene(m_hTerrainBlock);
	}
}


//----------------------------------------------------------------------------------------------------
/// @param
/// @brief Engine-object uit scene verwijderen
//----------------------------------------------------------------------------------------------------

void CRoughMap::RemoveFromEngine()
{
	if (m_hTerrainBlock)
	{
		::removeFromScene(m_hTerrainBlock);
	}
}