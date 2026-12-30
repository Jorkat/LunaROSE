#include "stdafx.h"
#include ".\cprivatestoredlg.h"
#include "TRadioBox.h"
#include "TEditBox.h"
#include "CGoodsDlg.h"
#include "../it_mgr.h"
#include "../../Object.h"
#include "../CDragItem.h"
#include "../Icon/CIconItem.h"
#include "../Command/DragCommand.h"
#include "../../GameCommon/item.h"
#include "../../GameData/Event/CTEventPrivateStore.h"
#include <Network/CNetwork.h>
#include "../RmlUi/LunaRmlVendingInput.h"
#include "../CToolTipMgr.h"
CPrivateStoreDlg::CPrivateStoreDlg( int iDlgType )
{
	SetDialogType( iDlgType );
    m_iTab=0;
	POINT ptOffset;
	CTCommand* pCmd;
	m_pSellDragItem = new CDragItem;
	m_pSellDragItem->AddTarget( iDlgType, NULL );
	pCmd = new CTCmdDragSellItemFromPrivateStoreDlg;
	m_pSellDragItem->AddTarget( CDragItem::TARGET_ALL, pCmd );


	m_pBuyDragItem	= new CDragItem;
	m_pBuyDragItem->AddTarget( iDlgType, NULL );
	pCmd = new CTCmdDragBuyItemFromPrivateStoreDlg;
	m_pBuyDragItem->AddTarget( CDragItem::TARGET_ALL, pCmd );


	for( int iSlot = 0 ; iSlot < c_iMaxSlotCount; ++iSlot )
	{
		m_SellSlots[iSlot].SetWidth( 40 );
		m_SellSlots[iSlot].SetHeight( 40 );
		m_BuySlots[iSlot].SetWidth( 40 );
		m_BuySlots[iSlot].SetHeight( 40 );

		ptOffset.x = 10 + ( iSlot % 5 ) * ( m_SellSlots[iSlot].GetWidth() + 1 );
		ptOffset.y = 54 + ( iSlot / 5 ) * ( m_SellSlots[iSlot].GetHeight() + 1 );

		m_SellSlots[iSlot].SetParent( iDlgType );
		m_SellSlots[iSlot].SetOffset( ptOffset );
		m_SellSlots[iSlot].SetDragAvailable();
		m_SellSlots[iSlot].SetDragItem( m_pSellDragItem );

		m_BuySlots[iSlot].SetParent( iDlgType );
		m_BuySlots[iSlot].SetOffset( ptOffset );
		m_BuySlots[iSlot].SetDragAvailable();
		m_BuySlots[iSlot].SetDragItem( m_pBuyDragItem );

	}
}

CPrivateStoreDlg::~CPrivateStoreDlg(void)
{
	SAFE_DELETE( m_pSellDragItem );
	SAFE_DELETE( m_pBuyDragItem );
}

