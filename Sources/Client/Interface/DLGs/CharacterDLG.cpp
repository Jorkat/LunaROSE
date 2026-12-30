#include "StdAfx.h"
#include "CharacterDLG.h"
#include "../it_mgr.h"
#include "../CTDrawImpl.h"
#include "../CToolTipMgr.h"
#include "../CDragItem.h"
#include "../IO_ImageRes.h"
#include "../TypeResource.h"

#include "../icon/ciconitem.h"

#include "../../System/CGame.h"
#include "../../OBJECT.h"
#include "../../Network/CNetWork.h"
#include "../../gamecommon/item.h"
#include "../../GameData/Event/CTEventItem.h"
#include "../../GameData/CClan.h"
#include "../../../TGameCtrl/TComboBox.h"

#include "TabbedPane.h"
#include "TGuage.h"
#include "JContainer.h"
#include "ResourceMgr.h"
#include "TCommand.h"
#include "../../CApplication.h"
#include "../RmlUi/LunaRmlCharacter.h"
#include <algorithm>

const int MAX_BASIC_STAT = 300;

CCharacterDLG::CCharacterDLG( int iType )
{
	m_iGuageBlueGID = 0;
	m_iGuageYellowGID = 0;
	m_iGuageRedGID = 0;

	m_iTab = BASIC_INFO;
	SetDialogType( iType );
}

CCharacterDLG::~CCharacterDLG()
{
}

void CCharacterDLG::Draw()
{
	if(!IsVision() || !g_pAVATAR) return ;

	if (DrawRml()) return;
	CTDialog::Draw();

	switch( m_iTab )
	{
	case BASIC_INFO:
		DrawBasicInfo();
		{
			CWinCtrl* pCtrl = Find(IID_TABBEDPANE);

			if (pCtrl &&
				pCtrl->GetControlType() == CTRL_TABBEDPANE)
			{
				CTabbedPane* pPane =
					(CTabbedPane*)pCtrl;

				CJContainer* pContainer =
					pPane->GetTabContainer(IID_TABBASIC);

				if (pContainer)
				{
					pCtrl =
						pContainer->Find(
							IID_COMBO_PLAYER_TITLE
						);

					if (pCtrl &&
						pCtrl->GetControlType() ==
						CTRL_COMBOBOX)
					{
						pCtrl->Draw();
					}
				}
			}
		}
		break;
	case ABILITY_INFO:
		DrawAbilityInfo();
		break;
	case UNION_INFO:
		DrawUnionInfo();
		break;
	default:
		break;
	}
}




unsigned int CCharacterDLG::Process(
	UINT uiMsg,
	WPARAM wParam,
	LPARAM lParam)
{
	if (g_pAVATAR == NULL)
		return 0;

	if (!IsVision())
		return 0;

	if (m_rmlActive)
    {
        if (LunaRmlDx9::IsReady() &&
            LunaRmlCharacter::Fits(::getScreenWidth(), ::getScreenHeight()))
            return ProcessRml(uiMsg, wParam, lParam);
        RestoreRmlLayout();
    }

    unsigned iProcID =
		CTDialog::Process(uiMsg, wParam, lParam);

	if (uiMsg == WM_LBUTTONUP)
	{
		CheckPlayerTitleComboSelection();
	}

	if (iProcID)
	{
		switch (uiMsg)
		{
		case WM_LBUTTONDOWN:
			On_LButtonDN(iProcID, wParam, lParam);
			break;

		case WM_LBUTTONUP:
			On_LButtonUP(iProcID, wParam, lParam);
			break;

		default:
			break;
		}

		return uiMsg;
	}

	return 0;
}


bool CCharacterDLG::On_LButtonUP( unsigned iProcID, WPARAM wParam, LPARAM lParam )
{
	switch( iProcID )
	{
	case IID_BTN_DIALOG2ICON:
		g_itMGR.AddDialogIcon( 	GetDialogType() );
		break;
	case IID_BTN_CLOSE:
		Hide();
		break;
	//case CHAR_BUTTON_PAT:
	//	g_itMGR.OpenDialog( DLG_TYPE_PAT );
	//	return true;
	//case CHAR_CLOSE:
	//	Hide();
	//	return true;
	default:
		return true;
	}
	return false;
}

bool CCharacterDLG::On_LButtonDN(
	unsigned iProcID,
	WPARAM wParam,
	LPARAM lParam
)
{
	short nAbility = -1;

	switch (iProcID)
	{
	case IID_TAB_BASICINFO_BTN:
		m_iTab = BASIC_INFO;
		break;

	case IID_TAB_ABILITY_BTN:
		m_iTab = ABILITY_INFO;
		break;

	case IID_TAB_UNION_BTN:
		m_iTab = UNION_INFO;
		break;

	case IID_BTN_UP_STR:
		nAbility = BA_STR;
		break;

	case IID_BTN_UP_DEX:
		nAbility = BA_DEX;
		break;

	case IID_BTN_UP_INT:
		nAbility = BA_INT;
		break;

	case IID_BTN_UP_CON:
		nAbility = BA_CON;
		break;

	case IID_BTN_UP_CHARM:
		nAbility = BA_CHARM;
		break;

	case IID_BTN_UP_SENSE:
		nAbility = BA_SENSE;
		break;

	default:
		break;
	}

	// Alleen verdergaan wanneer er echt op een statknop geklikt werd.
	if (nAbility >= 0)
	{
		int iCurrentStat = 0;

		switch (nAbility)
		{
		case BA_STR:
			iCurrentStat = g_pAVATAR->Get_STR();
			break;

		case BA_DEX:
			iCurrentStat = g_pAVATAR->Get_DEX();
			break;

		case BA_INT:
			iCurrentStat = g_pAVATAR->Get_INT();
			break;

		case BA_CON:
			iCurrentStat = g_pAVATAR->Get_CON();
			break;

		case BA_CHARM:
			iCurrentStat = g_pAVATAR->Get_CHARM();
			break;

		case BA_SENSE:
			iCurrentStat = g_pAVATAR->Get_SENSE();
			break;
		}

		if (iCurrentStat >= MAX_BASIC_STAT)
			return false;

		const int iIncreaseCount =
			(wParam & MK_SHIFT) ? 10 : 1;

		const short nNeedPoint =
			g_pAVATAR->Get_NeedPoint2AbilityUP(nAbility);

		if (g_pAVATAR->Get_BonusPOINT() >= nNeedPoint)
		{
			for (int i = 0; i < iIncreaseCount; ++i)
			{
				g_pNet->Send_cli_USE_BPOINT_REQ(nAbility);
			}
		}
	}

	return false;
}



