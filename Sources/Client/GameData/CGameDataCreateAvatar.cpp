#include "stdafx.h"
#include "cgamedatacreateavatar.h"

#include "../CJustModelAVT.h"
#include "../Game.h"
#include "../Interface/it_mgr.h"
#include "../Interface/CToolTipMgr.h"
#include "../Interface/TypeResource.h"
#include "../System/SystemProcScript.h"

#include "../Country.h"

const float c_SelectedAvatarPosition[3] = {
	520000.0f,
	520707.0f,
	100.0f
};

const float c_HiddenAvatarPosition[3] = {
	500000.0f,
	500000.0f,
	-10000.0f
};

CGameDataCreateAvatar::CGameDataCreateAvatar(void)
{

}

CGameDataCreateAvatar::~CGameDataCreateAvatar(void)
{

}

CGameDataCreateAvatar& CGameDataCreateAvatar::GetInstance()
{
	static CGameDataCreateAvatar s_Instance;
	return s_Instance;
}

void CGameDataCreateAvatar::Clear()
{
	std::multimap< int , CJustModelAVT* >::iterator iter;

	for( iter = m_avatars_platinum.begin(); iter != m_avatars_platinum.end(); )
	{
		iter->second->RemoveFromScene();
		iter->second->UnloadModelVisible();

		delete iter->second;
		iter = m_avatars_platinum.erase( iter );
	}

	for( iter = m_avatars_premium.begin(); iter != m_avatars_premium.end(); )
	{
		iter->second->RemoveFromScene();
		iter->second->UnloadModelVisible();

		delete iter->second;
		iter = m_avatars_premium.erase( iter );
	}

	ClearSelectedAvatar();
}

void CGameDataCreateAvatar::AddCreateAvatar(CJustModelAVT* pAvatar)
{
	assert(pAvatar);

	pAvatar->SetIndex(
		(int)m_avatars_platinum.size() +
		(int)m_avatars_premium.size()
	);

	if (pAvatar->IsPlatinum())
	{
		m_avatars_platinum.insert(
			std::make_pair(pAvatar->GetLevel(), pAvatar)
		);
	}
	else
	{
		m_avatars_premium.insert(
			std::make_pair(pAvatar->GetLevel(), pAvatar)
		);
	}

	setPosition(
		pAvatar->GetModelNode(),
		c_HiddenAvatarPosition[0],
		c_HiddenAvatarPosition[1],
		c_HiddenAvatarPosition[2]
	);
}

void CGameDataCreateAvatar::RemoveCreateAvatar( const char* pszName )
{
	assert( pszName );
	std::multimap< int, CJustModelAVT* >::iterator iter;

	for(iter = m_avatars_platinum.begin(); iter != m_avatars_platinum.end(); ++iter)
	{
		if( iter->second->GetName().compare( pszName ) == 0 )
		{
			iter->second->RemoveFromScene();
			iter->second->UnloadModelVisible();
			delete iter->second;
			iter = m_avatars_platinum.erase( iter );		
			return;
		}
	}

	for(iter = m_avatars_premium.begin(); iter != m_avatars_premium.end(); ++iter)
	{
		if( iter->second->GetName().compare( pszName ) == 0 )
		{
			iter->second->RemoveFromScene();
			iter->second->UnloadModelVisible();
			delete iter->second;
			iter = m_avatars_premium.erase( iter );		
			return;
		}
	}



}
HNODE CGameDataCreateAvatar::GetModelNode( const char* pszName )
{
	assert( pszName );
	std::multimap< int, CJustModelAVT* >::iterator iter;

	for(iter = m_avatars_platinum.begin(); iter != m_avatars_platinum.end(); ++iter)
	{
		if( iter->second->GetName().compare( pszName ) == 0 )
			return iter->second->GetModelNode();
	}

	for(iter = m_avatars_premium.begin(); iter != m_avatars_premium.end(); ++iter)
	{
		if( iter->second->GetName().compare( pszName ) == 0 )
			return iter->second->GetModelNode();
	}


	return 0;
}

CJustModelAVT*	CGameDataCreateAvatar::FindAvatar( const char* pszName )
{
	if( pszName == NULL ) return NULL;
	std::multimap< int, CJustModelAVT* >::iterator iter;


	for(iter = m_avatars_platinum.begin(); iter != m_avatars_platinum.end(); ++iter)
	{
		if( iter->second->GetName().compare( pszName ) == 0 )
			return iter->second;
	}

	for(iter = m_avatars_premium.begin(); iter != m_avatars_premium.end(); ++iter)
	{
		if( iter->second->GetName().compare( pszName ) == 0 )
			return iter->second;
	}



	return NULL;
}