void CPrivateStoreDlg::Draw()
{
	if( !IsVision() ) return;
    if(!DrawRml())CTDialog::Draw();
	if( m_iTab == 0 )
	{
		for( int iSlot = 0 ; iSlot < c_iMaxSlotCount; ++iSlot )
			m_SellSlots[iSlot].Draw();
	}
	else
	{
		for( int iSlot = 0 ; iSlot < c_iMaxSlotCount; ++iSlot )
			m_BuySlots[iSlot].Draw();
	}
}
void CPrivateStoreDlg::MoveWindow( POINT pt )
{
	CTDialog::MoveWindow( pt );
    if(m_rml.active)
        if(auto* edit=LunaRmlVending::Editor(*this,IID_EDITBOX))edit->MoveWindow(m_sPosition);
	for( int iSlot = 0 ; iSlot < c_iMaxSlotCount; ++iSlot )
		m_SellSlots[iSlot].MoveWindow( m_sPosition );

	for( int iSlot = 0 ; iSlot < c_iMaxSlotCount; ++iSlot )
		m_BuySlots[iSlot].MoveWindow( m_sPosition );

}
void CPrivateStoreDlg::Show()
{
    m_rml.ResetInput();
	CTDialog::Show();
	HideChild( IID_TEXT_OPENED );
	HideChild( IID_BTN_STOP );
	HideChild( IID_BTN_ADD_BUYLIST);
	SetEnableChild( IID_EDITBOX, true );
	SetEnableChild(IID_BTN_OFFLINE, false);
	
	CPrivateStore& refPrivateStore = CPrivateStore::GetInstance();
	m_iTab = 0;
	
	CWinCtrl* pCtrl = Find( IID_RADIOBOX );
	if( pCtrl )
	{
		CTRadioBox* pRadioBox = (CTRadioBox*)pCtrl;
		pRadioBox->SetPressedButton( IID_BTN_SELL );
	}

	pCtrl = Find( IID_EDITBOX );
	if( pCtrl && pCtrl->GetControlType() == CTRL_EDITBOX )
	{
		CTEditBox* pEdit = (CTEditBox*)pCtrl;
		pEdit->clear_text();
		pEdit->AppendText( CStr::Printf( STR_DEFAULT_PRIVATESTORE_TITLE , g_pAVATAR->Get_NAME()) ) ;
	}

	for( int iSlot = 0 ; iSlot < c_iMaxSlotCount; ++iSlot )
		m_SellSlots[iSlot].DetachIcon();

	for( int iSlot = 0 ; iSlot < c_iMaxSlotCount; ++iSlot )
		m_BuySlots[iSlot].DetachIcon();


	refPrivateStore.ClearBuyList();
	refPrivateStore.ClearSellList();
	refPrivateStore.AddObserver( this );

	CItem* pItem;
	for( int iIndex = 0 ; iIndex < MAX_WISH_ITEMS; ++iIndex )
	{
		pItem = refPrivateStore.GetWishItem( iIndex );
		if( pItem )
			m_BuySlots[iIndex].AttachIcon( pItem->CreateItemIcon() );
	}
}

void CPrivateStoreDlg::Hide()
{
    RestoreRml();

	CTDialog::Hide();
	CPrivateStore& refPrivateStore = CPrivateStore::GetInstance();

	refPrivateStore.DeleteObserver( this );
	refPrivateStore.Close();

	for( int iSlot = 0 ; iSlot < c_iMaxSlotCount; ++iSlot )
		m_SellSlots[iSlot].DetachIcon();

	for( int iSlot = 0 ; iSlot < c_iMaxSlotCount; ++iSlot )
		m_BuySlots[iSlot].DetachIcon();


	refPrivateStore.ClearBuyList();
	refPrivateStore.ClearSellList();

}

void CPrivateStoreDlg::OnLButtonDown( unsigned uiProcID, WPARAM wParam, LPARAM lParam )
{
	switch( uiProcID )
	{
	case IID_BTN_SELL:
		m_iTab = 0;
		HideChild( IID_BTN_ADD_BUYLIST);
		break;
	case IID_BTN_BUY:
		m_iTab = 1;
		ShowChild( IID_BTN_ADD_BUYLIST);
		break;
	default:
		break;
	}
}