void CCharacterDLG::Update( POINT ptMouse )
{
	if( !IsVision() || !g_pAVATAR ) return;

    if (m_rmlActive)
    {
        if (LunaRmlDx9::IsReady() &&
            LunaRmlCharacter::Fits(::getScreenWidth(), ::getScreenHeight()))
        {
            UpdateRml(ptMouse);
            return;
        }
        RestoreRmlLayout();
    }

	CTDialog::Update( ptMouse );

	if (g_pAVATAR)
	{
		CWinCtrl* pCtrl = Find(IID_TABBEDPANE);

		if (pCtrl &&
			pCtrl->GetControlType() == CTRL_TABBEDPANE)
		{
			CTabbedPane* pPane =
				(CTabbedPane*)pCtrl;

			// Let op: IID_TABABLITY is de containerindex 0.
			CJContainer* pContainer =
				pPane->GetTabContainer(IID_TABABLITY);

			if (pContainer)
			{
				struct StatButtonInfo
				{
					int iButtonID;
					int iBasicStat;
				};

				const StatButtonInfo StatButtons[] =
				{
					{ IID_BTN_UP_STR,   g_pAVATAR->Get_STR()   },
					{ IID_BTN_UP_DEX,   g_pAVATAR->Get_DEX()   },
					{ IID_BTN_UP_INT,   g_pAVATAR->Get_INT()   },
					{ IID_BTN_UP_CON,   g_pAVATAR->Get_CON()   },
					{ IID_BTN_UP_CHARM, g_pAVATAR->Get_CHARM() },
					{ IID_BTN_UP_SENSE, g_pAVATAR->Get_SENSE() }
				};

				const int iButtonCount =
					sizeof(StatButtons) / sizeof(StatButtons[0]);

				for (int i = 0; i < iButtonCount; ++i)
				{
					CWinCtrl* pButton =
						pContainer->Find(
							StatButtons[i].iButtonID
						);

					if (!pButton)
						continue;

					const bool bReachedMaximum =
						StatButtons[i].iBasicStat >= MAX_BASIC_STAT;

					if (bReachedMaximum)
					{
						pButton->Hide();
						pButton->SetEnable(false);
					}
					else
					{
						pButton->Show();
						pButton->SetEnable(true);
					}
				}
			}
		}
	}
	
	//std::map<int, CSlot>::iterator iterSlots;
	//for( iterSlots = m_Slots.begin(); iterSlots != m_Slots.end(); ++iterSlots )
	//	iterSlots->second.Update( ptMouse );


	/// 보너스 포인트에 따른 컨터롤 활성화..
	/*if( g_pAVATAR )
	{
		int iNeedPoint = 0;
		CWinCtrl* pCtrl = NULL;

		iNeedPoint = g_pAVATAR->Get_NeedPoint2AbilityUP( BA_STR );
		pCtrl = Find( CHAR_BUTTON_UP_STR );
		if( ( g_pAVATAR->Get_BonusPOINT() - iNeedPoint ) >= 0 )
			pCtrl->SetEnable( true );
		else
			pCtrl->SetEnable( false );


		iNeedPoint = g_pAVATAR->Get_NeedPoint2AbilityUP( BA_DEX );
		pCtrl = Find( CHAR_BUTTON_UP_DEX );
		if( ( g_pAVATAR->Get_BonusPOINT() - iNeedPoint ) >= 0 )
			pCtrl->SetEnable( true );
		else
			pCtrl->SetEnable( false );

		iNeedPoint = g_pAVATAR->Get_NeedPoint2AbilityUP( BA_INT );
		pCtrl = Find( CHAR_BUTTON_UP_INT );
		if( ( g_pAVATAR->Get_BonusPOINT() - iNeedPoint ) >= 0 )
			pCtrl->SetEnable( true );
		else
			pCtrl->SetEnable( false );


		iNeedPoint = g_pAVATAR->Get_NeedPoint2AbilityUP( BA_CON );
		pCtrl = Find( CHAR_BUTTON_UP_CON );
		if( ( g_pAVATAR->Get_BonusPOINT() - iNeedPoint ) >= 0 )
			pCtrl->SetEnable( true );
		else
			pCtrl->SetEnable( false );


		iNeedPoint = g_pAVATAR->Get_NeedPoint2AbilityUP( BA_CHARM );
		pCtrl = Find( CHAR_BUTTON_UP_CHM );
		if( ( g_pAVATAR->Get_BonusPOINT() - iNeedPoint ) >= 0 )
			pCtrl->SetEnable( true );
		else
			pCtrl->SetEnable( false );

		iNeedPoint = g_pAVATAR->Get_NeedPoint2AbilityUP( BA_SENSE );
		pCtrl = Find( CHAR_BUTTON_UP_SEN );
		if( ( g_pAVATAR->Get_BonusPOINT() - iNeedPoint ) >= 0 )
			pCtrl->SetEnable( true );
		else
			pCtrl->SetEnable( false );

	}*/
	
	switch( m_iTab )
	{
	case BASIC_INFO:
		{
			CWinCtrl* pCtrl = Find( IID_TABBEDPANE );
			if( pCtrl && pCtrl->GetControlType() == CTRL_TABBEDPANE )
			{
				CTabbedPane* pPane = (CTabbedPane*)pCtrl;

				CJContainer* pContainer = pPane->GetTabContainer( IID_TABBASIC );
				assert( pContainer );
				if( pContainer )
				{
					pCtrl = pContainer->Find( IID_GUAGE_STAMINA );
					if( pCtrl && pCtrl->GetControlType() == CTRL_GUAGE )
					{
						CTGuage* pGuage = (CTGuage*)pCtrl;
						int iValue = g_pAVATAR->GetCur_STAMINA() * 100 / g_pAVATAR->GetCur_MaxSTAMINA();


						///if( iValue != pGuage->GetValue() )
						{
							pGuage->SetValue( iValue );
							pGuage->SetText( CStr::Printf("%d / %d", g_pAVATAR->GetCur_STAMINA(), g_pAVATAR->GetCur_MaxSTAMINA () ) );
							if( g_pAVATAR->GetCur_STAMINA() >= g_pAVATAR->GetCur_MaxSTAMINA () )
								pGuage->SetGuageImageID( m_iGuageBlueGID );
							else
								pGuage->SetGuageImageID( m_iGuageYellowGID );
						}
					}
				}
			}
			break;
		}
	case ABILITY_INFO:
		{
			///이하 툴팁 표시
			CTDialog* pDlg = CTDialog::GetProcessMouseOverDialog();
			if( pDlg && pDlg != this )
					return ;

			CWinCtrl* pCtrl = CWinCtrl::GetProcessMouseOverCtrl();
			if( pCtrl )
			{
				switch( pCtrl->GetControlID() )
				{
				case IID_BTN_UP_STR:
					CToolTipMgr::GetInstance().RegToolTip( ptMouse.x, ptMouse.y, 
						CStr::Printf("%s %d",STR_REQUIRE_POINT, g_pAVATAR->Get_NeedPoint2AbilityUP( BA_STR ) ));
					break;
				case IID_BTN_UP_DEX:
					CToolTipMgr::GetInstance().RegToolTip( ptMouse.x, ptMouse.y, 
						CStr::Printf("%s %d",STR_REQUIRE_POINT,g_pAVATAR->Get_NeedPoint2AbilityUP( BA_DEX ) ));
					break;
				case IID_BTN_UP_INT:
					CToolTipMgr::GetInstance().RegToolTip( ptMouse.x, ptMouse.y, 
						CStr::Printf("%s %d",STR_REQUIRE_POINT,g_pAVATAR->Get_NeedPoint2AbilityUP( BA_INT ) ));
					break;
				case IID_BTN_UP_CON:
					CToolTipMgr::GetInstance().RegToolTip( ptMouse.x, ptMouse.y, 
						CStr::Printf("%s %d",STR_REQUIRE_POINT,g_pAVATAR->Get_NeedPoint2AbilityUP( BA_CON ) ));
					break;
				case IID_BTN_UP_CHARM:
					CToolTipMgr::GetInstance().RegToolTip( ptMouse.x, ptMouse.y, 
						CStr::Printf("%s %d",STR_REQUIRE_POINT,g_pAVATAR->Get_NeedPoint2AbilityUP( BA_CHARM ) ));
					break;
				case IID_BTN_UP_SENSE:
					CToolTipMgr::GetInstance().RegToolTip( ptMouse.x, ptMouse.y, 
						CStr::Printf("%s %d",STR_REQUIRE_POINT, g_pAVATAR->Get_NeedPoint2AbilityUP( BA_SENSE ) ));
					break;
				default:
					break;
				}
			}
			break;
		}
	default:
		break;
	}
}

