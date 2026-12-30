#include "stdafx.h"
#include ".\coptiondlg.h"
#include "../../../TGameCtrl/TComboBox.h"
#include "../../../TGameCtrl/TScrollBar.h"
#include "../../Game.h"
#include "../../System/CGame.h"
#include "../../CApplication.h"
#include "../it_mgr.h"
#include "../../Common/IO_STB.h"
#include "../../JCommandState.h"
#include "../Cursor/CCursor.h"
#include "../../Sound/MusicMgr.h"

#include "JContainer.h"
#include "TabbedPane.h"
#include "TComboBox.h"
#include "TScrollBar.h"
#include "TRadioBox.h"
#include "TRadioButton.h"
#include "TCheckBox.h"
#include "TriggerIme.h"
#include "TControlMgr.h"
#include "TEditBox.h"

#include "../../IO_Terrain.h"
#include "TriggerInfo.h"

#include "../RmlUi/LunaRmlDx9.h"
#include "../RmlUi/LunaRmlOptions.h"
#include "TListBox.h"
#include "TCommand.h"

COptionDlg::COptionDlg(void)
{
	ZeroMemory(&m_VideoOption, sizeof( t_OptionVideo ));
	m_iTab = IID_TABVIDEO;
	m_pAdptInfo = NULL;
}

COptionDlg::~COptionDlg(void)
{
	if(m_pAdptInfo)
	{
		TI_ReleaseAdptInfo();
		m_pAdptInfo = NULL;
	}
}

bool COptionDlg::Create( const char* szIDD )
{
	char*	pszName;
	if( CTDialog::Create( szIDD ) == false )
		return false;

	m_pAdptInfo = TI_ReadAdptInfoFile ();
	int	iAdptIDX = 0;

	SystemResolution *pResolution = m_pAdptInfo->pAdapter[ iAdptIDX ].pResolution;
	int iResCNT = m_pAdptInfo->pAdapter[ iAdptIDX ].nResolution;

	SupportedScreen Screen;

	for( int i = 0; i < iResCNT; ++i )
	{
		AddSupportedScreen( pResolution[ i ].pixel_width,
					pResolution[ i ].pixel_height,
					pResolution[ i ].pixel_color,
					pResolution[ i ].frequency );
	}
	for( int i = 0; i < 17; )
	{
		AddSupportedAntiAlising(i);
		if(i == 0)
			i = 2;
		else
			i *= 2;

	}

	CWinCtrl* pCtrl = Find( IID_TABBEDPANE );
	if( pCtrl && pCtrl->GetControlType() == CTRL_TABBEDPANE )
	{
		CTabbedPane* pPane = (CTabbedPane*)pCtrl;
		
		///VIDEO
		CJContainer* pContainer = pPane->GetTabContainer( IID_TABVIDEO );
		assert( pContainer );
		pCtrl = pContainer->Find( IID_COMBO_RESOLUTION );
		if( pCtrl && pCtrl->GetControlType() == CTRL_COMBOBOX )
		{
			CTComboBox* pComboBox = (CTComboBox*)pCtrl;
			std::vector<SupportedScreen>::iterator iter;
			for( iter = m_SupportedScreens.begin(); iter != m_SupportedScreens.end(); ++iter )
			{
				pComboBox->AddItem( CStr::Printf("%d*%d*%d", 
					iter->m_iWidth, iter->m_iHeight, iter->m_iDepth ) );
			}
		}

		pCtrl = pContainer->Find( IID_LIST_CAMERA );
		assert( pCtrl );
		if( pCtrl && pCtrl->GetControlType() == CTRL_LISTBOX )
		{
			CTListBox* pListBox = (CTListBox*)pCtrl;
			pListBox->SetExtent( 1 );
			for( int i = 0; i < 3; ++i )
			{
				pszName = CAMERA_NAME(i);
				if( pszName )
					pListBox->AppendText( pszName , g_dwWHITE );
			}
		}

		pCtrl = pContainer->Find( IID_LIST_ZNZIN );
		assert( pCtrl );
		if( pCtrl && pCtrl->GetControlType() == CTRL_LISTBOX )
		{
			CTListBox* pListBox = (CTListBox*)pCtrl;
			pListBox->SetExtent( 1 );
			for( int i = 0; i < 5; ++i )
				pListBox->AppendText( "1" , g_dwWHITE );
		}

		pCtrl = pContainer->Find( IID_LIST_ANTIALSING );
		assert( pCtrl );
		if( pCtrl && pCtrl->GetControlType() == CTRL_COMBOBOX )
		{
			CTComboBox* pComboBox = (CTComboBox*)pCtrl;
			pComboBox->AddItem( "0" );
		}


	/*	pCtrl = pContainer->Find( IID_LIST_GAMMA );
		assert( pCtrl );
		if( pCtrl && pCtrl->GetControlType() == CTRL_LISTBOX )
		{
			CTListBox* pListBox = (CTListBox*)pCtrl;
			pListBox->SetExtent( 1 );
			for( int i = 0; i < 5; ++i )
				pListBox->AppendText( "1" , g_dwWHITE );
		}*/

		///AUDIO
		pContainer = pPane->GetTabContainer( IID_TABAUDIO );
		assert( pContainer );
		pCtrl = pContainer->Find( IID_LIST_BGM );
		if( pCtrl && pCtrl->GetControlType() == CTRL_LISTBOX )
		{
			CTListBox* pListBox = (CTListBox*)pCtrl;
			for( int i = 0; i < MAX_BGM_VOLUME ; ++i )
			{
				//ltoa( g_ListBgmVolume[i], szTemp, 10 );
				pListBox->AppendText( "1", g_dwWHITE );
			}
		}


		pCtrl = pContainer->Find( IID_LIST_EFFECTSOUND );
		if( pCtrl && pCtrl->GetControlType() == CTRL_LISTBOX )
		{
			CTListBox* pListBox = (CTListBox*)pCtrl;
			for( int i = 0; i < MAX_EFFECT_VOLUME; ++i )
			{
				//ltoa( g_ListEffectVolume[i], szTemp, 10 );
				pListBox->AppendText("2", g_dwWHITE );
			}
		}
	}


	return true;
}
void COptionDlg::OnLButtonDown( unsigned iProcID )
{
	switch( iProcID )
	{
	case IID_COMBO_RESOLUTION:
		{
			CWinCtrl* pCtrl = Find( IID_TABBEDPANE );
			if( pCtrl && pCtrl->GetControlType() == CTRL_TABBEDPANE )
			{
				CTabbedPane* pPane = (CTabbedPane*)pCtrl;
				CJContainer* pContainer = pPane->GetTabContainer( IID_TABVIDEO );
				assert( pContainer );

				pCtrl = pContainer->Find( IID_COMBO_RESOLUTION );
				if( pCtrl && pCtrl->GetControlType() == CTRL_COMBOBOX )
				{
					CTComboBox* pComboBox = (CTComboBox*)pCtrl;
					short nResolutionIndex = pComboBox->GetSelectedItemID();

					pCtrl = pContainer->Find( IID_COMBO_FREQUENCY );
					if( pCtrl && pCtrl->GetControlType() == CTRL_COMBOBOX )
					{
						CTComboBox* pComboBox = (CTComboBox*)pCtrl;
						std::vector< int >::iterator iter;
						short iIndex = 0;
						short iSelectIndex = 0;
						pComboBox->ClearItem();
						for( iter = m_SupportedScreens[nResolutionIndex].m_Frequencys.begin();
							iter != m_SupportedScreens[nResolutionIndex].m_Frequencys.end();
							++iter, ++iIndex )
						{
							pComboBox->AddItem( CStr::Printf("%dHz",*iter ) );
							if( *iter == m_VideoOption.tResolution.iFrequency )
								iSelectIndex = iIndex;
						}
						pComboBox->SetSelectedItem( iSelectIndex );
					}
				}
			}
			break;
		}
	default:
		break;
	}
}
void COptionDlg::OnLButtonUp( unsigned iProcID )
{
	switch( iProcID )
	{
	case IID_BTN_ICONIZE:
		g_itMGR.AddDialogIcon( 	GetDialogType() );
		break;
	case IID_BTN_INITIALIZE:
		g_itMGR.InitInterfacePos();
		InitOption();
		break;
	case IID_TABBUTTON_VIDEO:
		m_iTab = IID_TABVIDEO;
		break;
	case IID_TABBUTTON_AUDIO:
		m_iTab = IID_TABAUDIO;
		break;
	case IID_TABBUTTON_PLAY:
		m_iTab = IID_TABPLAY;
		break;
	case IID_TABBUTTON_COMMUNITY:
		m_iTab = IID_TABCOMMUNITY;
		break;
	case IID_TABBUTTON_KEYBOARD:
		m_iTab = IID_TABKEYBOARD;
		break;
	case IID_BTN_CONFIRM:
		ChangeOption();
		SaveCurrentOption();
		Hide();
		break;
	//case IID_BTN_CANCEL:
	//	DoCancel();
	//	Hide();
	//	break;
	case IID_BTN_CLOSE:
		DoCancel();
		Hide();
		break;
	default:
		break;
	}
}