void CPrivateStoreDlg::OnLButtonUp( unsigned uiProcID, WPARAM wParam, LPARAM lParam )
{
	switch( uiProcID )
	{
	case IID_BTN_ADD_BUYLIST:
		{
			for( int i = 0 ; i < c_iMaxSlotCount; ++i )
			{
				CIcon* pIcon = m_BuySlots[i].GetIcon();
				if( pIcon && m_BuySlots[i].IsSelected() )
				{
					CIconItem* pItemIcon = (CIconItem*)pIcon;
					if( m_BuySlots[i].IsExhibition() )
					{
						CPrivateStore::GetInstance().RemoveItemBuyList( pItemIcon->GetIndex() );
					}
					else
					{
						CTDialog* pDlg = g_itMGR.FindDlg( DLG_TYPE_GOODS );
						if( pDlg )
						{
							CGoodsDlg* pGoodsDlg = (CGoodsDlg*)pDlg;
							pGoodsDlg->SetIcon( pItemIcon );
							pGoodsDlg->SetType( CGoodsDlg::ADD_BUYLIST );
							g_itMGR.OpenDialog( DLG_TYPE_GOODS );
						}
					}
					break;
				}
			}
			break;
		}
	case IID_BTN_START:
		{
			if( CPrivateStore::GetInstance().IsValidOpen() )
			{
				CWinCtrl* pCtrl = Find( IID_EDITBOX );
				if( pCtrl && pCtrl->GetControlType() == CTRL_EDITBOX )
				{
					CTEditBox* pEdit = (CTEditBox*)pCtrl;
					const char* pszTitle = pEdit->get_text();
					
					//20050727 홍근 개인 상점의 버그
					if( strlen(pszTitle) == 0 )
					{
						std::string strTitle = CStr::Printf( STR_DEFAULT_PRIVATESTORE_TITLE,g_pAVATAR->Get_NAME() );
						CPrivateStore::GetInstance().SetTitle( strTitle.c_str() );
					}
					else
					{
						CPrivateStore::GetInstance().SetTitle( pszTitle );
					}
				}

				
				CPrivateStore::GetInstance().SortItemSellList();
					

				if( CPrivateStore::GetInstance().Open() )
				{
					ShowChild( IID_BTN_STOP );
					ShowChild( IID_TEXT_OPENED );
					HideChild( IID_BTN_START );
					HideChild( IID_TEXT_CLOSED );
					SetEnableChild( IID_EDITBOX, false );
					SetEnableChild(IID_BTN_OFFLINE, true);
				}
			}
			break;
		}
	case IID_BTN_STOP:
		{
			HideChild( IID_BTN_STOP );
			HideChild( IID_TEXT_OPENED );
			ShowChild( IID_BTN_START );
			ShowChild( IID_TEXT_CLOSED );
			SetEnableChild( IID_EDITBOX, true );
			SetEnableChild(IID_BTN_OFFLINE, false);
			CPrivateStore::GetInstance().Close();
			break;
		}
	case IID_BTN_OFFLINE:
		{
			g_itMGR.SetOfflineVendingDisconnect(true);
			g_pNet->Send_cli_P_STORE_OFFLINE();
			break;
		}
	case IID_BTN_CLOSE:
		{
			Hide();
			break;
		}
	default:
		break;
	}
}

void CPrivateStoreDlg::SortItemSellList()
{	
	CIcon * pIcon[c_iMaxSlotCount];	

	int i = 0;
	int iIndex = 0;
	
	for(i=0; i< c_iMaxSlotCount; i++)
	{	
		if( m_SellSlots[i].GetIcon() )
		{
			pIcon[iIndex] = m_SellSlots[i].MoveIcon();
			iIndex++;
		}
	}

    for(i=0; i< iIndex; i++)
	{	
		if( pIcon[i] )
		{
			m_SellSlots[i].AttachIcon( pIcon[i] );			
		}
	}
}