bool CCharacterDLG::IsVision()
{
	if( g_pAVATAR == NULL )
		return CTDialog::IsVision();
	else
		return( CTDialog::IsVision() && g_pAVATAR->Get_HP() > 0 );

	return false;
}

void CCharacterDLG::DrawBasicInfo()
{
	D3DXMATRIX mat;	
	D3DXMatrixTranslation( &mat, (float)m_sPosition.x, (float)m_sPosition.y,0.0f);
	::setTransformSprite( mat );

	///이름
	::drawFont( g_GameDATA.m_hFONT[ FONT_NORMAL_BOLD ], true, 59,67, D3DCOLOR_XRGB( 0, 255, 42 ),  g_pAVATAR->Get_NAME() );		
	///클래스(직업)
	::drawFont( g_GameDATA.m_hFONT[ FONT_NORMAL ], true, 59,88, D3DCOLOR_XRGB( 0, 210, 255), CStringManager::GetSingleton().GetJobName( g_pAVATAR->Get_JOB() ) );		

	if( CClan::GetInstance().GetName() )
		::drawFont( g_GameDATA.m_hFONT[ FONT_NORMAL ], true, 59,109, g_dwWHITE, CClan::GetInstance().GetName() );

	//레벨	
	::drawFontf( g_GameDATA.m_hFONT[ FONT_NORMAL_BOLD ], true, 59,172, D3DCOLOR_XRGB( 255, 255, 0 ), "%d", g_pAVATAR->Get_LEVEL());		
	//경험치	
	::drawFontf( g_GameDATA.m_hFONT[ FONT_NORMAL ], true, 59,193, D3DCOLOR_XRGB( 0, 210, 255), "%d / %d", g_pAVATAR->Get_EXP(), g_pAVATAR->Get_NeedEXP(g_pAVATAR->Get_LEVEL()) );

	///214 - 스테미나 게이지
	//::drawFontf( g_GameDATA.m_hFONT[ FONT_NORMAL ], true, 59,214, D3DCOLOR_XRGB( 0, 210, 255), "%d / %d", g_pAVATAR->GetCur_STAMINA(),c_iMaxStamina );
}

