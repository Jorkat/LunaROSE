#include "stdafx.h"
#include ".\caddfrienddlg.h"
#include "TEditBox.h"
#include "CCommDlg.h"
#include "../it_mgr.h"
#include "../../Network/CNetwork.h"
#include "../../Game.h"
#include "../RmlUi/LunaRmlMessenger.h"
CAddFriendDlg::CAddFriendDlg( int iDlgType )
{
	SetDialogType( iDlgType );
}

CAddFriendDlg::~CAddFriendDlg(void)
{

}

unsigned CAddFriendDlg::Process( unsigned uiMsg, WPARAM wParam, LPARAM lParam )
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

	if( unsigned uiProcID = CTDialog::Process( uiMsg, wParam, lParam ) )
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
				case IID_BTN_CONFIRM:
					if( SendReqAddFriend() )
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

bool CAddFriendDlg::SendReqAddFriend()
{
	CWinCtrl* pCtrl = Find( IID_EDITBOX );
	assert( pCtrl );
	if( pCtrl == NULL ) return false;

	assert( pCtrl->GetControlType() == CTRL_EDITBOX );
	if(pCtrl->GetControlType() != CTRL_EDITBOX) return false;

	CTEditBox* pEditBox = (CTEditBox*)pCtrl;

	char* pszName = pEditBox->get_text();
	if( g_pAVATAR && pszName && strlen(pszName) > 0 )
	{
		if( strcmpi( pszName, g_pAVATAR->Get_NAME() ))///자기 자신은 안된다.
		{
			CTDialog* pDlg = g_itMGR.FindDlg( DLG_TYPE_COMMUNITY );
			assert( pDlg );
			if( pDlg )
			{
				CCommDlg* pCommDlg = (CCommDlg*)pDlg;
				if( pCommDlg->FindFriendByName( pszName ) == NULL )
					g_pNet->Send_cli_MCMD_APPEND_REQ( pszName );
				else
					g_itMGR.OpenMsgBox(STR_DUPLICATED_FRIENDNAME);
			}
			return true;
		}
	}
	return false;
}


void CAddFriendDlg::Draw()
{
    if(!IsVision()) return;
    if(!LunaRmlMessenger::Draw(*this,m_messenger,RmlData())) CTDialog::Draw();
}

void CAddFriendDlg::Hide()
{
    LunaRmlMessenger::Restore(*this,m_messenger,LunaRmlMessenger::AddFriend);
    CTDialog::Hide();
}

void CAddFriendDlg::Show()
{
    CTDialog::Show();
    const LunaRmlMessenger::Data data=RmlData();
    LunaRmlMessenger::View view;
    if(LunaRmlMessenger::Prepare(*this,m_messenger,data,view))
    {
        if(data.editor) data.editor->SetFocus(true);
    }
}

void CAddFriendDlg::Update(POINT mouse)
{
    if(!IsVision()) return;
    if(!LunaRmlMessenger::Update(*this,m_messenger,RmlData(),mouse)) CTDialog::Update(mouse);
}
LunaRmlMessenger::Data CAddFriendDlg::RmlData()
{
    using namespace LunaRmlMessenger;
    Data data;
    data.mode=AddFriend;
    CWinCtrl* ctrl=Find(IID_EDITBOX);
    data.editor=ctrl&&ctrl->GetControlType()==CTRL_EDITBOX?static_cast<CTEditBox*>(ctrl):nullptr;
    data.sendEnabled=g_pAVATAR!=nullptr;
    return data;
}

void CAddFriendDlg::RmlAction(int action)
{
    using namespace LunaRmlMessenger;
    if(action==Close||action==Cancel) { Hide();return; }
    const Data data=RmlData();
    if(action==Submit&&CanSubmit(data)&&SendReqAddFriend()) Hide();
}