unsigned int COptionDlg::Process(UINT uiMsg,WPARAM wParam,LPARAM lParam)
{
	if(!IsVision()) return 0;
    if(m_rmlActive)
    {
        if(LunaRmlDx9::IsReady()&&LunaRmlOptions::Fits(::getScreenWidth(),::getScreenHeight()))
            return RmlProcess(uiMsg,wParam,lParam);
        RmlRestore();
    }
	
	unsigned iProcID = 0;
	if( iProcID = CTDialog::Process(uiMsg,wParam,lParam)) 
	{
		switch(uiMsg)
		{
		case WM_LBUTTONDOWN:
			OnLButtonDown( iProcID );
			break;
		case WM_LBUTTONUP:
			OnLButtonUp( iProcID );
			break;
		default:
			break;
		}
		return uiMsg;
	}
	return 0;
}

void COptionDlg::Show()
{
    if(m_rmlActive) DoCancel();
    RmlRestore();
    m_rmlPage=0;
    GetCurrentOption();
    CTDialog::Show();
    LunaRmlOptions::View view;
    if(LunaRmlOptions::Ensure(::getScreenWidth(),::getScreenHeight(),view)) RmlApply();
	//SaveCurrentOption();
}
void COptionDlg::Update( POINT ptMouse )
{
	if( !IsVision() ) return;
    if(m_rmlActive)
    {
        if(LunaRmlDx9::IsReady()&&LunaRmlOptions::Fits(::getScreenWidth(),::getScreenHeight()))
        { RmlUpdate(ptMouse);return; }
        RmlRestore();
    }
    CTDialog::Update( ptMouse );

	///실시간으로 볼륨 조정
	switch( m_iTab )
	{
	case IID_TABAUDIO:
		{
			CWinCtrl* pCtrl = Find( IID_TABBEDPANE );
			assert( pCtrl && pCtrl->GetControlType() == CTRL_TABBEDPANE );
			if( pCtrl && pCtrl->GetControlType() == CTRL_TABBEDPANE )
			{
				CTabbedPane* pPane = (CTabbedPane*)pCtrl;
				CJContainer* pContainer = pPane->GetTabContainer( IID_TABAUDIO );
				assert( pContainer );
				if( pContainer == NULL ) 
					return;


				pCtrl = pContainer->Find( IID_LIST_BGM );
				assert( pCtrl && pCtrl->GetControlType() == CTRL_LISTBOX );
				if( pCtrl && pCtrl->GetControlType() == CTRL_LISTBOX )
				{
					CTListBox* pListBox = ( CTListBox* )pCtrl;
					CMusicMgr::GetSingleton().SetVolume( g_ListBgmVolume[ pListBox->GetValue() ] );
				}

				pCtrl = pContainer->Find( IID_LIST_EFFECTSOUND );
				assert( pCtrl && pCtrl->GetControlType() == CTRL_LISTBOX );
				if( pCtrl && pCtrl->GetControlType() == CTRL_LISTBOX )
				{
					CTListBox* pListBox = ( CTListBox* )pCtrl;
					g_pSoundLIST->SetVolume( g_ListEffectVolume[ pListBox->GetValue() ] );
				}
			}
			break;
		}
	case IID_TABVIDEO:
		{
			/*CWinCtrl* pCtrl = Find( IID_TABBEDPANE );
			assert( pCtrl && pCtrl->GetControlType() == CTRL_TABBEDPANE );
			if( pCtrl && pCtrl->GetControlType() == CTRL_TABBEDPANE )
			{
				CTabbedPane* pPane = (CTabbedPane*)pCtrl;
				CJContainer* pContainer = pPane->GetTabContainer( IID_TABVIDEO );
				assert( pContainer );
				if( pContainer == NULL ) 
					return;


				pCtrl = pContainer->Find( IID_LIST_GAMMA );
				assert( pCtrl && pCtrl->GetControlType() == CTRL_LISTBOX );
				if( pCtrl && pCtrl->GetControlType() == CTRL_LISTBOX )
				{
					CTListBox* pListBox = ( CTListBox* )pCtrl;
					setGammaValue( c_GammaValues[ pListBox->GetValue() ] );		
				}
			}					*/
			break;
		}
	default:
		break;
	}
}



void COptionDlg::ChangeResolution( t_OptionResolution Resolution )
{

	int iWidth  = Resolution.iWidth;
	int iHeight = Resolution.iHeight;
	int iDepth  = Resolution.iDepth;
	int iFrequency = Resolution.iFrequency;

	///변경된 사항이 없다면 바꾸지 않는다.
	if( iWidth == m_VideoOption.tResolution.iWidth &&
		iHeight == m_VideoOption.tResolution.iHeight &&
		iDepth == m_VideoOption.tResolution.iDepth &&
		iFrequency == m_VideoOption.tResolution.iFrequency
		)
		return;


	if( iWidth != m_VideoOption.tResolution.iWidth ||
		iHeight != m_VideoOption.tResolution.iHeight ||
		iDepth != m_VideoOption.tResolution.iDepth )
	{
		g_pCApp->ResizeWindowByClientSize( iWidth, iHeight, iDepth, true );
		m_VideoOption.tResolution.iWidth  = iWidth;
		m_VideoOption.tResolution.iHeight = iHeight;
		m_VideoOption.tResolution.iDepth  = iDepth;
		g_ClientStorage.SetVideoOption( m_VideoOption );
	}
	
	if( iFrequency != m_VideoOption.tResolution.iFrequency )
	{
		setMonitorRefreshRate( iFrequency );
		//resetScreen();
	}

	LunaRmlDx9::ResetScreen();
	
	CCursor::GetInstance().ReloadCursor();


//	g_pCApp->SetWIDTH( g_GameDATA.m_nScrWidth );
//	g_pCApp->SetHEIGHT( g_GameDATA.m_nScrHeight );

	SIZE sizeScreen = { g_pCApp->GetWIDTH(), g_pCApp->GetHEIGHT() };
	CTIme::GetInstance().ChangeScreenSize( sizeScreen );
	_RPT2( _CRT_WARN,"Screen Width %d, Height %d\n", g_pCApp->GetWIDTH(), g_pCApp->GetHEIGHT() );
	g_itMGR.InitInterfacePos();
}

void COptionDlg::DoCancel()
{
	CMusicMgr::GetSingleton().SetVolume( g_ClientStorage.GetBgmVolumeByIndex( m_SoundOption.iBgmVolume ) );	
	g_pSoundLIST->SetVolume(g_ClientStorage.GetEffectVolumeByIndex( m_SoundOption.iEffectVolume ) );

}