void CCharacterDLG::DrawAbilityInfo()
{
	D3DXMATRIX mat;	
	D3DXMatrixTranslation( &mat, (float)m_sPosition.x, (float)m_sPosition.y,0.0f);
	::setTransformSprite( mat );

	///힘
	::drawFontf( g_GameDATA.m_hFONT[ FONT_NORMAL_BOLD ], true, 58, 67, D3DCOLOR_XRGB( 0, 255, 42), "%d",g_pAVATAR->Get_STR());		
	///민첩
	::drawFontf( g_GameDATA.m_hFONT[ FONT_NORMAL_BOLD ], true, 58, 88, D3DCOLOR_XRGB( 0, 255, 42), "%d",g_pAVATAR->Get_DEX());		
	///지력
	::drawFontf( g_GameDATA.m_hFONT[ FONT_NORMAL_BOLD ], true, 58,109, D3DCOLOR_XRGB( 0, 255, 42), "%d",g_pAVATAR->Get_INT());		
	///집중
	::drawFontf( g_GameDATA.m_hFONT[ FONT_NORMAL_BOLD ], true, 58,130, D3DCOLOR_XRGB( 0, 255, 42), "%d",g_pAVATAR->Get_CON());
	///매력
	::drawFontf( g_GameDATA.m_hFONT[ FONT_NORMAL_BOLD ], true, 58,151, D3DCOLOR_XRGB( 0, 255, 42), "%d",g_pAVATAR->Get_CHARM());
	///감각
	::drawFontf( g_GameDATA.m_hFONT[ FONT_NORMAL_BOLD ], true, 58,172, D3DCOLOR_XRGB( 0, 255, 42), "%d",g_pAVATAR->Get_SENSE());


	///공격력
	::drawFontf( g_GameDATA.m_hFONT[ FONT_NORMAL_BOLD ], true, 171,  67, g_dwWHITE, "%d",g_pAVATAR->Get_ATK() );				
	///방어력
	::drawFontf( g_GameDATA.m_hFONT[ FONT_NORMAL_BOLD ], true, 171,  88, g_dwWHITE, "%d",g_pAVATAR->Get_DEF() );
	///마법저항
	::drawFontf( g_GameDATA.m_hFONT[ FONT_NORMAL_BOLD ], true, 171, 109, g_dwWHITE, "%d",g_pAVATAR->Get_RES() );
	///명중력
	::drawFontf( g_GameDATA.m_hFONT[ FONT_NORMAL_BOLD ], true, 171, 130, g_dwWHITE, "%d",g_pAVATAR->Get_HIT() );
	///크리티컬
	::drawFontf( g_GameDATA.m_hFONT[ FONT_NORMAL_BOLD ], true, 171, 151, g_dwWHITE, "%d",g_pAVATAR->Get_CRITICAL() );
	///회피력
	::drawFontf( g_GameDATA.m_hFONT[ FONT_NORMAL_BOLD ], true, 171, 172, g_dwWHITE, "%d",g_pAVATAR->Get_AVOID() );
	///공격속도
	::drawFontf( g_GameDATA.m_hFONT[ FONT_NORMAL_BOLD ], true, 171, 193, g_dwWHITE, "%d",g_pAVATAR->GetCur_ATK_SPD() );
	///이동속도
	::drawFontf( g_GameDATA.m_hFONT[ FONT_NORMAL_BOLD ], true, 171, 214, g_dwWHITE, "%.0f",g_pAVATAR->GetCur_MOVE_SPEED() );


	///포인트
	::drawFontf( g_GameDATA.m_hFONT[ FONT_NORMAL_BOLD ], true, 69,211, D3DCOLOR_XRGB( 0, 255, 42),"%d", g_pAVATAR->Get_BonusPOINT());			
}