const char* CGameDataCreateAvatar::Pick_AVATAR( long x, long y )
{

	D3DXVECTOR3 RayOrig;
	D3DXVECTOR3 RayDir;
	D3DXVECTOR3 PickPosition;
	float		fPickDistance;

	::getRay (x, y, &RayOrig.x, &RayOrig.y,	&RayOrig.z, &RayDir.x, &RayDir.y,	&RayDir.z );

	std::multimap< int, CJustModelAVT* >::reverse_iterator riter;

	float fContactPointX;
	float fContactPointY;
	float fContactPointZ;
	float fDistance;
	HNODE hNode = pickNode ( x, y, &fContactPointX, &fContactPointY, &fContactPointZ, &fDistance );
	if( hNode )
	{
		for(riter = m_avatars_platinum.rbegin(); riter != m_avatars_platinum.rend(); ++riter)
		{
			if( riter->second->GetModelNode() == hNode )
				return riter->second->GetName().c_str();
		}


		for(riter = m_avatars_premium.rbegin(); riter != m_avatars_premium.rend(); ++riter)
		{
			if( riter->second->GetModelNode() == hNode )
				return riter->second->GetName().c_str();
		}


	}

	CJustModelAVT* pAvt = NULL;
	for(riter = m_avatars_platinum.rbegin(); riter != m_avatars_platinum.rend(); ++riter)
	{

		if ( ::intersectRay( riter->second->GetModelNode(),
				RayOrig.x,	RayOrig.y,	RayOrig.z,
				RayDir.x,	RayDir.y,	RayDir.z,
				&PickPosition.x,		&PickPosition.y,		&PickPosition.z,		&fPickDistance) )
		{
			pAvt = riter->second;
			return pAvt->GetName().c_str();
		}
	}

	for(riter = m_avatars_premium.rbegin(); riter != m_avatars_premium.rend(); ++riter)
	{

		if ( ::intersectRay( riter->second->GetModelNode(),
				RayOrig.x,	RayOrig.y,	RayOrig.z,
				RayDir.x,	RayDir.y,	RayDir.z,
				&PickPosition.x,		&PickPosition.y,		&PickPosition.z,		&fPickDistance) )
		{
			pAvt = riter->second;
			return pAvt->GetName().c_str();
		}
	}


	return NULL;
}

void CGameDataCreateAvatar::SelectAvatar(const char* pszName)
{
	assert(pszName);

	CJustModelAVT* pNewAvatar = FindAvatar(pszName);

	if (pNewAvatar == NULL)
	{
		_RPT1(
			_CRT_WARN,
			"Not Found Avatar(%s) @CGameDataCreateAvatar::SelectAvatar\n",
			pszName
		);

		return;
	}

	HNODE hNewModel = pNewAvatar->GetModelNode();

	if (hNewModel == 0)
		return;

	// Verberg altijd eerst ALLE gewone characters.
	std::multimap<int, CJustModelAVT*>::iterator iter;

	for (iter = m_avatars_premium.begin();
		iter != m_avatars_premium.end();
		++iter)
	{
		HNODE hModel = iter->second->GetModelNode();

		if (hModel)
		{
			setPosition(
				hModel,
				c_HiddenAvatarPosition[0],
				c_HiddenAvatarPosition[1],
				c_HiddenAvatarPosition[2]
			);
		}
	}

	// Verberg altijd eerst ALLE platinum characters.
	for (iter = m_avatars_platinum.begin();
		iter != m_avatars_platinum.end();
		++iter)
	{
		HNODE hModel = iter->second->GetModelNode();

		if (hModel)
		{
			setPosition(
				hModel,
				c_HiddenAvatarPosition[0],
				c_HiddenAvatarPosition[1],
				c_HiddenAvatarPosition[2]
			);
		}
	}

	m_strSelectedAvatarName = pszName;

	// Alleen het gekozen character komt centraal.
	setPosition(
		hNewModel,
		c_SelectedAvatarPosition[0],
		c_SelectedAvatarPosition[1],
		c_SelectedAvatarPosition[2]
	);

	setModelDirection(
		hNewModel,
		180.0f,
		false
	);
}

void CGameDataCreateAvatar::SelectAvatar( int iIndex )
{
	std::multimap< int, CJustModelAVT* >::reverse_iterator riter;
	int iCount = 0 ;

	for( riter = m_avatars_premium.rbegin(); riter != m_avatars_premium.rend(); ++riter,++iCount )
	{
		if( iCount == iIndex )
		{
			SelectAvatar( riter->second->GetName().c_str() );
			break;
		}
	}

	iCount = 3;
	for( riter = m_avatars_platinum.rbegin(); riter != m_avatars_platinum.rend(); ++riter,++iCount )
	{
		if( iCount == iIndex )
		{
			SelectAvatar( riter->second->GetName().c_str() );
			break;
		}
	}

}