void COptionDlg::ChangeKeyboardOption()
{
	CWinCtrl* pCtrl = Find( IID_TABBEDPANE );
	if( pCtrl && pCtrl->GetControlType() == CTRL_TABBEDPANE )
	{
		CTabbedPane* pPane = (CTabbedPane*)pCtrl;
		CJContainer* pContainer = pPane->GetTabContainer( IID_TABKEYBOARD );
		assert( pContainer );

		pCtrl = pContainer->Find( IID_RADIOBOX_KEYBOARD );
		assert( pCtrl );
		if( pCtrl && pCtrl->GetControlType() == CTRL_RADIOBOX )
		{
			CTRadioBox* pRadioBox = (CTRadioBox*)pCtrl;
			UINT uiPressedBtn = pRadioBox->GetPressedButtonID();
			switch( uiPressedBtn )
			{
			case IID_RADIOBTN_ENTERCHATTING:
				{
					m_KeyboardOption.iChattingMode = 0;
					it_SetKeyboardInputType( CTControlMgr::INPUTTYPE_NORMAL );
					break;
				}
			case IID_RADIOBTN_NORMALCHATTING:
				{
					m_KeyboardOption.iChattingMode = 1;
					it_SetKeyboardInputType( CTControlMgr::INPUTTYPE_AUTOENTER );
					///현재 포커스를 가진 EditBox가 없을경우 채팅창 EditBox에 강제로 포커스를 준다.
					CTDialog* pDlg = g_itMGR.FindDlg( DLG_TYPE_CHAT );
					if( CTEditBox::s_pFocusEdit == NULL && pDlg != NULL  )
						pDlg->Show();

					break;
				}
			default:
				break;
			}
		}
	}
}
void COptionDlg::ChangeVideoOption()
{
	CWinCtrl* pCtrl = Find( IID_TABBEDPANE );
	if( pCtrl && pCtrl->GetControlType() == CTRL_TABBEDPANE )
	{
		CTabbedPane* pPane = (CTabbedPane*)pCtrl;
		CJContainer* pContainer = pPane->GetTabContainer( IID_TABVIDEO );
		assert( pContainer );

		pCtrl = pContainer->Find( IID_LIST_CAMERA );
		assert( pCtrl );
		if( !m_rmlApplying && pCtrl && pCtrl->GetControlType() == CTRL_LISTBOX )
		{
			CTListBox* pListBox = (CTListBox*)pCtrl;
			short iID = pListBox->GetValue();
			if( m_VideoOption.iCamera != iID )
			{
				g_ClientStorage.ApplyCameraOption( iID );
				m_VideoOption.iCamera = iID;
			}
		}

		pCtrl = pContainer->Find( IID_LIST_ZNZIN );
		assert( pCtrl );
		if( pCtrl && pCtrl->GetControlType() == CTRL_LISTBOX )
		{
			CTListBox* pListBox = (CTListBox*)pCtrl;
			short iID = pListBox->GetValue();
			if( m_VideoOption.iPerformance != iID )
			{
				setDisplayQualityLevel( c_iPeformances[iID] );
				
				//UINT i = g_ClientStorage.GetVideoResolution();
				//
				//int iWidth  = RESOLUTION_WIDTH( i );
				//int iHeight = RESOLUTION_HEIGHT( i );
				//int iDepth  = RESOLUTION_DEPTH( i );

				//setScreen( iWidth, iHeight, iDepth, g_pCApp->IsFullScreenMode() );
				//setBuffer ( iWidth, iHeight, iDepth );
				//resetScreen();

				m_VideoOption.iPerformance = iID;

				//----------------------------------------------------------------------------------------------------				
				/// @brief wide terrain 갱신
				//----------------------------------------------------------------------------------------------------
				/*if( iID < 4 )
					g_pTerrain->SubWideMap( 0 );	*/			
			}
		}


		pCtrl = pContainer->Find( IID_COMBO_RESOLUTION );
		if( pCtrl && pCtrl->GetControlType() == CTRL_COMBOBOX )
		{
			CTComboBox* pComboBox = (CTComboBox*)pCtrl;
			short iID = pComboBox->GetSelectedItemID();

			assert( iID >= 0 && iID < (int)m_SupportedScreens.size() );
			if( iID >= 0 && iID < (int)m_SupportedScreens.size() )
			{
				pCtrl = pContainer->Find( IID_COMBO_FREQUENCY );
				if( pCtrl && pCtrl->GetControlType() == CTRL_COMBOBOX )
				{
					CTComboBox* pComboBox = (CTComboBox*)pCtrl;
					int iFrequencyIndex = pComboBox->GetSelectedItemID();
					assert( iFrequencyIndex >= 0 && iFrequencyIndex < (int)m_SupportedScreens[iID].m_Frequencys.size() );

					if( iFrequencyIndex >= 0 && iFrequencyIndex < (int)m_SupportedScreens[iID].m_Frequencys.size() )
					{
						t_OptionResolution Resolution;
						Resolution.iWidth      = m_SupportedScreens[ iID ].m_iWidth;
						Resolution.iHeight     = m_SupportedScreens[ iID ].m_iHeight;
						Resolution.iDepth      = m_SupportedScreens[ iID ].m_iDepth;
						Resolution.iFrequency  = m_SupportedScreens[ iID ].m_Frequencys[ iFrequencyIndex];

						ChangeResolution( Resolution );
						
						m_VideoOption.tResolution = Resolution;
					}
				}
			}
		}

		pCtrl = pContainer->Find( IID_RADIOBOX_FULLSCREEN );
		assert( pCtrl );
		if( pCtrl && pCtrl->GetControlType() == CTRL_RADIOBOX )
		{
			CTRadioBox* pRadioBox = (CTRadioBox*)pCtrl;
			UINT uiPressedBtn = pRadioBox->GetPressedButtonID();
			switch( uiPressedBtn )
			{
			case IID_RADIOBUTTON_FULLSCREEN:
				{
					if( m_VideoOption.iFullScreen == 0 && !g_pCApp->IsFullScreenMode())
					{
						CGame::GetInstance().ChangeScreenMode();
						m_VideoOption.iFullScreen = 1;
					}
					break;
				}
			case IID_RADIOBUTTON_WINDOWMODE:
				{
					if( m_VideoOption.iFullScreen == 1 && g_pCApp->IsFullScreenMode() )
					{
						CGame::GetInstance().ChangeScreenMode();
						m_VideoOption.iFullScreen = 0;
					}
					break;
				}
			default:
				break;
			}
		}

		pCtrl = pContainer->Find(IID_CHECKBOX_BACKGROUND_RENDERING);

		if (pCtrl && pCtrl->GetControlType() == CTRL_CHECKBOX)
		{
			CTCheckBox* pCheckBox = (CTCheckBox*)pCtrl;

			g_ClientStorage.SetBackgroundRendering(
				pCheckBox->IsCheck()
			);
		}

		pCtrl = pContainer->Find( IID_LIST_ANTIALSING );
		assert( pCtrl );
		if( !m_rmlApplying && pCtrl && pCtrl->GetControlType() == CTRL_COMBOBOX )
		{
			CTComboBox* pComboBox = (CTComboBox*)pCtrl;
			//char* cID = pComboBox->GetSelectedItem();
			short iID = atoi( pComboBox->GetSelectedItem() );
			if( m_VideoOption.iAntiAlising != iID )
			{
				setFullSceneAntiAliasing( iID );
				m_VideoOption.iAntiAlising = iID;
				LunaRmlDx9::ResetScreen();
			}
		}
	}
}
void COptionDlg::ChangeAudioOption()
{
	CWinCtrl* pCtrl = Find( IID_TABBEDPANE );
	if( pCtrl && pCtrl->GetControlType() == CTRL_TABBEDPANE )
	{
		CTabbedPane* pPane = (CTabbedPane*)pCtrl;
		CJContainer* pContainer = pPane->GetTabContainer( IID_TABAUDIO );
		assert( pContainer );

		pCtrl = pContainer->Find( IID_LIST_BGM );
		if( pCtrl && pCtrl->GetControlType() == CTRL_LISTBOX )
		{
			CTListBox* pListBox = (CTListBox*)pCtrl;
			m_SoundOption.iBgmVolume = pListBox->GetValue();

			CMusicMgr::GetSingleton().SetVolume( g_ListBgmVolume[ pListBox->GetValue() ] );			
		}
		else
		{
			assert( 0 && "Not Found Bgm Volume List" );
		}

		pCtrl = pContainer->Find( IID_LIST_EFFECTSOUND );
		if( pCtrl && pCtrl->GetControlType() == CTRL_LISTBOX )
		{
			CTListBox* pListBox = (CTListBox*)pCtrl;
			m_SoundOption.iEffectVolume = pListBox->GetValue();
			g_pSoundLIST->SetVolume( g_ListEffectVolume[ pListBox->GetValue() ] );		
		}
		else
		{
			assert( 0 && "Not Found Effect Volume List" );
		}
	}
}

void COptionDlg::ChangePlayOption()
{
	CWinCtrl* pCtrl = Find( IID_TABBEDPANE );
	if( pCtrl && pCtrl->GetControlType() == CTRL_TABBEDPANE )
	{
		CTabbedPane* pPane = (CTabbedPane*)pCtrl;
		CJContainer* pContainer = pPane->GetTabContainer( IID_TABPLAY );
		assert( pContainer );
		pCtrl = pContainer->Find( IID_RADIOBOX_CONTROL );

		assert( pCtrl && pCtrl->GetControlType() == CTRL_RADIOBOX );
		if( pCtrl && pCtrl->GetControlType() == CTRL_RADIOBOX )
		{
			CTRadioBox* pRadioBox = (CTRadioBox*)pCtrl;
			switch( pRadioBox->GetPressedButtonID() )
			{
			case IID_RADIOBUTTON_DEFAULTCONTROL:
				g_UserInputSystem.ChangeUserInputStyle( DEFAULT_USER_INPUT_STYLE );
				m_PlayOption.uiControlType = 0;
				break;
			case IID_RADIOBUTTON_SEVENHEARTSCONTROL:
				g_UserInputSystem.ChangeUserInputStyle( SEVENHEARTS_USER_INPUT_STYLE );
				m_PlayOption.uiControlType = 1;
				break;
			default:
				break;
			}
		}

		pCtrl = pContainer->Find( IID_CHECKBOX_SHOWPCNAME );
		assert( pCtrl && pCtrl->GetControlType() == CTRL_CHECKBOX );
		if( pCtrl && pCtrl->GetControlType() == CTRL_CHECKBOX )
		{
			CTCheckBox* pCheckBox = (CTCheckBox*)pCtrl;
			if( pCheckBox->IsCheck() )
				m_PlayOption.iShowPcName = 1;
			else
				m_PlayOption.iShowPcName = 0;
		}

		pCtrl = pContainer->Find( IID_CHECKBOX_SHOWNPCNAME );
		assert( pCtrl && pCtrl->GetControlType() == CTRL_CHECKBOX );
		if( pCtrl && pCtrl->GetControlType() == CTRL_CHECKBOX )
		{
			CTCheckBox* pCheckBox = (CTCheckBox*)pCtrl;
			if( pCheckBox->IsCheck() )
				m_PlayOption.iShowNpcName = 1;
			else
				m_PlayOption.iShowNpcName = 0;
		}

	}
}
void COptionDlg::ChangeOption()
{
	ChangeVideoOption();
	ChangeAudioOption();
	ChangePlayOption();
	ChangeCommunityOption();
	ChangeKeyboardOption();
}