void CCharacterDLG::DrawUnionInfo()
{
	D3DXMATRIX mat;	
	D3DXMatrixTranslation( &mat, (float)m_sPosition.x, (float)m_sPosition.y,0.0f);
	::setTransformSprite( mat );

	///클랜
	::drawFont( g_GameDATA.m_hFONT[ FONT_NORMAL_BOLD ], true, 90,67, g_dwCOLOR[ UNION_COLOR(g_pAVATAR->Get_UNION()) ],  UNION_NAME(g_pAVATAR->Get_UNION()) );

	int iAbility = AT_UNION_POINT1;
	POINT pt;
	for( int i = 0 ; i < 2; ++i )
	{
		pt.x = 50 + i * 113;
		for( int j = 0 ; j < 5; ++j )
		{
			pt.y = 130 + j * 21;
			::drawFontf( g_GameDATA.m_hFONT[ FONT_NORMAL_BOLD ], true, pt.x, pt.y, g_dwWHITE, "%d",g_pAVATAR->Get_AbilityValue( iAbility ) );		
			++iAbility;
		}
	}
}
bool CCharacterDLG::Create( const char* IDD )
{
	if( CTDialog::Create( IDD ) )
	{
			
		m_iGuageBlueGID		= CResourceMgr::GetInstance()->GetImageNID( IMAGE_RES_UI, "UI21_GUAGE_BLUE" );
		m_iGuageYellowGID	= CResourceMgr::GetInstance()->GetImageNID( IMAGE_RES_UI, "UI21_GUAGE_YELLOW" );
		m_iGuageRedGID		= CResourceMgr::GetInstance()->GetImageNID( IMAGE_RES_UI, "UI21_GUAGE_RED" );
		return true;
	}
	return false;
}

void CCharacterDLG::RefreshPlayerTitleCombo()
{
	CWinCtrl* pCtrl = Find(IID_TABBEDPANE);

	if (!pCtrl || pCtrl->GetControlType() != CTRL_TABBEDPANE)
		return;

	CTabbedPane* pPane = (CTabbedPane*)pCtrl;

	CJContainer* pContainer =
		pPane->GetTabContainer(IID_TABBASIC);

	if (!pContainer)
		return;

	pCtrl = pContainer->Find(IID_COMBO_PLAYER_TITLE);

	if (!pCtrl || pCtrl->GetControlType() != CTRL_COMBOBOX)
		return;

	CTComboBox* pComboBox = (CTComboBox*)pCtrl;

	pComboBox->ClearItem();
	m_PlayerTitleIDs.clear();

	pComboBox->AddItem("None");
	m_PlayerTitleIDs.push_back(0);

	short nSelectedIndex = 0;
	short nCurrentTitleID = 0;

	if (g_pAVATAR)
		nCurrentTitleID = g_pAVATAR->GetPlayerTitleID();

	const std::vector<short>& Titles =
		CGame::GetInstance().GetUnlockedPlayerTitles();

	for (std::vector<short>::const_iterator it = Titles.begin();
		it != Titles.end();
		++it)
	{
		short nTitleID = *it;

		if (nTitleID < 11)
			continue;

		if (nTitleID >= g_TblPLAYER_TITLES.m_nDataCnt)
			continue;

		if (g_TblPLAYER_TITLES.m_nColCnt < 2)
			continue;

		char* pszTitle =
			g_TblPLAYER_TITLES
			.m_ppVALUE[nTitleID][1]
			.GetSTR();

		if (!pszTitle || !pszTitle[0])
			continue;

		pComboBox->AddItem(pszTitle);
		m_PlayerTitleIDs.push_back(nTitleID);

		if (nTitleID == nCurrentTitleID)
		{
			nSelectedIndex =
				(short)(m_PlayerTitleIDs.size() - 1);
		}
	}

	pComboBox->SetSelectedItem(nSelectedIndex);
}

void CCharacterDLG::Hide()
{
    RestoreRmlLayout();
    CTDialog::Hide();
}

void CCharacterDLG::Show()
{
	RefreshPlayerTitleCombo();
	CTDialog::Show();
}

void CCharacterDLG::CheckPlayerTitleComboSelection()
{
	if (!g_pAVATAR)
		return;

	CWinCtrl* pCtrl = Find(IID_TABBEDPANE);

	if (!pCtrl ||
		pCtrl->GetControlType() != CTRL_TABBEDPANE)
	{
		return;
	}

	CTabbedPane* pPane =
		(CTabbedPane*)pCtrl;

	CJContainer* pContainer =
		pPane->GetTabContainer(IID_TABBASIC);

	if (!pContainer)
		return;

	pCtrl =
		pContainer->Find(IID_COMBO_PLAYER_TITLE);

	if (!pCtrl ||
		pCtrl->GetControlType() != CTRL_COMBOBOX)
	{
		return;
	}

	CTComboBox* pComboBox =
		(CTComboBox*)pCtrl;

	short nSelectedIndex =
		pComboBox->GetSelectedItemID();

	if (nSelectedIndex < 0 ||
		nSelectedIndex >=
		(short)m_PlayerTitleIDs.size())
	{
		return;
	}

	short nTitleID =
		m_PlayerTitleIDs[nSelectedIndex];

	if (nTitleID == g_pAVATAR->GetPlayerTitleID())
		return;

	g_pNet->Send_cli_SET_PLAYER_TITLE(nTitleID);
}
int CCharacterDLG::RmlStatValue(int index)
{
    switch (index)
    {
    case 0: return g_pAVATAR->Get_STR();
    case 1: return g_pAVATAR->Get_DEX();
    case 2: return g_pAVATAR->Get_INT();
    case 3: return g_pAVATAR->Get_CON();
    case 4: return g_pAVATAR->Get_CHARM();
    case 5: return g_pAVATAR->Get_SENSE();
    default: return 0;
    }
}

short CCharacterDLG::RmlStatAbility(int index)
{
    const short abilities[] = { BA_STR, BA_DEX, BA_INT, BA_CON, BA_CHARM, BA_SENSE };
    return abilities[index];
}