void CGameDataCreateAvatar::SelectHighestLevelAvatar()
{
	CJustModelAVT* pHighestActiveAvatar = NULL;
	CJustModelAVT* pHighestAvatar = NULL;

	std::multimap<int, CJustModelAVT*>::iterator iter;

	// Controleer alle gewone characters.
	for (iter = m_avatars_premium.begin();
		iter != m_avatars_premium.end();
		++iter)
	{
		CJustModelAVT* pAvatar = iter->second;

		if (pAvatar == NULL)
			continue;

		// Hoogste character ongeacht delete-status,
		// als fallback wanneer alles op delete staat.
		if (pHighestAvatar == NULL ||
			pAvatar->GetLevel() > pHighestAvatar->GetLevel())
		{
			pHighestAvatar = pAvatar;
		}

		// Geef voorkeur aan characters die niet op delete staan.
		if (pAvatar->GetDeleteRemainSEC() == 0)
		{
			if (pHighestActiveAvatar == NULL ||
				pAvatar->GetLevel() > pHighestActiveAvatar->GetLevel())
			{
				pHighestActiveAvatar = pAvatar;
			}
		}
	}

	// Controleer alle platinum characters.
	for (iter = m_avatars_platinum.begin();
		iter != m_avatars_platinum.end();
		++iter)
	{
		CJustModelAVT* pAvatar = iter->second;

		if (pAvatar == NULL)
			continue;

		if (pHighestAvatar == NULL ||
			pAvatar->GetLevel() > pHighestAvatar->GetLevel())
		{
			pHighestAvatar = pAvatar;
		}

		if (pAvatar->GetDeleteRemainSEC() == 0)
		{
			if (pHighestActiveAvatar == NULL ||
				pAvatar->GetLevel() > pHighestActiveAvatar->GetLevel())
			{
				pHighestActiveAvatar = pAvatar;
			}
		}
	}

	if (pHighestActiveAvatar)
	{
		SelectAvatar(
			pHighestActiveAvatar->GetName().c_str()
		);
	}
	else if (pHighestAvatar)
	{
		SelectAvatar(
			pHighestAvatar->GetName().c_str()
		);
	}
}

static bool CompareAvatarLevel(
	CJustModelAVT* pLeft,
	CJustModelAVT* pRight)
{
	if (pLeft == NULL)
		return false;

	if (pRight == NULL)
		return true;

	return pLeft->GetLevel() > pRight->GetLevel();
}

void CGameDataCreateAvatar::GetAvatarList(
	std::vector<CJustModelAVT*>& avatarList)
{
	avatarList.clear();

	std::multimap<int, CJustModelAVT*>::iterator iter;

	for (iter = m_avatars_premium.begin();
		iter != m_avatars_premium.end();
		++iter)
	{
		if (iter->second)
			avatarList.push_back(iter->second);
	}

	for (iter = m_avatars_platinum.begin();
		iter != m_avatars_platinum.end();
		++iter)
	{
		if (iter->second)
			avatarList.push_back(iter->second);
	}

	std::sort(
		avatarList.begin(),
		avatarList.end(),
		CompareAvatarLevel
	);
}

void CGameDataCreateAvatar::ClearSelectedAvatar()
{
	m_strSelectedAvatarName.clear();
}

const char*	CGameDataCreateAvatar::GetSelectedAvatarName()
{
	return m_strSelectedAvatarName.c_str();
}

int CGameDataCreateAvatar::GetSelectedAvatarIndex()
{
	if( m_strSelectedAvatarName.empty() )
		return -1;

	std::multimap< int, CJustModelAVT* >::iterator iter;


	for( iter = m_avatars_premium.begin(); iter != m_avatars_premium.end(); ++iter )
	{
		if( iter->second->GetName().compare( m_strSelectedAvatarName.c_str() ) == 0 )
			return iter->second->GetIndex();
	}


	for( iter = m_avatars_platinum.begin(); iter != m_avatars_platinum.end(); ++iter )
	{
		if( iter->second->GetName().compare( m_strSelectedAvatarName.c_str() ) == 0 )
			return iter->second->GetIndex();
	}

	return -1;
}

CJustModelAVT* CGameDataCreateAvatar::GetSelectedAvatar()
{
	std::multimap< int, CJustModelAVT* >::iterator iter;

	for( iter = m_avatars_platinum.begin(); iter != m_avatars_platinum.end(); ++iter )
	{
		if( iter->second->GetName().compare( m_strSelectedAvatarName.c_str() ) == 0 )
			return iter->second;
	}

	for( iter = m_avatars_premium.begin(); iter != m_avatars_premium.end(); ++iter )
	{
		if( iter->second->GetName().compare( m_strSelectedAvatarName.c_str() ) == 0 )
			return iter->second;
	}

	return NULL;
}

void CGameDataCreateAvatar::Update()
{
	std::multimap<int, CJustModelAVT*>::iterator iter;

	for (iter = m_avatars_premium.begin();
		iter != m_avatars_premium.end();
		++iter)
	{
		iter->second->Update();
	}

	for (iter = m_avatars_platinum.begin();
		iter != m_avatars_platinum.end();
		++iter)
	{
		iter->second->Update();
	}

	if (m_strSelectedAvatarName.empty())
		return;

	CJustModelAVT* pAVT =
		FindAvatar(m_strSelectedAvatarName.c_str());

	if (pAVT == NULL)
		return;

	if (getAnimatableState(pAVT->GetModelNode()) == 0)
	{
		CSystemProcScript::GetSingleton().CallLuaFunction(
			"OnSelectAvatarMotionEnd",
			ZZ_PARAM_STRING,
			m_strSelectedAvatarName.c_str(),
			ZZ_PARAM_END
		);
	}
}
int	CGameDataCreateAvatar::GetAvatarCount()
{
	return (int)( m_avatars_premium.size() + m_avatars_platinum.size() );
}