void COptionDlg::InitOption()
{
	switch( m_iTab )
	{
	case IID_TABVIDEO:
		ChangeVideoOption();
		break;
	case IID_TABAUDIO:
		ChangeAudioOption();
		break;
	case IID_TABPLAY:
		ChangePlayOption();
		break;
	case IID_TABCOMMUNITY:
		ChangeCommunityOption();
		break;
	default:
		break;
	}


	/*CTComboBox* pComboBox = NULL;
	if( pComboBox = GetComboBox( IID_COMBO_RESOLUTION ) )
		pComboBox->SetSelectedItem(RESOLUTION_DEFAULT);

	if( pComboBox = GetComboBox( IID_COMBO_CAMERA ) )
		pComboBox->SetSelectedItem(g_iDefaultCamera);

	CWinCtrl* pCtrl = Find( IID_BGM_SCROLLBAR );
	if( pCtrl && pCtrl->GetControlType() == CTRL_SCROLLBAR )
	{
		CTScrollBar* pScrollBar = ( CTScrollBar*)pCtrl;
		m_SoundOption.iBgmVolume = DEFAULT_BGM_VOLUME;
		pScrollBar->SetValue( m_SoundOption.iBgmVolume );
	}

	pCtrl = Find( IID_EFFECT_SCROLLBAR );
	if( pCtrl && pCtrl->GetControlType() == CTRL_SCROLLBAR )
	{
		CTScrollBar* pScrollBar = ( CTScrollBar*)pCtrl;
		m_SoundOption.iEffectVolume = DEFAULT_EFFECT_VOLUME;
		pScrollBar->SetValue( m_SoundOption.iEffectVolume );
	}*/
}

void COptionDlg::SaveCurrentOption()
{
	CWinCtrl* pCtrl = Find( IID_TABBEDPANE );
	if( pCtrl && pCtrl->GetControlType() == CTRL_TABBEDPANE )
	{
		CTabbedPane* pPane = (CTabbedPane*)pCtrl;
		CJContainer* pContainer = pPane->GetTabContainer( IID_TABAUDIO );
		assert( pContainer );

		pCtrl = pContainer->Find( IID_LIST_BGM );
		if( pCtrl && pCtrl->GetControlType() == CTRL_LISTBOX )
		{
			CTListBox* pListBox = (CTListBox*)pCtrl;
			m_SoundOption.iBgmVolume = pListBox->GetValue();

			CMusicMgr::GetSingleton().SetVolume( g_ClientStorage.GetBgmVolumeByIndex( m_SoundOption.iBgmVolume ) );			
		}

		pCtrl = pContainer->Find( IID_LIST_EFFECTSOUND );
		if( pCtrl && pCtrl->GetControlType() == CTRL_LISTBOX )
		{
			CTListBox* pListBox = (CTListBox*)pCtrl;
			m_SoundOption.iEffectVolume = pListBox->GetValue();
			g_pSoundLIST->SetVolume( g_ClientStorage.GetEffectVolumeByIndex( m_SoundOption.iEffectVolume ) );		
		}
	}	

	g_ClientStorage.SetKeyboardOption( m_KeyboardOption );
	g_ClientStorage.SetVideoOption( m_VideoOption );
	g_ClientStorage.SetSoundOption( m_SoundOption );
	g_ClientStorage.SetPlayOption( m_PlayOption );
	g_ClientStorage.SetCommunityOption( m_CommunityOption );
	g_ClientStorage.Save();
}

void COptionDlg::GetCurrentOption()
{
	g_ClientStorage.GetKeyboardOption( m_KeyboardOption );
	g_ClientStorage.GetCommunityOption( m_CommunityOption );
	g_ClientStorage.GetVideoOption( m_VideoOption );
	g_ClientStorage.GetSoundOption( m_SoundOption );
	g_ClientStorage.GetPlayOption( m_PlayOption );

	CWinCtrl* pCtrl = Find( IID_TABBEDPANE );
	if( pCtrl && pCtrl->GetControlType() == CTRL_TABBEDPANE )
	{
		CTabbedPane* pPane = (CTabbedPane*)pCtrl;

		///커뮤니티
		CJContainer* pContainer = pPane->GetTabContainer( IID_TABCOMMUNITY );
		assert( pContainer );
		if( pContainer )
		{
			pCtrl = pContainer->Find( IID_RADIOBOX_WHISPER );
			assert( pCtrl );
			if( pCtrl && pCtrl->GetControlType() == CTRL_RADIOBOX )
			{
				CTRadioBox* pRadioBox = (CTRadioBox*)pCtrl;
				if( m_CommunityOption.iWhisper )
					pRadioBox->SetPressedButton( IID_RADIOBTN_WHISPER_ON );
				else
					pRadioBox->SetPressedButton( IID_RADIOBTN_WHISPER_OFF );

			}

			pCtrl = pContainer->Find( IID_RADIOBOX_ADDFRIEND );
			assert( pCtrl );
			if( pCtrl && pCtrl->GetControlType() == CTRL_RADIOBOX )
			{
				CTRadioBox* pRadioBox = (CTRadioBox*)pCtrl;
				if( m_CommunityOption.iAddFriend )
					pRadioBox->SetPressedButton( IID_RADIOBTN_ADDFRIEND_ON );
				else
					pRadioBox->SetPressedButton( IID_RADIOBTN_ADDFRIEND_OFF );
			}

			pCtrl = pContainer->Find( IID_RADIOBOX_EXCHANGE );
			assert( pCtrl );
			if( pCtrl && pCtrl->GetControlType() == CTRL_RADIOBOX )
			{
				CTRadioBox* pRadioBox = (CTRadioBox*)pCtrl;
				if( m_CommunityOption.iExchange )
					pRadioBox->SetPressedButton( IID_RADIOBTN_EXCHANGE_ON );
				else
					pRadioBox->SetPressedButton( IID_RADIOBTN_EXCHANGE_OFF );
			}

			pCtrl = pContainer->Find( IID_RADIOBOX_PARTY );
			assert( pCtrl );
			if( pCtrl && pCtrl->GetControlType() == CTRL_RADIOBOX )
			{
				CTRadioBox* pRadioBox = (CTRadioBox*)pCtrl;
				if( m_CommunityOption.iParty )
					pRadioBox->SetPressedButton( IID_RADIOBTN_PARTY_ON );
				else
					pRadioBox->SetPressedButton( IID_RADIOBTN_PARTY_OFF );
			}

			pCtrl = pContainer->Find( IID_RADIOBOX_MESSANGER );
			assert( pCtrl );
			if( pCtrl && pCtrl->GetControlType() == CTRL_RADIOBOX )
			{
				CTRadioBox* pRadioBox = (CTRadioBox*)pCtrl;
				if( m_CommunityOption.iMessanger )
					pRadioBox->SetPressedButton( IID_RADIOBTN_MESSANGER_ON );
				else
					pRadioBox->SetPressedButton( IID_RADIOBTN_MESSANGER_OFF );
			}


		}
		///비디오
		pContainer = pPane->GetTabContainer( IID_TABVIDEO );
		assert( pContainer );

	
		int iResolutionIndex = GetCurrentResolutionIndex();
		pCtrl = pContainer->Find( IID_COMBO_RESOLUTION );
		if( pCtrl && pCtrl->GetControlType() == CTRL_COMBOBOX )
		{
			CTComboBox* pComboBox = (CTComboBox*)pCtrl;
			pComboBox->SetSelectedItem( iResolutionIndex );
		}

		
		pCtrl = pContainer->Find( IID_COMBO_FREQUENCY );
		if( pCtrl && pCtrl->GetControlType() == CTRL_COMBOBOX )
		{
			CTComboBox* pComboBox = (CTComboBox*)pCtrl;
			std::vector< int >::iterator iter;
			short iIndex = 0;
			short iSelectIndex = 0;
			pComboBox->ClearItem();
			for( iter = m_SupportedScreens[iResolutionIndex].m_Frequencys.begin();
				 iter != m_SupportedScreens[iResolutionIndex].m_Frequencys.end();
				 ++iter, ++iIndex )
			{
				pComboBox->AddItem( CStr::Printf("%dHz",*iter ) );
				if( *iter == m_VideoOption.tResolution.iFrequency )
					iSelectIndex = iIndex;

			}
			pComboBox->SetSelectedItem( iSelectIndex );
		}

		pCtrl = pContainer->Find( IID_LIST_ANTIALSING );
		if( pCtrl && pCtrl->GetControlType() == CTRL_COMBOBOX )
		{
			CTComboBox* pComboBox = (CTComboBox*)pCtrl;
			std::vector< SupportedAntiAlising >::iterator iter;
			short iIndex = 0;
			short iSelectIndex = 0;
			pComboBox->ClearItem();
			for( iter = m_SupportedAntiAlising.begin();
				 iter != m_SupportedAntiAlising.end();
				 ++iter, ++iIndex )
			{
				pComboBox->AddItem( CStr::Printf("%d",iter->m_iAntiAlising ) );
				if( iter->m_iAntiAlising == m_VideoOption.iAntiAlising )
					iSelectIndex = iIndex;

			}
			pComboBox->SetSelectedItem( iSelectIndex );
		}

		pCtrl = pContainer->Find(IID_CHECKBOX_BACKGROUND_RENDERING);

		if (pCtrl && pCtrl->GetControlType() == CTRL_CHECKBOX)
		{
			CTCheckBox* pCheckBox = (CTCheckBox*)pCtrl;

			if (g_ClientStorage.IsBackgroundRenderingEnabled())
				pCheckBox->SetCheck();
			else
				pCheckBox->SetUncheck();
		}


		/// 그리고 해당 해상도에 맞는 주파수를 넣어주고 저장된 주파수를 선택한다.
		pCtrl = pContainer->Find( IID_SCROLLBAR_CAMERA );
		assert( pCtrl );
		if( pCtrl && pCtrl->GetControlType() == CTRL_SCROLLBAR )
		{
			CTScrollBar* pScrollBar = (CTScrollBar*)pCtrl;
			pScrollBar->SetValue( m_VideoOption.iCamera );
		}

		pCtrl = pContainer->Find( IID_SCROLLBAR_PERFORMANCE );
		assert( pCtrl );
		if( pCtrl && pCtrl->GetControlType() == CTRL_SCROLLBAR )
		{
			CTScrollBar* pScrollBar = (CTScrollBar*)pCtrl;
			pScrollBar->SetValue( m_VideoOption.iPerformance );
		}

		
		pCtrl = pContainer->Find( IID_RADIOBOX_FULLSCREEN );
		assert( pCtrl );
		if( pCtrl && pCtrl->GetControlType() == CTRL_RADIOBOX )
		{
			CTRadioBox* pRadioBox = (CTRadioBox*)pCtrl;
			if( m_VideoOption.iFullScreen )
				pRadioBox->SetPressedButton( IID_RADIOBUTTON_FULLSCREEN );
			else
				pRadioBox->SetPressedButton( IID_RADIOBUTTON_WINDOWMODE );

		}


		///사운드 볼륨

		pContainer = pPane->GetTabContainer( IID_TABAUDIO );
		assert( pContainer );

		CWinCtrl* pCtrl = pContainer->Find( IID_SCROLLBAR_BGM );
		if( pCtrl && pCtrl->GetControlType() == CTRL_SCROLLBAR )
		{
			CTScrollBar* pScrollBar = (CTScrollBar*)pCtrl;
			if( m_SoundOption.iBgmVolume < 0 || m_SoundOption.iBgmVolume >= MAX_BGM_VOLUME )
				m_SoundOption.iBgmVolume = DEFAULT_BGM_VOLUME ;

			pScrollBar->SetValue( m_SoundOption.iBgmVolume );
		}

		pCtrl = pContainer->Find( IID_SCROLLBAR_EFFECTSOUND );
		if( pCtrl && pCtrl->GetControlType() == CTRL_SCROLLBAR )
		{
			CTScrollBar* pScrollBar = (CTScrollBar*)pCtrl;
			if( m_SoundOption.iEffectVolume < 0 || m_SoundOption.iEffectVolume >= MAX_EFFECT_VOLUME )
				m_SoundOption.iEffectVolume = DEFAULT_EFFECT_VOLUME ;

			pScrollBar->SetValue( m_SoundOption.iEffectVolume );
		}

		////Play Option
		pContainer = pPane->GetTabContainer( IID_TABPLAY );
		assert( pContainer );
		
		pCtrl = pContainer->Find( IID_RADIOBOX_CONTROL );
		assert( pCtrl );
		if( pCtrl && pCtrl->GetControlType() == CTRL_RADIOBOX )
		{
			CTRadioBox* pRadioBox = (CTRadioBox*)pCtrl;
			if( m_PlayOption.uiControlType )
				pRadioBox->SetPressedButton( IID_RADIOBUTTON_SEVENHEARTSCONTROL );
			else
				pRadioBox->SetPressedButton( IID_RADIOBUTTON_DEFAULTCONTROL );
		}

		pCtrl = pContainer->Find( IID_CHECKBOX_SHOWPCNAME );
		assert( pCtrl );
		if( pCtrl && pCtrl->GetControlType() == CTRL_CHECKBOX )
		{
			CTCheckBox* pCheckBox = (CTCheckBox*)pCtrl;
			if( m_PlayOption.iShowPcName )
				pCheckBox->SetCheck();
			else
				pCheckBox->SetUncheck();
		}


		pCtrl = pContainer->Find( IID_CHECKBOX_SHOWNPCNAME );
		assert( pCtrl );
		if( pCtrl && pCtrl->GetControlType() == CTRL_CHECKBOX )
		{
			CTCheckBox* pCheckBox = (CTCheckBox*)pCtrl;
			if( m_PlayOption.iShowNpcName )
				pCheckBox->SetCheck();
			else
				pCheckBox->SetUncheck();
		}

		///Keyboard
		pContainer = pPane->GetTabContainer( IID_TABKEYBOARD );
		assert( pContainer );
		if( pContainer )
		{
			pCtrl = pContainer->Find( IID_RADIOBOX_KEYBOARD );
			assert( pCtrl );
			if( pCtrl && pCtrl->GetControlType() == CTRL_RADIOBOX )
			{
				CTRadioBox* pRadioBox = (CTRadioBox*)pCtrl;
				if( m_KeyboardOption.iChattingMode )
					pRadioBox->SetPressedButton( IID_RADIOBTN_NORMALCHATTING );
				else
					pRadioBox->SetPressedButton( IID_RADIOBTN_ENTERCHATTING );
			}
		}
	}
}