void CCharacterDLG::RefreshRmlTitles()
{
    m_rmlTitleIDs.clear();
    m_rmlTitleNames.clear();
    m_rmlTitleIDs.push_back(0);
    m_rmlTitleNames.push_back("None");

    const auto& titles = CGame::GetInstance().GetUnlockedPlayerTitles();
    for (short id : titles)
    {
        if (id < 11 || id >= g_TblPLAYER_TITLES.m_nDataCnt ||
            g_TblPLAYER_TITLES.m_nColCnt < 2)
            continue;
        const char* text = g_TblPLAYER_TITLES.m_ppVALUE[id][1].GetSTR();
        if (!text || !*text) continue;
        m_rmlTitleIDs.push_back(id);
        m_rmlTitleNames.push_back(text);
    }
    m_rmlTitleOffset = LunaRmlCharacter::Clamp(m_rmlTitleOffset, 0,
        LunaRmlCharacter::LastTitleOffset(static_cast<int>(m_rmlTitleIDs.size())));
}

void CCharacterDLG::SelectRmlTab(int tab)
{
    m_iTab = tab;
    m_rmlTitlePicker = false;
    // Keep the legacy controls synchronized in case RML later fails.
    auto* control = Find(IID_TABBEDPANE);
    if (control && control->GetControlType() == CTRL_TABBEDPANE)
    {
        const int indexes[] = { IID_TABBASIC, IID_TABABLITY, IID_TABUNION };
        auto* pane = static_cast<CTabbedPane*>(control);
        if (pane->GetTabContainer(indexes[tab]))
            pane->SetSelectedIndex(indexes[tab]);
    }
}

void CCharacterDLG::RestoreRmlLayout()
{
    if (m_rmlActive)
    {
        SetWidth(m_rmlOriginalWidth);
        SetHeight(m_rmlOriginalHeight);
        m_rmlActive = false;
        // A title could have changed on the server while RmlUi was active.
        RefreshPlayerTitleCombo();
    }
    m_rmlTitlePicker = false;
    m_rmlPressed = m_rmlHover = LunaRmlCharacter::Nothing;
    m_rmlPressedTitle = -1;
}

void CCharacterDLG::MoveRmlWindow(int x, int y)
{
    using namespace LunaRmlCharacter;
    POINT offset = GetOffset();
    const int nextX = Clamp(x, 0, (std::max)(0, int(::getScreenWidth()) - Width));
    const int nextY = Clamp(y, 0, (std::max)(0, int(::getScreenHeight()) - Height));
    const POINT current = GetPosition();
    if (current.x != nextX || current.y != nextY)
    {
        POINT parent = {nextX - offset.x, nextY - offset.y};
        MoveWindow(parent);
    }
}

