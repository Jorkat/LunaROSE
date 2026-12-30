#include "stdafx.h"
#include ".\cmemodlg.h"
#include "../../Game.h"
#include "../../Network/CNetwork.h"

#include "TEditBox.h"
#include "TButton.h"
#include "../RmlUi/LunaRmlMessenger.h"

CMemoDlg::CMemoDlg( int iDlgType )
{
	SetDialogType( iDlgType );
}

CMemoDlg::~CMemoDlg(void)
{

}

bool CMemoDlg::Create( const char* IDD )
{
	if( CTDialog::Create( IDD ) )
	{
		CWinCtrl* pCtrl = Find( IID_BTN_SEND );
		if( pCtrl && pCtrl->GetControlType() == CTRL_BUTTON )
		{
			CTButton* pBtn = (CTButton*)pCtrl;
			pBtn->SetText( STR_SEND );
		}
		return true;
	}
	return false;
}

void CMemoDlg::Draw()
{
	if( !IsVision() ) return;
    if(LunaRmlMessenger::Draw(*this,m_messenger,RmlData())) return;

	CTDialog::Draw();

	D3DXMATRIX mat;	
	D3DXMatrixTranslation( &mat, (float)m_sPosition.x, (float)m_sPosition.y,0.0f);
	::setTransformSprite( mat );
	
	::drawFont( g_GameDATA.m_hFONT[ FONT_NORMAL_BOLD ], true, 30, 8, g_dwORANGE,
		CStr::Printf("To:%s", m_strName.c_str() ) );
}

unsigned CMemoDlg::Process( unsigned uiMsg, WPARAM wParam, LPARAM lParam )
{
	if( !IsVision() ) return 0;
    {
        using namespace LunaRmlMessenger;
        const Data data=RmlData();
        View view;
        if(Prepare(*this,m_messenger,data,view))
        {
            const Input input=LunaRmlMessenger::Process(*this,m_messenger,data,uiMsg,wParam,lParam);
            if(input.action!=None) RmlAction(input.action);
            return input.consumed;
        }
    }

	if( unsigned uiProcID = CTDialog::Process( uiMsg, wParam, lParam ))
	{
		switch( uiMsg )
		{
		case WM_LBUTTONUP:
			{
				switch( uiProcID )
				{
				case IID_BTN_CLOSE:
					Hide();
					break;
				case IID_BTN_SEND:
					SendMemo();
					Hide();
					break;
				default:
					break;
				}
				break;
			}
		default:
			break;
		}
		return uiMsg;
	}
	return 0;
}

void CMemoDlg::SendMemo()
{
	CWinCtrl* pCtrl = Find( IID_EDITBOX );
	assert( pCtrl );
	if( pCtrl == NULL ) return;

	assert( pCtrl->GetControlType() == CTRL_EDITBOX );
	if( pCtrl->GetControlType() != CTRL_EDITBOX ) return;

	CTEditBox* pEditBox = (CTEditBox*)pCtrl;
	char* pszMemo = pEditBox->get_text();
	if( pszMemo == NULL || m_strName.empty() || !g_pAVATAR ) return;
	if( strlen( pszMemo ) <= 0 ) return;

	g_pNet->Send_cli_MEMO( (char*)m_strName.c_str(), pszMemo );
}

void CMemoDlg::SetTargetName( const char* pszName )
{
	assert( pszName );
	if( pszName )
		m_strName = pszName;
}

void CMemoDlg::Hide()
{
    LunaRmlMessenger::Restore(*this,m_messenger,LunaRmlMessenger::SendMail);
    CTDialog::Hide();
}

void CMemoDlg::Show()
{
    CTDialog::Show();
    const LunaRmlMessenger::Data data=RmlData();
    LunaRmlMessenger::View view;
    if(LunaRmlMessenger::Prepare(*this,m_messenger,data,view))
    {
        if(data.editor) data.editor->SetFocus(true);
    }
}

void CMemoDlg::Update(POINT mouse)
{
    if(!IsVision()) return;
    if(!LunaRmlMessenger::Update(*this,m_messenger,RmlData(),mouse)) CTDialog::Update(mouse);
}
LunaRmlMessenger::Data CMemoDlg::RmlData()
{
    using namespace LunaRmlMessenger;
    Data data;
    data.mode=SendMail;
    CWinCtrl* ctrl=Find(IID_EDITBOX);
    data.editor=ctrl&&ctrl->GetControlType()==CTRL_EDITBOX?static_cast<CTEditBox*>(ctrl):nullptr;
    data.name=m_strName;data.sendEnabled=g_pAVATAR&&!m_strName.empty();
    return data;
}

void CMemoDlg::RmlAction(int action)
{
    using namespace LunaRmlMessenger;
    if(action==Close||action==Cancel) { Hide();return; }
    const Data data=RmlData();
    if(action==Submit&&CanSubmit(data)) { SendMemo();Hide(); }
}