CTComboBox*	COptionDlg::GetComboBox( int ComboBoxID )
{
	CWinCtrl* pCtrl = Find( ComboBoxID );
	if( pCtrl && pCtrl->GetControlType() == CTRL_COMBOBOX )
		return (CTComboBox*)pCtrl;

	return NULL;
}

///Alt+Enter로 화면모드 전환시 처리할 사항
void COptionDlg::ChangeScreenModeByHotKey()
{
	CWinCtrl* pCtrl = Find( IID_TABBEDPANE );
	if( pCtrl && pCtrl->GetControlType() == CTRL_TABBEDPANE )
	{
		CTabbedPane* pPane = (CTabbedPane*)pCtrl;
		CJContainer* pContainer = pPane->GetTabContainer( IID_TABVIDEO );
		assert( pContainer );

		pCtrl = pContainer->Find( IID_RADIOBOX_FULLSCREEN );
		assert( pCtrl );
		if( pCtrl && pCtrl->GetControlType() == CTRL_RADIOBOX )
		{
			CTRadioBox* pRadioBox = (CTRadioBox*)pCtrl;
			if( g_pCApp->IsFullScreenMode() )
			{
				pRadioBox->SetPressedButton( IID_RADIOBUTTON_FULLSCREEN );
				m_VideoOption.iFullScreen = 1;
				g_ClientStorage.SetVideoFullScreen( 1 );
			}
			else
			{
				pRadioBox->SetPressedButton( IID_RADIOBUTTON_WINDOWMODE );
				m_VideoOption.iFullScreen = 0;
				g_ClientStorage.SetVideoFullScreen( 0 );
			}
		}
	}
}

void COptionDlg::AddSupportedScreen( int iWidth, int iHeight, int iDepth, int iFrequency )
{
	std::vector<SupportedScreen>::iterator iter;
	for( iter = m_SupportedScreens.begin(); iter != m_SupportedScreens.end(); ++iter )
	{
		if( iter->IsEqual( iWidth, iHeight, iDepth ) )
		{
			iter->m_Frequencys.push_back( iFrequency );
			return;
		}
	}

	SupportedScreen Screen;
	Screen.m_iWidth = iWidth;
	Screen.m_iHeight = iHeight;
	Screen.m_iDepth = iDepth;
	Screen.m_Frequencys.push_back( iFrequency );
	m_SupportedScreens.push_back( Screen );
}

void COptionDlg::AddSupportedAntiAlising( int iOption )
{
	std::vector<SupportedAntiAlising>::iterator iter;
	for( iter = m_SupportedAntiAlising.begin(); iter != m_SupportedAntiAlising.end(); ++iter )
	{
		if( iter->IsEqual( iOption)  )
		{
			return;
		}
	}
	SupportedAntiAlising AntiAlising;
	AntiAlising.m_iAntiAlising = iOption;
	m_SupportedAntiAlising.push_back( AntiAlising );
}

int  COptionDlg::GetCurrentResolutionIndex()
{
	std::vector<SupportedScreen>::iterator iter;
	int iCount = 0;
	for( iter = m_SupportedScreens.begin(); iter != m_SupportedScreens.end(); ++iter, ++iCount )
	{
		if( iter->IsEqual( m_VideoOption.tResolution.iWidth,
			m_VideoOption.tResolution.iHeight,
			m_VideoOption.tResolution.iDepth ) )
		{
			return iCount;
		}
	}
	assert( 0 && "Invalid Save Resolution Value");
	return 0;
}