bool CCharacterDLG::DrawRml()
{
    using namespace LunaRmlCharacter;
    const int sw = ::getScreenWidth(), sh = ::getScreenHeight();
    View view;
    if (!g_pAVATAR || !Ensure(sw, sh, view))
    {
        RestoreRmlLayout();
        return false;
    }
    if (!m_rmlActive)
    {
        m_rmlOriginalWidth = GetWidth();
        m_rmlOriginalHeight = GetHeight();
        m_rmlActive = true;
        SetWidth(Width);
        SetHeight(Height);
        m_rmlTitlePicker = false;
    }
    POINT pos = GetPosition();
    MoveRmlWindow(pos.x, pos.y);
    pos = GetPosition();

    Px(view.Get("panel"), "left", pos.x);
    Px(view.Get("panel"), "top", pos.y);

    const char* tabs[] = { "tab_info", "tab_status", "tab_union" };
    for (int i = 0; i < 3; ++i)
        Button(view.Get(tabs[i]), Info + i, m_rmlHover, m_rmlPressed, true, m_iTab == i);
    Button(view.Get("close"), Close, m_rmlHover, m_rmlPressed);
    LunaRmlCharacter::Show(view.Get("info"), m_iTab == BASIC_INFO && !m_rmlTitlePicker);
    LunaRmlCharacter::Show(view.Get("status"), m_iTab == ABILITY_INFO);
    LunaRmlCharacter::Show(view.Get("union"), m_iTab == UNION_INFO);
    LunaRmlCharacter::Show(view.Get("picker"), m_iTab == BASIC_INFO && m_rmlTitlePicker);

    if (m_iTab == BASIC_INFO)
    {
        RefreshRmlTitles();
        const short current = g_pAVATAR->GetPlayerTitleID();
        int selected = -1;
        for (int i = 0; i < static_cast<int>(m_rmlTitleIDs.size()); ++i)
            if (m_rmlTitleIDs[i] == current) { selected = i; break; }
        if (m_rmlTitlePicker)
        {
            for (int i = 0; i < TitleRows; ++i)
            {
                const int index = m_rmlTitleOffset + i;
                auto* element = view.Get("choice" + std::to_string(i));
                const bool valid = index < static_cast<int>(m_rmlTitleIDs.size());
                LunaRmlCharacter::Show(element, valid);
                if (valid)
                {
                    Text(element, Escape(m_rmlTitleNames[index].c_str()));
                    Button(element, TitleFirst + i, m_rmlHover, m_rmlPressed, true, index == selected);
                }
            }
            const int count = static_cast<int>(m_rmlTitleIDs.size());
            Text(view.Get("page"), std::to_string(m_rmlTitleOffset + 1) + "-" +
                std::to_string((std::min)(count, m_rmlTitleOffset + TitleRows)) + " / " + std::to_string(count));
            Button(view.Get("cancel_title"), CancelTitle, m_rmlHover, m_rmlPressed);
            Button(view.Get("prev_title"), PrevTitle, m_rmlHover, m_rmlPressed, m_rmlTitleOffset > 0);
            Button(view.Get("next_title"), NextTitle, m_rmlHover, m_rmlPressed,
                m_rmlTitleOffset < LastTitleOffset(count));
        }
        else
        {
            const char* clan = CClan::GetInstance().GetName();
            Text(view.Get("name"), Escape(g_pAVATAR->Get_NAME()));
            Text(view.Get("job"), Escape(CStringManager::GetSingleton().GetJobName(g_pAVATAR->Get_JOB())));
            Text(view.Get("clan"), clan && *clan ? Escape(clan) : "-");
            Text(view.Get("title"), (selected >= 0 ? Escape(m_rmlTitleNames[selected].c_str()) : Rml::String("None")) + "  &#9662;");
            Button(view.Get("title"), PickTitle, m_rmlHover, m_rmlPressed);
            Text(view.Get("level"), std::to_string(g_pAVATAR->Get_LEVEL()));

            // Get_EXP() and GetCur_EXP() return int even though the
            // stored EXP is 64-bit. Read that existing field without truncation.
            const long long exp = g_pAVATAR->m_GrowAbility.m_lEXP;
            const long long need = g_pAVATAR->Get_NeedEXP(g_pAVATAR->Get_LEVEL());
            const int stamina = g_pAVATAR->GetCur_STAMINA();
            const int maxStamina = g_pAVATAR->GetCur_MaxSTAMINA();
            Text(view.Get("exp_value"), std::to_string(exp) + " / " + std::to_string(need));
            Text(view.Get("stamina_value"), std::to_string(stamina) + " / " + std::to_string(maxStamina));
            view.Get("exp_fill")->SetProperty("width", std::to_string(Percent(exp, need)) + "%");
            view.Get("stamina_fill")->SetProperty("width", std::to_string(Percent(stamina, maxStamina)) + "%");
        }
    }
    else if (m_iTab == ABILITY_INFO)
    {
        for (int i = 0; i < 6; ++i)
        {
            const int value = RmlStatValue(i);
            Text(view.Get("basic" + std::to_string(i)), std::to_string(value));
            auto* button = view.Get("plus" + std::to_string(i));
            LunaRmlCharacter::Show(button, value < MAX_BASIC_STAT);
            Button(button, StatFirst + i, m_rmlHover, m_rmlPressed,
                g_pAVATAR->Get_BonusPOINT() >= g_pAVATAR->Get_NeedPoint2AbilityUP(RmlStatAbility(i)));
        }
        const int stats[] = {
            g_pAVATAR->Get_ATK(), g_pAVATAR->Get_DEF(), g_pAVATAR->Get_RES(),
            g_pAVATAR->Get_HIT(), g_pAVATAR->Get_CRITICAL(), g_pAVATAR->Get_AVOID(),
            static_cast<int>(g_pAVATAR->GetCur_ATK_SPD()),
            static_cast<int>(g_pAVATAR->GetCur_MOVE_SPEED() + 0.5f)
        };
        for (int i = 0; i < 8; ++i)
            Text(view.Get("combat" + std::to_string(i)), std::to_string(stats[i]));
        Text(view.Get("bonus"), std::to_string(g_pAVATAR->Get_BonusPOINT()));
    }
    else if (m_iTab == UNION_INFO)
    {
        const int membership = g_pAVATAR->Get_UNION();
        const char* member = membership ? "Other union" : "None";
        for (int i = 0; i < 4; ++i)
        {
            const bool active = membership == Factions[i].ability - AT_UNION_POINT1 + 1;
            if (active) member = Factions[i].name;
            view.Get("faction" + std::to_string(i))->SetClass("is-active", active);
            Text(view.Get("points" + std::to_string(i)),
                std::to_string(g_pAVATAR->Get_AbilityValue(Factions[i].ability)));
        }
        Text(view.Get("member"), member);
    }

    // Same DX9 sprite/scene contract as the other migrated game windows.
    if (!::flushSprite() || !LunaRmlDx9::RenderContext(view.context, sw, sh))
    {
        RestoreRmlLayout();
        return false;
    }
    return true;
}

