#include "stdafx.h"
#include ".\cmsgboxspecial.h"
#include "../IT_MGR.h"
#include "../externalui/externaluilobby.h"
#include "../../System/CGame.h"

#include "../RmlUi/LunaRmlMsgBox.h"

CMsgBoxSpecial::CMsgBoxSpecial(void)
{
	m_pCmdOk		= NULL;
	m_pCmdCancel	= NULL;
	m_iInvokerDlgID = 0;
}

bool CMsgBoxSpecial::Create(char* szIDD)
{
    if (!CTMsgBox::Create(szIDD))
        return false;
    LunaRmlMsgBox::ConfigureWidth(*this, m_pImageTop, m_pImageMiddle,
        m_pImageBottom, GetCaption());
    return true;
}

void CMsgBoxSpecial::SetString(const char* szString)
{
    CTMsgBox::SetString(szString);
    LunaRmlMsgBox::FinalizeLayout(*this, m_pButtonOk, m_pButtonCancel,
        m_pImageTop, m_pImageMiddle, m_pImageBottom, m_iExtraHeight,
        m_message_parser);
}

CMsgBoxSpecial::~CMsgBoxSpecial(void)
{
	ClearCommand();
}

void CMsgBoxSpecial::Hide()
{
	CTMsgBox::Hide();
	//ClearCommand();
}
void CMsgBoxSpecial::ClearCommand()
{
	if( m_pCmdOk )
	{
		delete m_pCmdOk;
		m_pCmdOk = NULL;
	}
	if( m_pCmdCancel )
	{
		delete m_pCmdCancel;
		m_pCmdCancel = NULL;
	}

}

unsigned int CMsgBoxSpecial::Process(UINT uiMsg,WPARAM wParam,LPARAM lParam)
{
	if(!IsVision()) return 0;

	LunaRmlMsgBox::SyncButtons(
		*this, m_pButtonOk, m_pButtonCancel);
	
	unsigned iProcID = 0;
	if( iProcID = CTMsgBox::Process(uiMsg,wParam,lParam)) 
	{
		if( uiMsg == WM_LBUTTONUP )
		{
			switch( iProcID )
			{
			case IID_BTN_OK:
				SendCommand( m_iInvokerDlgID, m_pCmdOk );
				m_pCmdOk = NULL;
				ClearCommand();
				Hide();
				break;
			case IID_BTN_CANCEL:
				SendCommand( m_iInvokerDlgID, m_pCmdCancel );
				m_pCmdCancel = NULL;
				ClearCommand();
				Hide();
				break;
			default:
				break;
			}
		}
		return uiMsg;
	}
	return 0;
}

void CMsgBoxSpecial::SetCommand( CTCommand* pCmdOk, CTCommand* pCmdCancel )
{
	ClearCommand();

    m_pCmdOk		= pCmdOk;
	m_pCmdCancel	= pCmdCancel;
}

void CMsgBoxSpecial::SetInvokerDlgID( unsigned int iDlgID )
{
	m_iInvokerDlgID = iDlgID;
}

void CMsgBoxSpecial::SendCommand( unsigned int iDlgID, CTCommand* pCmd )
{
	if( pCmd )
	{
		if( CGame::GetInstance().GetCurrStateID() == CGame::GS_MAIN )
			g_itMGR.AddTCommand( iDlgID, pCmd );
		else
			g_EUILobby.AddTCommand( iDlgID, pCmd );
	}
}

void CMsgBoxSpecial::Draw()
{
	if (!IsVision())
		return;

	if (!LunaRmlMsgBox::Draw(
		*this,
		m_pButtonOk,
		m_pButtonCancel,
		m_pImageTop,
		m_pImageMiddle,
		m_pImageBottom,
		m_iExtraHeight,
		m_message_parser))
	{
		CTMsgBox::Draw();
	}
}