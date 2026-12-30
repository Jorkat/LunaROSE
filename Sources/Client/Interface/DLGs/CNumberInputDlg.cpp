//*------------------------------------------------------------------------------------
/// 2004 / 6 /11 . 외부에서 입력된 Command의 삭제는 하지 않는다.
//*------------------------------------------------------------------------------------
#include "stdafx.h"
#include ".\cnumberinputdlg.h"
#include "../../../TGameCtrl/TEditBox.h"
#include "../../../TGameCtrl/TButton.h"
#include "../Command/CTCmdNumberInput.h"

#include "../../Game.h"
#include "../it_mgr.h"
#include "../../CApplication.h"
#include "../RmlUi/LunaRmlNumberInput.h"

CNumberInputDlg::CNumberInputDlg(void)
{
	m_iLastInputNumber	= 0;
	m_iMaxNumber		= -1;
	m_pCmd				= NULL;
	m_pCommandParam = NULL;
}

CNumberInputDlg::~CNumberInputDlg(void)
{
}

unsigned int CNumberInputDlg::Process( UINT uiMsg,WPARAM wParam,LPARAM lParam )
{
	if( !IsVision() ) return 0;
	if (m_rmlActive && (!LunaRmlDx9::IsReady() || !LunaRmlNumberInput::Fits(::getScreenWidth(), ::getScreenHeight())))
		RestoreRmlLayout();

	if( uiMsg == WM_KEYDOWN && wParam == VK_RETURN )
	{
		OnLButtonUp( IID_BTN_OK );
		return uiMsg;
	}
	/// 계산기창에서 ESC키가 오면 닫기
	if( uiMsg == WM_KEYDOWN && wParam == VK_ESCAPE )
	{
		OnLButtonUp( IID_BUTTON_CLOSE );
		return uiMsg;
	}

	unsigned iProcID = 0;
	if( iProcID = CTDialog::Process( uiMsg, wParam, lParam ) )
	{
		switch(uiMsg)
		{
		case WM_LBUTTONDOWN:
			SetFocusEditBox();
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

void CNumberInputDlg::Update( POINT ptMouse )
{
	if( !IsVision() ) return;
	if (m_rmlActive)
	{
		if (!LunaRmlDx9::IsReady() || !LunaRmlNumberInput::Fits(::getScreenWidth(), ::getScreenHeight()))
			RestoreRmlLayout();
		else
			FitRmlWindow();
	}
	CTDialog::Update( ptMouse );

}

void CNumberInputDlg::OnLButtonUp( unsigned iProcID )
{
	switch( iProcID )
	{
	case IID_BTN_0:	AppendText("0");break;
	case IID_BTN_1:	AppendText("1");break;
	case IID_BTN_2:	AppendText("2");break;
	case IID_BTN_3:	AppendText("3");break;
	case IID_BTN_4:	AppendText("4");break;
	case IID_BTN_5:	AppendText("5");break;
	case IID_BTN_6: AppendText("6");break;
	case IID_BTN_7:	AppendText("7");break;
	case IID_BTN_8:	AppendText("8");break;
	case IID_BTN_9: AppendText("9");break;

	case IID_BUTTON_CLOSE:
		m_iLastInputNumber = 0;
		ClearCommand();
		Hide();
		break;
	case IID_BTN_DEL:
		DeleteOneChar();
		break;
	case IID_BTN_OK:
		m_iLastInputNumber = GetNumberFromEditBox();
		SendCommand();
		Hide();
		break;
	case IID_BTN_MAX:
		if( m_iMaxNumber >= 0 )
		{
			m_iLastInputNumber = m_iMaxNumber;
			SendCommand();
			Hide();
/*			char szTemp[256] = {0};
			_i64toa( m_iMaxNumber,szTemp,10);
			AppendText( szTemp );*/
		}
		break;
	default:
		break;
	}
}

//void CNumberInputDlg::ChangeButtonState( unsigned int iID, int iState )
//{
//	CWinCtrl* pCtrl = Find( iID );
//	if( pCtrl && pCtrl->GetControlType() == CTRL_BUTTON )
//	{
//		CTButton* pButton = (CTButton*)pCtrl;
//		pButton->SetButtonState( iState );
//	}
//}
void CNumberInputDlg::DeleteOneChar()
{
	CWinCtrl* pCtrl = Find( IID_EDITBOX );
	if( pCtrl && pCtrl->GetControlType() == CTRL_EDITBOX )
	{
		CTEditBox* pEditBox = (CTEditBox*)pCtrl;

		/// 0 : delete key
		/// 1 : backspace
		pEditBox->delete_one_char(1);
	}
}
void CNumberInputDlg::AppendText( const char* szText )
{
	if( szText == NULL )
		return;

	CWinCtrl* pCtrl = Find( IID_EDITBOX );
	if( pCtrl && pCtrl->GetControlType() == CTRL_EDITBOX )
	{
		CTEditBox* pEditBox = (CTEditBox*)pCtrl;
		pEditBox->AppendText( szText );
	}
}
__int64 CNumberInputDlg::GetNumberFromEditBox()
{
	
	CWinCtrl* pCtrl = Find( IID_EDITBOX );
	if( pCtrl && pCtrl->GetControlType() == CTRL_EDITBOX )
	{
		CTEditBox* pEditBox = (CTEditBox*)pCtrl;
		return LunaRmlNumberInput::ParseAmount(pEditBox->get_text(), m_iMaxNumber);
	}
	return 0;
}
void CNumberInputDlg::Show()
{
	CTDialog::Show();
	LunaRmlNumberInput::View view;
	if (LunaRmlNumberInput::Ensure(::getScreenWidth(), ::getScreenHeight(), view))
		ApplyRmlLayout();
	else
		RestoreRmlLayout();
	SetFocusEditBox();
}

void CNumberInputDlg::SetFocusEditBox()
{
	CWinCtrl* pCtrl = Find( IID_EDITBOX );
	if( !pCtrl || pCtrl->GetControlType() != CTRL_EDITBOX )
		return;

	pCtrl->SetFocus( true );

}

void CNumberInputDlg::ClearCommand()
{
	if( m_pCmd )
	{
		m_pCmd = NULL;
		m_pCommandParam = NULL;
	}
}

void CNumberInputDlg::SendCommand()
{
	if( m_pCmd )
	{
		if( m_iLastInputNumber > 0 )
		{
			m_pCmd->SetNumber( m_iLastInputNumber );
			m_pCmd->Exec( m_pCommandParam );
		}
		ClearCommand();
	}
}

/// Invoker에 전달 안된 Command는 삭제한다.
void CNumberInputDlg::SetCommand( CTCmdNumberInput* pCmd, CTObject* pObj )
{
	m_pCmd			= pCmd;
	m_pCommandParam = pObj;
}

void CNumberInputDlg::Hide()
{
	CTDialog::Hide();
	RestoreRmlLayout();
	ClearCommand();
}
    
bool CNumberInputDlg::ApplyRmlLayout()
{
    using namespace LunaRmlNumberInput;
    if (m_rmlActive)
    {
        FitRmlWindow();
        return true;
    }

    // Validate all native controls before changing anything.
    CWinCtrl* controls[KeyCount+1] = {};
    controls[0] = Find(IID_EDITBOX);
    if (!controls[0] || controls[0]->GetControlType() != CTRL_EDITBOX)
        return false;
    for (int i = 0; i < KeyCount; ++i)
    {
        controls[i+1] = Find(Keys[i].id);
        if (!controls[i+1] || controls[i+1]->GetControlType() != CTRL_BUTTON)
            return false;
    }

    m_rmlOldWidth = GetWidth();
    m_rmlOldHeight = GetHeight();
    POINT parentOffset = GetOffset();
    // CTDialog moves its children relative to its parent origin, not to
    // the dialog's own offset. Include that offset in each control.
    for (int i = 0; i <= KeyCount; ++i)
    {
        CWinCtrl* ctrl = controls[i];
        m_rmlOriginal[i].offset = ctrl->GetOffset();
        m_rmlOriginal[i].width = ctrl->GetWidth();
        m_rmlOriginal[i].height = ctrl->GetHeight();
        const Box box = i == 0 ? Edit : Keys[i-1].rect;
        ctrl->SetOffset(parentOffset.x + box.x, parentOffset.y + box.y);
        ctrl->SetWidth(box.w);
        ctrl->SetHeight(box.h);
        if (i != 0)
            static_cast<CTButton*>(ctrl)->SetButtonState(CTButton::BS_NORMAL);
    }
    SetWidth(Width);
    SetHeight(Height);
    m_rmlActive = true;
    FitRmlWindow();
    return true;
}

void CNumberInputDlg::FitRmlWindow()
{
    using namespace LunaRmlNumberInput;
    POINT pos = GetPosition();
    const POINT offset = GetOffset();
    const int sw = ::getScreenWidth(), sh = ::getScreenHeight();
    if (!Fits(sw,sh)) return;

    if (pos.x < 0) pos.x = 0;
    if (pos.y < 0) pos.y = 0;
    if (pos.x > sw - Width) pos.x = sw - Width;
    if (pos.y > sh - Height) pos.y = sh - Height;
    POINT parent = {pos.x-offset.x,pos.y-offset.y};
    CTDialog::MoveWindow(parent);
}

void CNumberInputDlg::RestoreRmlLayout()
{
    using namespace LunaRmlNumberInput;
    if (!m_rmlActive) return;
    for (int i = 0; i <= KeyCount; ++i)
    {
        CWinCtrl* ctrl = Find(i == 0 ? IID_EDITBOX : Keys[i-1].id);
        if (!ctrl) continue;
        ctrl->SetOffset(m_rmlOriginal[i].offset);
        ctrl->SetWidth(m_rmlOriginal[i].width);
        ctrl->SetHeight(m_rmlOriginal[i].height);
        if (i != 0 && ctrl->GetControlType() == CTRL_BUTTON)
            static_cast<CTButton*>(ctrl)->SetButtonState(CTButton::BS_NORMAL);
    }
    const POINT pos = GetPosition(), offset = GetOffset();
    SetWidth(m_rmlOldWidth);
    SetHeight(m_rmlOldHeight);
    POINT parent = {pos.x-offset.x,pos.y-offset.y};
    CTDialog::MoveWindow(parent);
    m_rmlActive = false;
}

bool CNumberInputDlg::DrawRmlNumberInput()
{
    using namespace LunaRmlNumberInput;
    const int sw = ::getScreenWidth(), sh = ::getScreenHeight();
    View view;
    if (!Ensure(sw,sh,view) || !ApplyRmlLayout())
    {
        RestoreRmlLayout();
        return false;
    }
    const POINT pos = GetPosition();
    Px(view.Get("panel"),"left",pos.x);
    Px(view.Get("panel"),"top",pos.y);

    CWinCtrl* edit = Find(IID_EDITBOX);
    Place(view.Get("amount_field"), InputFrame);
    view.Get("amount_field")->SetClass("is-focused",edit->IsFocus());
    for (const Key& key : Keys)
    {
        CTButton* button = static_cast<CTButton*>(Find(key.id));
        const int state = button->GetButtonState();
        Button(view.Get(key.element),key,
            state == CTButton::BS_MOUSEOVER, state == CTButton::BS_CLICKED,
            button->IsEnable() && (key.id != IID_BTN_MAX || m_iMaxNumber >= 0));
    }
    // Use the active engine scene. Only flush the sprite batch; do not
    // begin or end another scene or sprite pass.
    if (!::flushSprite() || !LunaRmlDx9::RenderContext(view.context,sw,sh))
    {
        RestoreRmlLayout();
        return false;
    }
    // The original edit control remains responsible for text, caret,
    // keyboard input, input limits and focus.
    edit->Draw();
    return true;
}

void CNumberInputDlg::Draw()
{
    if (!IsVision()) return;
    if (!DrawRmlNumberInput()) CTDialog::Draw();
}