void COptionDlg::ChangeCommunityOption()
{
	CWinCtrl* pCtrl = Find( IID_TABBEDPANE );
	if( pCtrl && pCtrl->GetControlType() == CTRL_TABBEDPANE )
	{
		CTabbedPane* pPane = (CTabbedPane*)pCtrl;
		CJContainer* pContainer = pPane->GetTabContainer( IID_TABCOMMUNITY );
		assert( pContainer );
		
		if( pContainer == NULL ) return;

		pCtrl = pContainer->Find( IID_RADIOBOX_WHISPER );
		assert( pCtrl && pCtrl->GetControlType() == CTRL_RADIOBOX );
		if( pCtrl && pCtrl->GetControlType() == CTRL_RADIOBOX )
		{
			CTRadioBox* pRadioBox = (CTRadioBox*)pCtrl;
			switch( pRadioBox->GetPressedButtonID() )
			{
			case IID_RADIOBTN_WHISPER_ON:
				m_CommunityOption.iWhisper = 1;
				break;
			case IID_RADIOBTN_WHISPER_OFF:
				m_CommunityOption.iWhisper = 0;
				break;
			default:
				break;
			}
		}

		pCtrl = pContainer->Find( IID_RADIOBOX_ADDFRIEND );
		assert( pCtrl && pCtrl->GetControlType() == CTRL_RADIOBOX );
		if( pCtrl && pCtrl->GetControlType() == CTRL_RADIOBOX )
		{
			CTRadioBox* pRadioBox = (CTRadioBox*)pCtrl;
			switch( pRadioBox->GetPressedButtonID() )
			{
			case IID_RADIOBTN_ADDFRIEND_ON:
				m_CommunityOption.iAddFriend = 1;
				break;
			case IID_RADIOBTN_ADDFRIEND_OFF:
				m_CommunityOption.iAddFriend = 0;
				break;
			default:
				break;
			}
		}

		pCtrl = pContainer->Find( IID_RADIOBOX_EXCHANGE );
		assert( pCtrl && pCtrl->GetControlType() == CTRL_RADIOBOX );
		if( pCtrl && pCtrl->GetControlType() == CTRL_RADIOBOX )
		{
			CTRadioBox* pRadioBox = (CTRadioBox*)pCtrl;
			switch( pRadioBox->GetPressedButtonID() )
			{
			case IID_RADIOBTN_EXCHANGE_ON:
				m_CommunityOption.iExchange = 1;
				break;
			case IID_RADIOBTN_EXCHANGE_OFF:
				m_CommunityOption.iExchange = 0;
				break;
			default:
				break;
			}
		}


		pCtrl = pContainer->Find( IID_RADIOBOX_PARTY );
		assert( pCtrl && pCtrl->GetControlType() == CTRL_RADIOBOX );
		if( pCtrl && pCtrl->GetControlType() == CTRL_RADIOBOX )
		{
			CTRadioBox* pRadioBox = (CTRadioBox*)pCtrl;
			switch( pRadioBox->GetPressedButtonID() )
			{
			case IID_RADIOBTN_PARTY_ON:
				m_CommunityOption.iParty = 1;
				break;
			case IID_RADIOBTN_PARTY_OFF:
				m_CommunityOption.iParty = 0;
				break;
			default:
				break;
			}
		}

		pCtrl = pContainer->Find( IID_RADIOBOX_MESSANGER );
		assert( pCtrl && pCtrl->GetControlType() == CTRL_RADIOBOX );
		if( pCtrl && pCtrl->GetControlType() == CTRL_RADIOBOX )
		{
			CTRadioBox* pRadioBox = (CTRadioBox*)pCtrl;
			switch( pRadioBox->GetPressedButtonID() )
			{
			case IID_RADIOBTN_MESSANGER_ON:
				m_CommunityOption.iMessanger = 1;
				break;
			case IID_RADIOBTN_MESSANGER_OFF:
				m_CommunityOption.iMessanger = 0;
				break;
			default:
				break;
			}
		}

	}
}
void COptionDlg::InitVideoOption()
{

}

void COptionDlg::InitAudioOption()
{
	
}

void COptionDlg::InitPlayOption()
{
	
}

void COptionDlg::InitCommunityOption()
{
	
}
void COptionDlg::Draw()
{
	if( !IsVision() ) return;
    if(RmlDraw()) return;
	CTDialog::Draw();
	if( IID_TABKEYBOARD == m_iTab )
	{
		D3DXMATRIX mat;	
		D3DXMatrixTranslation( &mat, (float)m_sPosition.x, (float)m_sPosition.y,0.0f);
		::setTransformSprite( mat );
		
		
		::drawFont( g_GameDATA.m_hFONT[ FONT_NORMAL_BOLD ], true, 75,  97, g_dwBLACK,  STR_ENTERCHATTING_MODE );
		::drawFont( g_GameDATA.m_hFONT[ FONT_NORMAL_BOLD ], true, 75, 136, g_dwBLACK,  STR_NORMALCHATTING_MODE );
		
	}
}

// LunaROSE RmlUi Game Options. The legacy controls remain the settings model:
// the established engine apply/save functions still own every setting.
CWinCtrl* COptionDlg::OptionControl(int tab,int id,int type)
{
    CWinCtrl* ctrl=Find(IID_TABBEDPANE);
    if(!ctrl||ctrl->GetControlType()!=CTRL_TABBEDPANE) return NULL;
    CJContainer* container=((CTabbedPane*)ctrl)->GetTabContainer(tab);
    ctrl=container?container->Find(id):NULL;
    return ctrl&&ctrl->GetControlType()==type?ctrl:NULL;
}

int COptionDlg::OptionList(int tab,int id)
{
    CTListBox* list=(CTListBox*)OptionControl(tab,id,CTRL_LISTBOX);
    return list?list->GetValue():0;
}
int COptionDlg::OptionCombo(int id)
{
    CTComboBox* combo=(CTComboBox*)OptionControl(IID_TABVIDEO,id,CTRL_COMBOBOX);
    return combo?combo->GetSelectedItemID():-1;
}
int COptionDlg::OptionRadio(int tab,int id)
{
    CTRadioBox* radio=(CTRadioBox*)OptionControl(tab,id,CTRL_RADIOBOX);
    return radio?radio->GetPressedButtonID():-1;
}
bool COptionDlg::OptionCheck(int tab,int id)
{
    CTCheckBox* check=(CTCheckBox*)OptionControl(tab,id,CTRL_CHECKBOX);
    return check&&check->IsCheck();
}
void COptionDlg::OptionSetRadio(int tab,int id,int button)
{
    if(CTRadioBox* radio=(CTRadioBox*)OptionControl(tab,id,CTRL_RADIOBOX))
        radio->SetPressedButton(button);
}
void COptionDlg::OptionSetCheck(int tab,int id,bool value)
{
    if(CTCheckBox* check=(CTCheckBox*)OptionControl(tab,id,CTRL_CHECKBOX))
    {
        if(value) check->SetCheck(); else check->SetUncheck();
    }
}
void COptionDlg::OptionSetSlider(int tab,int id,int value)
{
    if(CTScrollBar* scrollbar=(CTScrollBar*)OptionControl(tab,id,CTRL_SCROLLBAR))
        scrollbar->SetValue(value);
}
bool COptionDlg::RmlModelValid()
{
    const int controls[][3]={
        {IID_TABVIDEO,IID_COMBO_RESOLUTION,CTRL_COMBOBOX},
        {IID_TABVIDEO,IID_COMBO_FREQUENCY,CTRL_COMBOBOX},
        {IID_TABVIDEO,IID_RADIOBOX_FULLSCREEN,CTRL_RADIOBOX},
        {IID_TABVIDEO,IID_LIST_ZNZIN,CTRL_LISTBOX},
        {IID_TABVIDEO,IID_SCROLLBAR_PERFORMANCE,CTRL_SCROLLBAR},
        {IID_TABVIDEO,IID_CHECKBOX_BACKGROUND_RENDERING,CTRL_CHECKBOX},
        {IID_TABAUDIO,IID_LIST_BGM,CTRL_LISTBOX},
        {IID_TABAUDIO,IID_LIST_EFFECTSOUND,CTRL_LISTBOX},
        {IID_TABAUDIO,IID_SCROLLBAR_BGM,CTRL_SCROLLBAR},
        {IID_TABAUDIO,IID_SCROLLBAR_EFFECTSOUND,CTRL_SCROLLBAR},
        {IID_TABPLAY,IID_RADIOBOX_CONTROL,CTRL_RADIOBOX},
        {IID_TABPLAY,IID_CHECKBOX_SHOWPCNAME,CTRL_CHECKBOX},
        {IID_TABPLAY,IID_CHECKBOX_SHOWNPCNAME,CTRL_CHECKBOX},
        {IID_TABCOMMUNITY,IID_RADIOBOX_WHISPER,CTRL_RADIOBOX},
        {IID_TABCOMMUNITY,IID_RADIOBOX_ADDFRIEND,CTRL_RADIOBOX},
        {IID_TABCOMMUNITY,IID_RADIOBOX_EXCHANGE,CTRL_RADIOBOX},
        {IID_TABCOMMUNITY,IID_RADIOBOX_PARTY,CTRL_RADIOBOX},
        {IID_TABCOMMUNITY,IID_RADIOBOX_MESSANGER,CTRL_RADIOBOX},
        {IID_TABKEYBOARD,IID_RADIOBOX_KEYBOARD,CTRL_RADIOBOX}
    };
    for(const auto& ctrl:controls)
        if(!OptionControl(ctrl[0],ctrl[1],ctrl[2])) return false;
    return !m_SupportedScreens.empty()&&RmlDropCount(11)>0;
}
void COptionDlg::RmlMove(int x,int y)
{
    using namespace LunaRmlOptions;
    const POINT offset=GetOffset();
    POINT parent={Clamp(x,0,::getScreenWidth()-Width)-offset.x,
        Clamp(y,0,::getScreenHeight()-Height)-offset.y};
    CTDialog::MoveWindow(parent);
}
bool COptionDlg::RmlApply()
{
    using namespace LunaRmlOptions;
    if(!m_rmlActive)
    {
        if(!RmlModelValid()) return false;
        m_oldWidth=GetWidth();m_oldHeight=GetHeight();
        SetWidth(Width);SetHeight(Height);
        m_rmlActive=true;
        m_rmlHover=m_rmlPressed=None;
        m_rmlDrop=0;
    }
    const POINT pos=GetPosition();
    if(pos.x<0||pos.y<0||pos.x+Width>::getScreenWidth()||pos.y+Height>::getScreenHeight())
        RmlMove(pos.x,pos.y);
    return true;
}
void COptionDlg::RmlRestore()
{
    if(!m_rmlActive) return;
    SetWidth(m_oldWidth);SetHeight(m_oldHeight);
    m_rmlActive=false;m_rmlDrop=0;m_rmlHover=m_rmlPressed=0;
    const POINT pos=GetPosition(), offset=GetOffset();
    POINT parent={pos.x-offset.x,pos.y-offset.y};CTDialog::MoveWindow(parent);
}
void COptionDlg::Hide()
{
    if(m_rmlActive) DoCancel();
    RmlRestore();
    CTDialog::Hide();
}