unsigned int CCharacterDLG::ProcessRml(UINT uiMsg, WPARAM wParam, LPARAM lParam)
{
    using namespace LunaRmlCharacter;
    switch (uiMsg)
    {
    case WM_MOUSEMOVE: case WM_LBUTTONDOWN: case WM_LBUTTONUP:
    case WM_LBUTTONDBLCLK: case WM_RBUTTONDOWN: case WM_RBUTTONUP:
    case WM_RBUTTONDBLCLK: case WM_MBUTTONDOWN: case WM_MBUTTONUP:
    case WM_MBUTTONDBLCLK: case WM_MOUSEWHEEL:
        break;
    default:
        return 0; // Do not swallow Alt+A, chat, or skillbar hotkeys.
    }

    POINT mouse = { static_cast<short>(LOWORD(lParam)), static_cast<short>(HIWORD(lParam)) };
    if (uiMsg == WM_MOUSEWHEEL && !ScreenToClient(g_pCApp->GetHWND(), &mouse))
        return 0;

    const POINT pos = GetPosition();
    const bool inside = IsInside(mouse.x, mouse.y);
    const int action = inside ? Hit(m_iTab, m_rmlTitlePicker,
        mouse.x - pos.x - 1, mouse.y - pos.y - 1) : Nothing;

    if (uiMsg == WM_MOUSEMOVE && m_rmlPressed == Drag)
    {
        if (wParam & MK_LBUTTON)
            MoveRmlWindow(mouse.x - m_rmlDragOffset.x, mouse.y - m_rmlDragOffset.y);
        else
            m_rmlPressed = Nothing;
        return uiMsg;
    }

    if (uiMsg == WM_LBUTTONDOWN)
    {
        m_rmlPressed = action;
        m_rmlPressedTitle = -1;
        if (!inside)
        {
            m_rmlTitlePicker = false;
            return 0;
        }
        if (action == Drag)
        {
            m_rmlDragOffset = {mouse.x - pos.x, mouse.y - pos.y};
        }
        else if (action >= StatFirst && action < StatFirst + 6)
        {
            // Call the existing cap, cost, Shift x10 and packet logic.
            const unsigned ids[] = { IID_BTN_UP_STR, IID_BTN_UP_DEX, IID_BTN_UP_INT,
                IID_BTN_UP_CON, IID_BTN_UP_CHARM, IID_BTN_UP_SENSE };
            On_LButtonDN(ids[action - StatFirst], wParam, lParam);
        }
        else if (action >= TitleFirst && action < TitleFirst + TitleRows)
        {
            const int index = m_rmlTitleOffset + action - TitleFirst;
            if (index < static_cast<int>(m_rmlTitleIDs.size()))
                m_rmlPressedTitle = m_rmlTitleIDs[index];
        }
        return uiMsg;
    }

    if (uiMsg == WM_LBUTTONUP)
    {
        const int pressed = m_rmlPressed;
        const short title = m_rmlPressedTitle;
        m_rmlPressed = Nothing;
        m_rmlPressedTitle = -1;
        if (inside && pressed == action && pressed != Nothing)
        {
            if (action == Close) { Hide(); return uiMsg; }
            if (action >= Info && action <= Union)
                SelectRmlTab(action - Info);
            else if (action == PickTitle)
            {
                RefreshRmlTitles();
                m_rmlTitleOffset = 0;
                for (int i = 0; i < static_cast<int>(m_rmlTitleIDs.size()); ++i)
                    if (m_rmlTitleIDs[i] == g_pAVATAR->GetPlayerTitleID())
                        m_rmlTitleOffset = Clamp(i, 0, LastTitleOffset(static_cast<int>(m_rmlTitleIDs.size())));
                m_rmlTitlePicker = true;
            }
            else if (action == CancelTitle)
                m_rmlTitlePicker = false;
            else if (action == PrevTitle || action == NextTitle)
                m_rmlTitleOffset = Clamp(m_rmlTitleOffset + (action == PrevTitle ? -TitleRows : TitleRows),
                    0, LastTitleOffset(static_cast<int>(m_rmlTitleIDs.size())));
            else if (action >= TitleFirst && action < TitleFirst + TitleRows && title >= 0)
            {
                RefreshRmlTitles();
                const int index = m_rmlTitleOffset + action - TitleFirst;
                if (index < static_cast<int>(m_rmlTitleIDs.size()) && m_rmlTitleIDs[index] == title)
                {
                    if (title != g_pAVATAR->GetPlayerTitleID())
                        g_pNet->Send_cli_SET_PLAYER_TITLE(title);
                    m_rmlTitlePicker = false;
                }
            }
        }
        return inside || pressed != Nothing ? uiMsg : 0;
    }

    if (uiMsg == WM_MOUSEWHEEL && inside && m_iTab == BASIC_INFO && m_rmlTitlePicker)
    {
        int delta = static_cast<short>(HIWORD(wParam));
        if (delta)
            m_rmlTitleOffset = Clamp(m_rmlTitleOffset + (delta > 0 ? -1 : 1),
                0, LastTitleOffset(static_cast<int>(m_rmlTitleIDs.size())));
        return uiMsg;
    }
    return inside ? uiMsg : 0;
}

void CCharacterDLG::UpdateRml(POINT mouse)
{
    using namespace LunaRmlCharacter;
    if (!g_pCApp->IsActive())
    {
        m_rmlPressed = m_rmlHover = Nothing;
        m_rmlPressedTitle = -1;
    }
    if (m_rmlPressed == Drag)
    {
        if (GetAsyncKeyState(VK_LBUTTON) & 0x8000)
            MoveRmlWindow(mouse.x - m_rmlDragOffset.x, mouse.y - m_rmlDragOffset.y);
        else
            m_rmlPressed = Nothing;
    }
    const POINT pos = GetPosition();
    m_rmlHover = Nothing;
    auto* top = CTDialog::GetProcessMouseOverDialog();
    if (IsInside(mouse.x, mouse.y) && (!top || top == this))
    {
        CTDialog::SetProcessMouseOverDialog(this);
        CWinCtrl::SetProcessMouseOver(true);
        m_rmlHover = Hit(m_iTab, m_rmlTitlePicker, mouse.x - pos.x - 1, mouse.y - pos.y - 1);
        if (m_rmlHover >= StatFirst && m_rmlHover < StatFirst + 6)
        {
            const int stat = m_rmlHover - StatFirst;
            if (RmlStatValue(stat) < MAX_BASIC_STAT)
                CToolTipMgr::GetInstance().RegToolTip(mouse.x, mouse.y,
                    CStr::Printf("%s %d", STR_REQUIRE_POINT,
                        g_pAVATAR->Get_NeedPoint2AbilityUP(RmlStatAbility(stat))));
        }
    }

    // CTDialog::Update normally advances the queue. Do the same while
    // skipping native child hitboxes, which no longer match the visible UI.
    if (CTCommand* command = GetTCommand())
    {
        if (command->Exec(this)) delete command;
        else if (command->IsWaitExecSucceed()) Push_Front_Cmd(command);
        else Push_Back_Cmd(command);
    }
}