unsigned CPrivateStoreDlg::Process( unsigned uiMsg, WPARAM wParam, LPARAM lParam )
{
	if( !IsVision() ) return 0;
    if(m_rml.active)
    {
        if(LunaRmlVending::CanUse(LunaRmlVending::Owner))return ProcessRml(uiMsg,wParam,lParam);
        RestoreRml();
    }

	if( unsigned uiProcID = CTDialog::Process( uiMsg, wParam, lParam ) )
	{
		if( m_iTab == 0 )
		{
			for( int iSlot = 0 ; iSlot < c_iMaxSlotCount; ++iSlot )
			{
				if( m_SellSlots[iSlot].Process( uiMsg,wParam,lParam ) )
					return uiMsg;
			}
		}
		else
		{
			for( int iSlot = 0 ; iSlot < c_iMaxSlotCount; ++iSlot )
				if( m_BuySlots[iSlot].Process( uiMsg, wParam,lParam ))
				{
					if( uiMsg == WM_LBUTTONDOWN && m_BuySlots[iSlot].GetIcon() )
						m_BuySlots[iSlot].SetSelected();

					return uiMsg;
				}
		}


		switch( uiMsg )
		{
		case WM_LBUTTONUP:
			OnLButtonUp( uiProcID, wParam, lParam );
			break;
		case WM_LBUTTONDOWN:
			OnLButtonDown( uiProcID, wParam, lParam );
			break;
		default:
			break;
		}
		return uiMsg;
	}
	return 0;
}
void CPrivateStoreDlg::Update( CObservable* pObservable, CTObject* pObj )
{
	assert( pObservable );
	if( pObj == NULL || strcmp( pObj->toString(), "PrivateStore" ) )
	{
		assert( 0 && "CTEventPrivateStore is NULL or Invalid Type" );
		return;
	}


	CTEventPrivateStore* pEvent = ( CTEventPrivateStore*)pObj;
	int iIndex	= pEvent->GetIndex();

	switch( pEvent->GetID() )
	{
	case CTEventPrivateStore::EID_SORT_SELLLIST:
		{
            SortItemSellList();
		}
		break;

	case CTEventPrivateStore::EID_ADD_SELLLIST:
		{
			CItem* pItem = pEvent->GetItem();
			assert( pItem );
			if( pItem )
				m_SellSlots[iIndex].AttachIcon( pItem->CreateItemIcon() );
			break;
		}
	case CTEventPrivateStore::EID_REMOVE_SELLLIST:
		{
			assert( m_SellSlots[iIndex].GetIcon() );
			m_SellSlots[iIndex].DetachIcon();
			break;
		}
	case CTEventPrivateStore::EID_ADD_WISHLIST :
		{
			CItem* pItem = pEvent->GetItem();
			assert( pItem );
			if( pItem )
				m_BuySlots[iIndex].AttachIcon( pItem->CreateItemIcon() );
			break;
		}
	case CTEventPrivateStore::EID_REMOVE_WISHLIST :
		{
			assert( m_BuySlots[iIndex].GetIcon() );
			m_BuySlots[iIndex].DetachIcon();
			break;
		}
	case CTEventPrivateStore::EID_ADD_BUYLIST:
		{
			CIcon* pIcon = NULL;
			CIconItem* pItemIcon = NULL;
			for( int i = 0 ; i < c_iMaxSlotCount; ++i )
			{
				pIcon = m_BuySlots[i].GetIcon();
				if( pIcon )
				{
					pItemIcon = ( CIconItem* )pIcon;
					if( pItemIcon->GetIndex() == iIndex )
					{
						m_BuySlots[i].DetachIcon();
						CItem* pItem = pEvent->GetItem();
						assert( pItem );
						if( pItem )
						{
							m_BuySlots[i].AttachIcon( pItem->CreateItemIcon() );
							m_BuySlots[i].SetExhibition( true );
						}
						break;
					}
				}
			}
			break;
		}
	case CTEventPrivateStore::EID_REMOVE_BUYLIST:
		{
			CIcon* pIcon = NULL;
			CIconItem* pItemIcon = NULL;
			for( int i = 0 ; i < c_iMaxSlotCount; ++i )
			{
				pIcon = m_BuySlots[i].GetIcon();
				if( pIcon )
				{
					pItemIcon = ( CIconItem* )pIcon;
					if( pItemIcon->GetIndex() == iIndex )
					{
						m_BuySlots[i].DetachIcon();
						CItem* pItem = pEvent->GetItem();
						assert( pItem );
						if( pItem )
						{
							m_BuySlots[i].AttachIcon( pItem->CreateItemIcon() );
							m_BuySlots[i].SetExhibition( false );
						}
						break;
					}
				}
			}
			break;
		}
	default:
		break;
	}
}

void CPrivateStoreDlg::Update( POINT ptMouse )
{
	if( !IsVision() ) return;
    if(m_rml.active)
    {
        if(LunaRmlVending::CanUse(LunaRmlVending::Owner)){UpdateRml(ptMouse);return;}
        RestoreRml();
    }
	CTDialog::Update( ptMouse );
	if( m_iTab == 0 )
	{
		for( int iSlot = 0 ; iSlot < 30; ++iSlot )
			m_SellSlots[iSlot].Update( ptMouse );
	}
	else
	{
		for( int iSlot = 0 ; iSlot < 30; ++iSlot )
			m_BuySlots[iSlot].Update( ptMouse );
	}

}