int COptionDlg::RmlDropCount(int action)
{
    if(action==10) return (int)m_SupportedScreens.size();
    if(action==11)
    {
        const int index=OptionCombo(IID_COMBO_RESOLUTION);
        if(index>=0&&index<(int)m_SupportedScreens.size())
            return (int)m_SupportedScreens[index].m_Frequencys.size();
    }
    return 0;
}
int COptionDlg::RmlDropSelected(int action)
{
    if(action==10) return OptionCombo(IID_COMBO_RESOLUTION);
    if(action==11) return OptionCombo(IID_COMBO_FREQUENCY);
    return -1;
}
std::string COptionDlg::RmlDropLabel(int action,int index)
{
    if(index<0||index>=RmlDropCount(action)) return "Unavailable";
    if(action==10)
    {
        const SupportedScreen& s=m_SupportedScreens[index];
        return std::to_string(s.m_iWidth)+" x "+std::to_string(s.m_iHeight)+" ("+std::to_string(s.m_iDepth)+" bit)";
    }
    if(action==11)
        return std::to_string(m_SupportedScreens[OptionCombo(IID_COMBO_RESOLUTION)].m_Frequencys[index])+" Hz";
    return "";
}
void COptionDlg::RmlSelect(int action,int index)
{
    if(index<0||index>=RmlDropCount(action)) return;
    const int comboID=action==10?IID_COMBO_RESOLUTION:IID_COMBO_FREQUENCY;
    CTComboBox* combo=(CTComboBox*)OptionControl(IID_TABVIDEO,comboID,CTRL_COMBOBOX);
    if(!combo) return;
    if(action==10)
    {
        // Preserve the draft refresh rate whenever it is available for the
        // new resolution. Otherwise the native code selects a valid default.
        int wanted=-1, oldRes=OptionCombo(IID_COMBO_RESOLUTION);
        int oldFreq=OptionCombo(IID_COMBO_FREQUENCY);
        if(oldRes>=0&&oldRes<(int)m_SupportedScreens.size()&&oldFreq>=0&&
            oldFreq<(int)m_SupportedScreens[oldRes].m_Frequencys.size())
            wanted=m_SupportedScreens[oldRes].m_Frequencys[oldFreq];
        combo->SetSelectedItem(index);
        OnLButtonDown(IID_COMBO_RESOLUTION);
        const std::vector<int>& frequencies=m_SupportedScreens[index].m_Frequencys;
        for(int i=0;i<(int)frequencies.size();++i)
            if(frequencies[i]==wanted)
            {
                if(CTComboBox* freq=(CTComboBox*)OptionControl(IID_TABVIDEO,IID_COMBO_FREQUENCY,CTRL_COMBOBOX))
                    freq->SetSelectedItem(i);
                break;
            }
    }
    else combo->SetSelectedItem(index);
}

