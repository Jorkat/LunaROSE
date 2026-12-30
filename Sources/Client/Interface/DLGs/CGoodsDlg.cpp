#include "stdafx.h"
#include ".\cgoodsdlg.h"
#include "../Icon/CIconItem.h"
#include "TEditBox.h"
#include "../../GameData/CPrivateStore.h"
#include "../../common/io_stb.h"
#include "../RmlUi/LunaRmlVendingInput.h"
#include "../CToolTipMgr.h"
CGoodsDlg::CGoodsDlg( int iDlgType)
{
	SetDialogType( iDlgType );
    m_iType=ADD_SELLLIST;
	m_Slot.SetParent( iDlgType );
	m_Slot.SetOffset( 17, 35 );
}

CGoodsDlg::~CGoodsDlg(void)
{
	m_Slot.DetachIcon();
}

void CGoodsDlg::SetIcon( CIcon* pIcon )
{
	m_Slot.DetachIcon();
	m_Slot.AttachIcon( pIcon->Clone() );
}

void CGoodsDlg::Draw()
{
	if( !IsVision() ) return;
    const bool modern=DrawRml();
    if(!modern)CTDialog::Draw();
	m_Slot.Draw();
    if(modern)return;

	CIcon* pIcon = m_Slot.GetIcon();
	if( pIcon )
		drawFont( g_GameDATA.m_hFONT[ FONT_NORMAL ], true, 60,5, g_dwWHITE,pIcon->GetName() );
}

void CGoodsDlg::MoveWindow( POINT pt )
{
	CTDialog::MoveWindow( pt );
    if(m_rml.active)
    {
        if(auto* edit=LunaRmlVending::Editor(*this,IID_EDIT_PRICE))edit->MoveWindow(m_sPosition);
        if(auto* edit=LunaRmlVending::Editor(*this,IID_EDIT_QUANTITY))edit->MoveWindow(m_sPosition);
    }
	m_Slot.MoveWindow( m_sPosition );
}

void CGoodsDlg::Update( POINT ptMouse )
{
	if( !IsVision() ) return;
    if(m_rml.active)
    {
        if(LunaRmlVending::CanUse(LunaRmlVending::Goods)){UpdateRml(ptMouse);return;}
        RestoreRml();
    }
	CTDialog::Update( ptMouse );
	m_Slot.Update( ptMouse );
}