//*------------------------------------------------------------------
/// @brief 현재 선택된 탭의 종류 
//*------------------------------------------------------------------
int CPrivateStoreDlg::GetTabType()
{
	return m_iTab;
}
// Modern vending shell; the original list model and commands remain authoritative.
void CPrivateStoreDlg::ResetRmlClicks()
{
    for(int i=0;i<c_iMaxSlotCount;++i){m_SellSlots[i].ResetClicked();m_BuySlots[i].ResetClicked();}
}
void CPrivateStoreDlg::RmlCounts(int& sell,int& buy,int& wishes,bool& selected,bool& exhibition)
{
    sell=buy=wishes=0;selected=exhibition=false;
    for(int i=0;i<c_iMaxSlotCount;++i)
    {
        if(m_SellSlots[i].GetIcon())++sell;
        if(!m_BuySlots[i].GetIcon())continue;
        if(m_BuySlots[i].IsExhibition())++buy;else ++wishes;
        if(m_BuySlots[i].IsSelected()){selected=true;exhibition=m_BuySlots[i].IsExhibition();}
    }
}
void CPrivateStoreDlg::ApplyRml()
{
    using namespace LunaRmlVending;
    if(m_rml.active)return;
    ResetRmlClicks();
    for(int i=0;i<c_iMaxSlotCount;++i)
    {
        m_rmlOldSlots[0][i]=m_SellSlots[i].GetOffset();m_rmlOldSlots[1][i]=m_BuySlots[i].GetOffset();
        const auto p=SlotPoint(i);m_SellSlots[i].SetOffset(p.x,p.y);m_BuySlots[i].SetOffset(p.x,p.y);
    }
    if(auto* edit=Editor(*this,IID_EDITBOX))ApplyEdit(m_rmlEdit,*edit,NameBox);
    LunaRmlVending::Apply(*this,m_rml,Owner);
}
void CPrivateStoreDlg::RestoreRml()
{
    using namespace LunaRmlVending;
    if(!m_rml.active)return;
    ResetRmlClicks();
    auto* edit=Editor(*this,IID_EDITBOX);Blur(edit);RestoreEdit(m_rmlEdit,edit);
    for(int i=0;i<c_iMaxSlotCount;++i)
    {m_SellSlots[i].SetOffset(m_rmlOldSlots[0][i]);m_BuySlots[i].SetOffset(m_rmlOldSlots[1][i]);}
    Restore(*this,m_rml);
}
void CPrivateStoreDlg::SelectRmlTab(int tab)
{
    if(tab!=TAB_SELL&&tab!=TAB_BUY)return;
    ResetRmlClicks();
    const unsigned id=tab==TAB_SELL?IID_BTN_SELL:IID_BTN_BUY;
    OnLButtonDown(id,0,0);
    if(auto* radio=Find(IID_RADIOBOX))
        if(radio->GetControlType()==CTRL_RADIOBOX)static_cast<CTRadioBox*>(radio)->SetPressedButton(id);
}
bool CPrivateStoreDlg::DrawRml()
{
    using namespace LunaRmlVending;
    static_assert(c_iMaxSlotCount==Slots,"Update vending slot layout");
    View v;auto* edit=Editor(*this,IID_EDITBOX);
    if(!g_pAVATAR||!edit||!LunaRmlVending::Ensure(Owner,::getScreenWidth(),::getScreenHeight(),v))
    {RestoreRml();return false;}
    ApplyRml();auto pos=GetPosition();Move(*this,pos.x,pos.y);pos=GetPosition();
    ShopInfo info;RmlCounts(info.sell,info.buy,info.wishes,info.selected,info.exhibition);
    auto& store=CPrivateStore::GetInstance();info.opened=store.IsOpened();info.focus=edit->IsFocus();
    Shop(v,Owner,m_rml,pos,m_iTab,info,store.GetTitle());
    for(int i=0;i<c_iMaxSlotCount;++i)
    {
        auto& sell=m_SellSlots[i];auto& buy=m_BuySlots[i];
        const bool selling=m_iTab==TAB_SELL;
        const bool filled=selling?sell.GetIcon()!=nullptr:buy.GetIcon()!=nullptr;
        Slot(v,i,filled,!selling&&filled&&buy.IsSelected(),!selling&&filled&&buy.IsExhibition(),
            m_rml.over&&m_rml.hover==SlotBase+i);
    }
    if(!Render(v)){RestoreRml();return false;}
    if(!info.opened)edit->Draw();
    return true;
}
void CPrivateStoreDlg::ProcessRmlSlots(UINT msg,WPARAM wp,LPARAM lp)
{
    // Keep the original icon/drag commands and model validation.
    for(int i=0;i<c_iMaxSlotCount;++i)
    {
        if(m_iTab==TAB_SELL)
        {
            if(m_SellSlots[i].Process(msg,wp,lp))return;
        }
        else if(m_BuySlots[i].Process(msg,wp,lp))
        {
            if(msg==WM_LBUTTONDOWN&&m_BuySlots[i].GetIcon())m_BuySlots[i].SetSelected();
            return;
        }
    }
}
unsigned CPrivateStoreDlg::ProcessRml(UINT msg,WPARAM wp,LPARAM lp)
{
    using namespace LunaRmlVending;
    auto* edit=Editor(*this,IID_EDITBOX);const bool opened=CPrivateStore::GetInstance().IsOpened();
    if(KeyMessage(msg))return !opened&&EditKey(edit,msg,wp,lp)?msg:0;
    if(!MouseMessage(msg))return 0;
    POINT mouse;if(!MousePoint(msg,lp,mouse))return 0;
    const auto pos=GetPosition();const bool inside=IsInside(mouse.x,mouse.y);
    const int hit=inside?ShopHit(Owner,m_iTab,mouse.x-pos.x,mouse.y-pos.y):None;
    if(DragMessage(*this,m_rml,msg,wp,mouse))return msg;
    if(msg==WM_LBUTTONDOWN)
    {
        ResetRmlClicks();BeginClick(*this,m_rml,hit,mouse);
        if(hit!=Name||opened)Blur(edit);
        if(!inside)return 0;
        if(hit==Name&&!opened)EditDown(edit,msg,wp,lp);
        else if(hit>=SlotBase)ProcessRmlSlots(msg,wp,lp);
        return msg;
    }
    if(msg==WM_LBUTTONUP)
    {
        const int down=m_rml.pressed;m_rml.pressed=None;
        if(down>=SlotBase)ProcessRmlSlots(msg,wp,lp);
        ResetRmlClicks();
        if(inside&&down==hit)
        {
            int sell,buy,wishes;bool selected,exhibition;RmlCounts(sell,buy,wishes,selected,exhibition);
            if(!OwnerEnabled(hit,opened,sell>0||buy>0,selected))return msg;
            if(hit==Close)OnLButtonUp(IID_BTN_CLOSE,wp,lp);
            else if(hit==Sale||hit==Buy)SelectRmlTab(hit==Sale?TAB_SELL:TAB_BUY);
            else if(hit==Toggle)OnLButtonUp(opened?IID_BTN_STOP:IID_BTN_START,wp,lp);
            else if(hit==Offline)OnLButtonUp(IID_BTN_OFFLINE,wp,lp);
            else if(hit==Order&&m_iTab==TAB_BUY)OnLButtonUp(IID_BTN_ADD_BUYLIST,wp,lp);
        }
        return inside||down!=None?msg:0;
    }
    if(inside&&hit>=SlotBase&&msg!=WM_MOUSEWHEEL)ProcessRmlSlots(msg,wp,lp);
    return inside?msg:0;
}
void CPrivateStoreDlg::UpdateRml(POINT mouse)
{
    using namespace LunaRmlVending;
    if(!Active()||!Held())ResetRmlClicks();
    UpdatePointer(*this,m_rml,mouse);
    const bool opened=CPrivateStore::GetInstance().IsOpened();
    auto* edit=Editor(*this,IID_EDITBOX);
    if(!Active()||opened||(Held()&&!m_rml.over&&m_rml.pressed==None))Blur(edit);
    if(m_rml.over)
    {
        const auto p=GetPosition();m_rml.hover=ShopHit(Owner,m_iTab,mouse.x-p.x,mouse.y-p.y);
        if(m_rml.hover==Offline&&opened)
            CToolTipMgr::GetInstance().RegToolTip(mouse.x,mouse.y+18,"Keep vending while disconnected.");
        else if(m_rml.hover==Name&&opened)
            CToolTipMgr::GetInstance().RegToolTip(mouse.x,mouse.y+18,CPrivateStore::GetInstance().GetTitle());
    }
    for(int i=0;i<c_iMaxSlotCount;++i)
    {
        if(m_iTab==TAB_SELL)m_SellSlots[i].Update(mouse);else m_BuySlots[i].Update(mouse);
    }
    Commands(*this);
}
