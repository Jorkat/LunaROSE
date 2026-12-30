#include "stdafx.h"
#include ".\cgamestateselectsvr.h"
#include "../Interface/ExternalUI/ExternalUILobby.h"
#include "../CCamera.h"
#include "../IO_Terrain.h"
#include "../interface/CUIMediator.h"



#include "../Game.h"
#include "../System/CGame.h"
#include "../TGameCtrl/TMsgBox.h"
#include "../Network/CNetwork.h"

#include "../Interface/ExternalUI/ExternalUILobby.h"
#include "../Interface/CTFontImpl.h"
#include "../Interface/IO_ImageRes.h"

#include "../Interface/IT_MGR.H"
#include "../Interface/Command/CTCmdHotExec.h"
#include "../Interface/Cursor/CCursor.h"

#include "../Common/IO_Quest.h"



#include "../CSkyDOME.H"
#include "TIme.h"
#include "SystemProcScript.h"
#include "../Interface/RmlUi/LunaRmlServerSelect.h"
#include "../Interface/RmlUi/LunaRmlInput.h"

CGameStateSelectSvr::CGameStateSelectSvr( int iID )
{
	m_iStateID = iID;
	m_iPrevState = 0;
}

CGameStateSelectSvr::~CGameStateSelectSvr(void)
{
}
int CGameStateSelectSvr::Update( bool bLostFocus )
{
	g_EUILobby.Update();
	LunaRmlServerSelect::Tick(g_pCApp->IsActive() != 0 && !bLostFocus);
	
	g_pCamera->Update ();

	D3DVECTOR PosENZIN = g_pCamera->Get_Position ();	
	g_pTerrain->SetCenterPosition( PosENZIN.x, PosENZIN.y );

	g_DayNNightProc.ShowAllEffect( false );

	::updateScene ();

	// processing  ...
	if ( !bLostFocus ) 
	{
		if ( ::beginScene() ) //  디바이스가 손실된 상태라면 0을 리턴하므로, 모든 렌더링 스킵
		{
			::clearScreen();
			::renderScene();

			// The new panel is drawn before the legacy lobby messageboxes and cursor.
			LunaRmlServerSelect::Draw();
			
		
			::beginSprite( D3DXSPRITE_ALPHABLEND );

			/// Screen message display
			g_UIMed.Draw();

			/// UI display
			g_EUILobby.Draw();
			
			::endSprite();		

			::endScene ();
			::swapBuffers();
		}
	}
	return 0;
}

int CGameStateSelectSvr::Enter( int iPrevStateID )
{
	m_iPrevState = iPrevStateID;
	return 1;
}

int CGameStateSelectSvr::Leave( int iNextStateID )
{
	LunaRmlServerSelect::Close();
	
	return 1;
}

void CGameStateSelectSvr::ServerDisconnected()
{
	g_EUILobby.ServerDisconnected();
}

int CGameStateSelectSvr::ProcMouseInput( UINT uiMsg, WPARAM wParam, LPARAM lParam )
{
	LunaRmlServerSelect::Sync(g_pCApp->IsActive() != 0);
	if (LunaRmlServerSelect::IsDrawing() && LunaRmlInput::ProcessMouse(g_pCApp->GetHWND(), uiMsg, wParam, lParam))
		return 1;

	if( g_EUILobby.MsgProc( uiMsg ,wParam, lParam) )
		return 1;	

	return 0;
}

int CGameStateSelectSvr::ProcKeyboardInput( UINT uiMsg, WPARAM wParam, LPARAM lParam )
{
	LunaRmlServerSelect::Sync(g_pCApp->IsActive() != 0);
	if (LunaRmlServerSelect::IsDrawing() && LunaRmlInput::ProcessKeyboard(g_pCApp->GetHWND(), uiMsg, wParam, lParam))
		return 1;

	if( g_EUILobby.MsgProc( uiMsg ,wParam, lParam) )
		return 1;

	return 0;
}