int COptionDlg::RmlCommunityRadio(int index)
{
    static const int ids[]={IID_RADIOBOX_WHISPER,IID_RADIOBOX_ADDFRIEND,IID_RADIOBOX_EXCHANGE,
        IID_RADIOBOX_PARTY,IID_RADIOBOX_MESSANGER};
    return ids[index];
}
int COptionDlg::RmlCommunityButton(int index,bool accept)
{
    static const int on[]={IID_RADIOBTN_WHISPER_ON,IID_RADIOBTN_ADDFRIEND_ON,IID_RADIOBTN_EXCHANGE_ON,
        IID_RADIOBTN_PARTY_ON,IID_RADIOBTN_MESSANGER_ON};
    static const int off[]={IID_RADIOBTN_WHISPER_OFF,IID_RADIOBTN_ADDFRIEND_OFF,IID_RADIOBTN_EXCHANGE_OFF,
        IID_RADIOBTN_PARTY_OFF,IID_RADIOBTN_MESSANGER_OFF};
    return accept?on[index]:off[index];
}
bool COptionDlg::RmlSelected(int a)
{
    if(a>=100&&a<=105) return m_rmlPage==a-100;
    if(a>=200&&a<206) return m_rmlDrop&&RmlDropSelected(m_rmlDrop)==m_rmlDropOffset+a-200;
    if(a>=40&&a<=49)
    {
        const int i=(a-40)/2;
        return OptionRadio(IID_TABCOMMUNITY,RmlCommunityRadio(i))==RmlCommunityButton(i,(a%2)==0);
    }
    switch(a)
    {
    case 12:case 13:
        return OptionRadio(IID_TABVIDEO,IID_RADIOBOX_FULLSCREEN)==(a==12?IID_RADIOBUTTON_WINDOWMODE:IID_RADIOBUTTON_FULLSCREEN);
    case 15:case 16: return OptionCheck(IID_TABVIDEO,IID_CHECKBOX_BACKGROUND_RENDERING)==(a==16);
    case 30:case 31:
        return OptionRadio(IID_TABPLAY,IID_RADIOBOX_CONTROL)==(a==30?IID_RADIOBUTTON_DEFAULTCONTROL:IID_RADIOBUTTON_SEVENHEARTSCONTROL);
    case 32:case 33: return OptionCheck(IID_TABPLAY,IID_CHECKBOX_SHOWPCNAME)==(a==33);
    case 34:case 35: return OptionCheck(IID_TABPLAY,IID_CHECKBOX_SHOWNPCNAME)==(a==35);
    case 50:case 51:
        return OptionRadio(IID_TABKEYBOARD,IID_RADIOBOX_KEYBOARD)==(a==50?IID_RADIOBTN_ENTERCHATTING:IID_RADIOBTN_NORMALCHATTING);
    }
    return false;
}
void COptionDlg::RmlSlider(int a,int x)
{
    using namespace LunaRmlOptions;
    if(a==20) OptionSetSlider(IID_TABVIDEO,IID_SCROLLBAR_PERFORMANCE,SliderValue(x,MAX_PERFORMANCE_COUNT-1));
    else if(a==21)
    {
        OptionSetSlider(IID_TABAUDIO,IID_SCROLLBAR_BGM,SliderValue(x,MAX_BGM_VOLUME-1));
        const int value=Clamp(OptionList(IID_TABAUDIO,IID_LIST_BGM),0,MAX_BGM_VOLUME-1);
        CMusicMgr::GetSingleton().SetVolume(g_ListBgmVolume[value]);
    }
    else if(a==22)
    {
        OptionSetSlider(IID_TABAUDIO,IID_SCROLLBAR_EFFECTSOUND,SliderValue(x,MAX_EFFECT_VOLUME-1));
        const int value=Clamp(OptionList(IID_TABAUDIO,IID_LIST_EFFECTSOUND),0,MAX_EFFECT_VOLUME-1);
        g_pSoundLIST->SetVolume(g_ListEffectVolume[value]);
    }
}
void COptionDlg::RmlAction(int a)
{
    using namespace LunaRmlOptions;
    if(a>=100&&a<=105) {m_rmlPage=a-100;return;}
    if(m_rmlDrop)
    {
        if(a==210||a==211)
        {
            m_rmlDropOffset=Clamp(m_rmlDropOffset+(a==210?-1:1),0,LastOffset(RmlDropCount(m_rmlDrop)));
            return;
        }
        if(a>=200&&a<206) RmlSelect(m_rmlDrop,m_rmlDropOffset+a-200);
        m_rmlDrop=0;return;
    }
    if(a==10||a==11)
    {
        if(RmlDropCount(a)>0)
        {
            m_rmlDrop=a;m_rmlDropOffset=Clamp(RmlDropSelected(a),0,LastOffset(RmlDropCount(a)));
            m_rmlWheel=0;
        }
        return;
    }
    if(a>=40&&a<=49)
    {
        const int i=(a-40)/2;
        OptionSetRadio(IID_TABCOMMUNITY,RmlCommunityRadio(i),RmlCommunityButton(i,(a%2)==0));
        return;
    }
    switch(a)
    {
    case 1:case 3: Hide();break;
    case 2:
        // The original Reset button reset HUD positions, not factory settings.
        g_itMGR.InitInterfacePos();break;
    case 4:
        // Restore the native rectangle before any display/device reset.
        // Do not change hidden anti-aliasing or other unrelated settings.
        RmlRestore();m_rmlApplying=true;
        ChangeOption();SaveCurrentOption();
        m_rmlApplying=false;CTDialog::Hide();break;
    case 12:case 13: OptionSetRadio(IID_TABVIDEO,IID_RADIOBOX_FULLSCREEN,a==12?IID_RADIOBUTTON_WINDOWMODE:IID_RADIOBUTTON_FULLSCREEN);break;
    case 15:case 16: OptionSetCheck(IID_TABVIDEO,IID_CHECKBOX_BACKGROUND_RENDERING,a==16);break;
    case 30:case 31: OptionSetRadio(IID_TABPLAY,IID_RADIOBOX_CONTROL,a==30?IID_RADIOBUTTON_DEFAULTCONTROL:IID_RADIOBUTTON_SEVENHEARTSCONTROL);break;
    case 32:case 33: OptionSetCheck(IID_TABPLAY,IID_CHECKBOX_SHOWPCNAME,a==33);break;
    case 34:case 35: OptionSetCheck(IID_TABPLAY,IID_CHECKBOX_SHOWNPCNAME,a==35);break;
    case 50:case 51: OptionSetRadio(IID_TABKEYBOARD,IID_RADIOBOX_KEYBOARD,a==50?IID_RADIOBTN_ENTERCHATTING:IID_RADIOBTN_NORMALCHATTING);break;
    }
}
bool COptionDlg::RmlDraw()
{
    using namespace LunaRmlOptions;
    const int sw=::getScreenWidth(),sh=::getScreenHeight();
    View v;
    if(!LunaRmlOptions::Ensure(sw,sh,v)||!RmlApply()) {RmlRestore();return false;}
    const POINT pos=GetPosition();
    Px(v.Get("panel"),"left",pos.x);Px(v.Get("panel"),"top",pos.y);
    for(int i=0;i<6;++i) LunaRmlOptions::Show(v.Get(Id("page_",i)),m_rmlPage==i);
    for(int action:{10,11})
    {
        const char* id=action==10?"resolution":"frequency";
        Text(v.Get(id),RmlDropLabel(action,RmlDropSelected(action))+"  v");
    }
    const char* quality[]={"Very low","Low","Balanced","High","Very high"};
    const int q=Clamp(OptionList(IID_TABVIDEO,IID_LIST_ZNZIN),0,MAX_PERFORMANCE_COUNT-1);
    Slider(v,"quality",q,MAX_PERFORMANCE_COUNT-1,quality[q]);
    const int music=Clamp(OptionList(IID_TABAUDIO,IID_LIST_BGM),0,MAX_BGM_VOLUME-1);
    const int effects=Clamp(OptionList(IID_TABAUDIO,IID_LIST_EFFECTSOUND),0,MAX_EFFECT_VOLUME-1);
    Slider(v,"music",music,MAX_BGM_VOLUME-1,music?std::to_string(music)+" / "+std::to_string(MAX_BGM_VOLUME-1):"Mute");
    Slider(v,"effects",effects,MAX_EFFECT_VOLUME-1,effects?std::to_string(effects)+" / "+std::to_string(MAX_EFFECT_VOLUME-1):"Mute");
    const int total=RmlDropCount(m_rmlDrop);
    if(m_rmlDrop) m_rmlDropOffset=Clamp(m_rmlDropOffset,0,LastOffset(total));
    LunaRmlOptions::Show(v.Get("dropdown"),m_rmlDrop!=0);
    if(m_rmlDrop)
    {
        Text(v.Get("drop_title"),m_rmlDrop==10?"Resolution":"Refresh rate");
        for(int row=0;row<DropRows;++row)
        {
            auto* e=v.Get(Id("drop_",row));
            const int index=m_rmlDropOffset+row;
            LunaRmlOptions::Show(e,index<total);
            if(index<total) Text(e,RmlDropLabel(m_rmlDrop,index));
        }
        const int last=Clamp(m_rmlDropOffset+DropRows,0,total);
        Text(v.Get("drop_count"),std::to_string(total?m_rmlDropOffset+1:0)+" - "+std::to_string(last)+" / "+std::to_string(total));
    }
    int count=0;const Control* controls=Controls(count);
    for(int i=0;i<count;++i)
    {
        const Control& c=controls[i];
        if(!c.id) continue;
        const bool enabled=c.action==210?m_rmlDropOffset>0:c.action==211?m_rmlDropOffset<LastOffset(total):
            (c.action==10||c.action==11)?RmlDropCount(c.action)>0:true;
        Style(v.Get(c.id),c.action,m_rmlHover,m_rmlPressed,RmlSelected(c.action),enabled);
    }
    if(!::flushSprite()||!LunaRmlDx9::RenderContext(v.context,sw,sh))
    {
        RmlRestore();return false;
    }
    return true;
}
unsigned COptionDlg::RmlProcess(UINT msg,WPARAM wp,LPARAM lp)
{
    using namespace LunaRmlOptions;
    if(msg==WM_KEYDOWN&&wp==VK_ESCAPE&&m_rmlDrop)
    {m_rmlDrop=0;m_rmlPressed=None;return msg;}
    switch(msg)
    {
    case WM_MOUSEMOVE:case WM_LBUTTONDOWN:case WM_LBUTTONUP:case WM_LBUTTONDBLCLK:
    case WM_RBUTTONDOWN:case WM_RBUTTONUP:case WM_RBUTTONDBLCLK:
    case WM_MBUTTONDOWN:case WM_MBUTTONUP:case WM_MBUTTONDBLCLK:case WM_MOUSEWHEEL:break;
    default:return 0;
    }
    POINT mouse={static_cast<short>(LOWORD(lp)),static_cast<short>(HIWORD(lp))};
    if(msg==WM_MOUSEWHEEL&&(!g_pCApp||!ScreenToClient(g_pCApp->GetHWND(),&mouse))) return 0;
    const POINT pos=GetPosition();const int x=mouse.x-pos.x,y=mouse.y-pos.y;
    const bool inside=IsInside(mouse.x,mouse.y);
    const bool captured=m_rmlPressed==Drag||(m_rmlPressed>=20&&m_rmlPressed<=22);
    if(!inside&&!captured)
    {
        if(msg==WM_LBUTTONUP) m_rmlPressed=None;
        if(msg==WM_LBUTTONDOWN&&m_rmlDrop) {m_rmlDrop=0;return msg;}
        return 0;
    }
    const int hit=inside?Hit(m_rmlPage,m_rmlDrop,RmlDropCount(m_rmlDrop)-m_rmlDropOffset,x,y):None;
    m_rmlHover=hit;
    if(msg==WM_MOUSEWHEEL&&inside&&m_rmlDrop)
    {
        m_rmlWheel+=static_cast<short>(HIWORD(wp));
        const int steps=m_rmlWheel/WHEEL_DELTA;m_rmlWheel%=WHEEL_DELTA;
        m_rmlDropOffset=Clamp(m_rmlDropOffset-steps,0,LastOffset(RmlDropCount(m_rmlDrop)));
    }
    else if(msg==WM_LBUTTONDOWN&&inside)
    {
        m_rmlPressed=hit;
        if(hit==Drag) m_rmlDrag={x,y};
        else if(hit>=20&&hit<=22) RmlSlider(hit,x);
    }
    else if(msg==WM_MOUSEMOVE&&captured)
    {
        if(m_rmlPressed==Drag) RmlMove(mouse.x-m_rmlDrag.x,mouse.y-m_rmlDrag.y);
        else RmlSlider(m_rmlPressed,x);
    }
    else if(msg==WM_LBUTTONUP)
    {
        const int pressed=m_rmlPressed;m_rmlPressed=None;
        if(pressed>=20&&pressed<=22) RmlSlider(pressed,x);
        else if(pressed&&hit==pressed&&pressed!=Drag) RmlAction(pressed);
    }
    return msg;
}
void COptionDlg::RmlUpdate(POINT mouse)
{
    using namespace LunaRmlOptions;
    const bool active=g_pCApp&&g_pCApp->IsActive();
    if(!active||!(GetAsyncKeyState(VK_LBUTTON)&0x8000)) m_rmlPressed=None;
    if(active&&m_rmlPressed==Drag) RmlMove(mouse.x-m_rmlDrag.x,mouse.y-m_rmlDrag.y);
    const POINT pos=GetPosition();
    if(active&&m_rmlPressed>=20&&m_rmlPressed<=22) RmlSlider(m_rmlPressed,mouse.x-pos.x);
    const CTDialog* top=CTDialog::GetProcessMouseOverDialog();
    m_rmlHover=None;
    if(active&&IsInside(mouse.x,mouse.y)&&(!top||top==this))
    {
        CTDialog::SetProcessMouseOverDialog(this);CWinCtrl::SetProcessMouseOver(true);
        m_rmlHover=Hit(m_rmlPage,m_rmlDrop,RmlDropCount(m_rmlDrop)-m_rmlDropOffset,mouse.x-pos.x,mouse.y-pos.y);
    }
    if(CTCommand* command=GetTCommand())
    {
        if(command->Exec(this)) delete command;
        else if(command->IsWaitExecSucceed()) Push_Front_Cmd(command);
        else Push_Back_Cmd(command);
    }
}