unsigned CGoodsDlg::Process( unsigned uiMsg, WPARAM wParam, LPARAM lParam )
{
	if( !IsVision() ) return 0;
    if(m_rml.active)
    {
        if(LunaRmlVending::CanUse(LunaRmlVending::Goods))return ProcessRml(uiMsg,wParam,lParam);
        RestoreRml();
    }
	if( unsigned uiProcID = CTDialog::Process( uiMsg, wParam, lParam ))
	{
		if( uiMsg == WM_LBUTTONUP )
		{
			switch( uiProcID )
			{
			case IID_BTN_CONFIRM:
                Confirm();
                break;
			case IID_BTN_CLOSE:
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

void CGoodsDlg::Show()
{
    m_rml.ResetInput();
	CTDialog::Show();
	CWinCtrl* pCtrl = Find( IID_EDIT_PRICE );
	if( pCtrl && pCtrl->GetControlType() == CTRL_EDITBOX )
	{
		CTEditBox* pEdit = (CTEditBox*)pCtrl;
		pEdit->clear_text();

		if( CIcon* pIcon = m_Slot.GetIcon() )
		{
			CIconItem* pItemIcon = (CIconItem*)pIcon;
			tagITEM& Item = pItemIcon->GetItem();
			
			int iPrice  = 1;
			if( m_iType	== ADD_SELLLIST )
				iPrice = ITEM_BASE_PRICE( Item.GetTYPE(), Item.GetItemNO() ) * 0.6;
			else
				iPrice = ITEM_BASE_PRICE( Item.GetTYPE(), Item.GetItemNO() ) * 0.7;

			pEdit->AppendText(CStr::Printf("%d", iPrice ));
		}
		else
		{
			pEdit->AppendText("1");
		}
	}
	
	pCtrl = Find( IID_EDIT_QUANTITY );
	if( pCtrl && pCtrl->GetControlType() == CTRL_EDITBOX )
	{
		CTEditBox* pEdit = (CTEditBox*)pCtrl;
		pEdit->clear_text();

		CIcon* pIcon = m_Slot.GetIcon();

		if( pIcon != NULL && m_iType == ADD_SELLLIST )
		{
			CIconItem* pItemIcon = (CIconItem*)pIcon;
			tagITEM& Item = pItemIcon->GetItem();
			pEdit->AppendText(CStr::Printf("%d", Item.GetQuantity() ));
		}
		else
		{
			pEdit->AppendText("1");
		}
	}

	switch( m_iType )
	{
	case ADD_SELLLIST:
		ShowChild( IID_TEXT_SELL );
		HideChild( IID_TEXT_BUY );
		break;
	case ADD_BUYLIST:
		ShowChild( IID_TEXT_BUY );
		HideChild( IID_TEXT_SELL );
		break;
	default:
		break;
	}
	
}
void CGoodsDlg::SetType( int iType )
{
	m_iType = iType;
}
void CGoodsDlg::Confirm()
{
    char* pszBuf;
    int iUnitPrice = 0, iQuantity = 0;
    CIcon*	pIcon  = m_Slot.GetIcon();
    CWinCtrl* pCtrl = Find( IID_EDIT_PRICE );
    if( pCtrl && pCtrl->GetControlType() == CTRL_EDITBOX )
    {
    	CTEditBox* pEdit = (CTEditBox*)pCtrl;
    	pszBuf = pEdit->get_text();
    	if( pszBuf != NULL )
    		iUnitPrice = atoi( pszBuf );
    }

    pCtrl = Find( IID_EDIT_QUANTITY );
    if( pCtrl && pCtrl->GetControlType() == CTRL_EDITBOX )
    {
    	CTEditBox* pEdit = (CTEditBox*)pCtrl;
    	pszBuf = pEdit->get_text();
    	if( pszBuf != NULL )
    		iQuantity = atoi( pszBuf );
    }
    if( iUnitPrice > 0 && iQuantity > 0 && pIcon )
    {
    	CIconItem* pItemIcon = (CIconItem*)pIcon;
    	
    	switch( m_iType )
    	{
    	case ADD_SELLLIST:
    		{
    			tagITEM Item = pItemIcon->GetItem();
    			if( Item.IsEnableDupCNT() )
    			{
    				if( iQuantity < 0 )
    					iQuantity = 1;
    				if( iQuantity > Item.GetQuantity() )
    					iQuantity = Item.GetQuantity();
    			}
    			else
    			{
    				iQuantity = 1;
    			}
    			
    			CPrivateStore::GetInstance().AddItemSellList( pItemIcon->GetCItem(), iQuantity, iUnitPrice );
    			break;
    		}
    	case ADD_BUYLIST:
    		CPrivateStore::GetInstance().AddItemBuyList( pItemIcon->GetIndex(), iUnitPrice, iQuantity );						
    		break;
    	default:
    		break;
    	}
    }
    Hide();
}

void CGoodsDlg::Hide()
{
    RestoreRml();
    CTDialog::Hide();
}
void CGoodsDlg::ApplyRml()
{
    using namespace LunaRmlVending;
    if(m_rml.active)return;
    m_Slot.ResetClicked();m_rmlOldSlot=m_Slot.GetOffset();m_Slot.SetOffset(GoodsIcon.x,GoodsIcon.y);
    if(auto* edit=Editor(*this,IID_EDIT_PRICE))ApplyEdit(m_rmlPrice,*edit,GoodsPriceBox);
    if(auto* edit=Editor(*this,IID_EDIT_QUANTITY))ApplyEdit(m_rmlQuantity,*edit,GoodsQuantityBox);
    LunaRmlVending::Apply(*this,m_rml,Goods);
}
void CGoodsDlg::RestoreRml()
{
    using namespace LunaRmlVending;
    if(!m_rml.active)return;
    m_Slot.ResetClicked();m_Slot.SetOffset(m_rmlOldSlot);
    auto* price=Editor(*this,IID_EDIT_PRICE);auto* qty=Editor(*this,IID_EDIT_QUANTITY);
    Blur(price);Blur(qty);RestoreEdit(m_rmlPrice,price);RestoreEdit(m_rmlQuantity,qty);
    Restore(*this,m_rml);
}
bool CGoodsDlg::DrawRml()
{
    using namespace LunaRmlVending;
    auto* price=Editor(*this,IID_EDIT_PRICE);auto* qty=Editor(*this,IID_EDIT_QUANTITY);View v;
    if(!price||!qty||!LunaRmlVending::Ensure(Goods,::getScreenWidth(),::getScreenHeight(),v)){RestoreRml();return false;}
    ApplyRml();auto pos=GetPosition();Move(*this,pos.x,pos.y);pos=GetPosition();
    const auto* icon=m_Slot.GetIcon();
    GoodsStyle(v,m_rml,pos,m_iType==ADD_BUYLIST,icon?m_Slot.GetIcon()->GetName():nullptr,price->IsFocus(),qty->IsFocus());
    if(!Render(v)){RestoreRml();return false;}
    price->Draw();qty->Draw();return true;
}
unsigned CGoodsDlg::ProcessRml(UINT msg,WPARAM wp,LPARAM lp)
{
    using namespace LunaRmlVending;
    auto* price=Editor(*this,IID_EDIT_PRICE);auto* qty=Editor(*this,IID_EDIT_QUANTITY);
    if(KeyMessage(msg))return (EditKey(price,msg,wp,lp)||EditKey(qty,msg,wp,lp))?msg:0;
    if(!MouseMessage(msg))return 0;
    POINT mouse;if(!MousePoint(msg,lp,mouse))return 0;
    const auto pos=GetPosition();const bool inside=IsInside(mouse.x,mouse.y);
    const int hit=inside?GoodsHit(mouse.x-pos.x,mouse.y-pos.y):None;
    if(DragMessage(*this,m_rml,msg,wp,mouse))return msg;
    if(msg==WM_LBUTTONDOWN)
    {
        BeginClick(*this,m_rml,hit,mouse);
        if(hit!=Price)Blur(price);if(hit!=Quantity)Blur(qty);
        if(!inside)return 0;
        if(hit==Price)EditDown(price,msg,wp,lp);else if(hit==Quantity)EditDown(qty,msg,wp,lp);
        return msg;
    }
    if(msg==WM_LBUTTONUP)
    {
        const int down=m_rml.pressed;m_rml.pressed=None;
        if(inside&&down==hit)
        {
            if(hit==Close)Hide();
            else if(hit==LunaRmlVending::Confirm)this->Confirm();
        }
        return inside||down!=None?msg:0;
    }
    return inside?msg:0;
}
void CGoodsDlg::UpdateRml(POINT mouse)
{
    using namespace LunaRmlVending;
    UpdatePointer(*this,m_rml,mouse);
    if(!Active()||(Held()&&!m_rml.over&&m_rml.pressed==None))
    {Blur(Editor(*this,IID_EDIT_PRICE));Blur(Editor(*this,IID_EDIT_QUANTITY));}
    if(m_rml.over)
    {
        const auto p=GetPosition();m_rml.hover=GoodsHit(mouse.x-p.x,mouse.y-p.y);
        if(mouse.x-p.x>=68&&mouse.x-p.x<326&&mouse.y-p.y>=49&&mouse.y-p.y<90)
            if(auto* icon=m_Slot.GetIcon())CToolTipMgr::GetInstance().RegToolTip(mouse.x,mouse.y+18,icon->GetName());
    }
    m_Slot.Update(mouse);Commands(*this);
}
