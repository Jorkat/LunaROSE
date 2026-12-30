#include "stdafx.h"
#include "CStoreDLG.h"
#include "../RmlUi/LunaRmlShop.h"
#include "../../CApplication.h"
#include "TCommand.h"
#include "DealDlg.h"
#include "../it_mgr.h"
#include "../CTDrawImpl.h"
#include "../IO_ImageRes.h"
#include "../TypeResource.h"
#include "../CTooltipMgr.h"

#include "../Command/CTCmdNumberInput.h"
#include "../Command/uicommand.h"
#include "../Command/dragcommand.h"

#include "../../Network/CNetwork.h"
#include "../../Common/IO_STB.h"
#include "../../System/CGame.h"
#include "../../gamecommon/item.h"
#include "../../gamedata/Cstore.h"
#include "../cdragitem.h"
#include "../icon/ciconitem.h"

#include "TRadioButton.h"
#include "TRadioBox.h"


#define ITEM_START_POS_X		8
#define ITEM_START_POS_Y		66
#define ITEM_WIDTH				33
#define ITEM_HEIGHT				33

#define WEIGHT_INFO_X			80
#define WEIGHT_INFO_Y			172
#define WEIGHT_INFO_WIDTH		82
#define WEIGHT_INFO_HEIGHT		16
#define GOLD_INFO_X				222
#define GOLD_INFO_Y				172
#define GOLD_INFO_WIDTH			82
#define GOLD_INFO_HEIGHT		16



CStoreDLG::CStoreDLG( int iType )
{	
	m_nInvType   = 0;

	POINT ptOffset;

	m_pDragItem = new CDragItem;
	///매매창으로의 이동
	CTCmdNumberInput* pNumberCmd = new CTCmdAddItem2DealFromStore;
	CTCmdOpenNumberInputDlg* pOpenCmd = new CTCmdOpenNumberInputDlg;
	pOpenCmd->SetCommand( pNumberCmd );
	m_pDragItem->AddTarget( DLG_TYPE_DEAL, pOpenCmd );
	///인벤토리로 이동
	pNumberCmd = new CTCmdBuyItem;
	pOpenCmd = new CTCmdOpenNumberInputDlg;
	pOpenCmd->SetCommand( pNumberCmd );
	m_pDragItem->AddTarget( DLG_TYPE_ITEM, pOpenCmd );

	///개인상점으로의 이동 = Wish List에 추가
	CTCommand* pCmd = new CTCmdDragItem2WishList;
	m_pDragItem->AddTarget( DLG_TYPE_PRIVATESTORE, pCmd );

	for( int i = 0; i < MAX_INV_TYPE; ++i )
	{
		for( int j = 0; j < c_iSlotCountPerTab; ++j )
		{
			ptOffset.x = 11 + ( (j%8) * (m_Slots[i][j].GetWidth() + 1) );
			ptOffset.y = 51 + ( (j/8) * (m_Slots[i][j].GetHeight() + 1) );
			m_Slots[i][j].SetOffset( ptOffset );
			m_Slots[i][j].SetParent( iType );
			m_Slots[i][j].SetDragAvailable();
			m_Slots[i][j].SetDragItem( m_pDragItem );
		}
	}

	SetDialogType( iType );


	m_pCmdNumberInput		= new CTCmdAddItem2DealFromStore;
	m_pCmdOpenNumberInput	= new CTCmdOpenNumberInputDlg;
	m_pCmdOpenNumberInput->SetCommand( m_pCmdNumberInput );
}

CStoreDLG::~CStoreDLG()
{
	SAFE_DELETE( m_pDragItem );
	SAFE_DELETE( m_pCmdNumberInput );
	SAFE_DELETE( m_pCmdOpenNumberInput );
}


void CStoreDLG::Draw()
{
	if(!IsVision()) return ;
    if (DrawRml())
    {
        for (int i=0; i<c_iSlotCountPerTab; ++i)
            m_Slots[m_nInvType][i].Draw();
        return;
    }
	CTDialog::Draw();

	for( int iSlot = 0; iSlot < c_iSlotCountPerTab; ++iSlot )
		m_Slots[ m_nInvType ][iSlot].Draw();
}

unsigned int CStoreDLG::Process( UINT uiMsg, WPARAM wParam, LPARAM lParam )
{
	if(!IsVision()) return 0;
    if (m_rmlActive)
    {
        if (LunaRmlDx9::IsReady() && LunaRmlShop::Fits(::getScreenWidth(),::getScreenHeight()))
            return ProcessRml(uiMsg,wParam,lParam);
        RestoreRml();
    }
	
	unsigned iProcID = 0;
	if( iProcID = CTDialog::Process(uiMsg,wParam,lParam)) 
	{
		for( int iSlot = 0; iSlot < c_iSlotCountPerTab; ++iSlot )
		{
			if( m_Slots[ m_nInvType ][iSlot].Process( uiMsg, wParam, lParam ) )
				return uiMsg;
		}
		
		switch(uiMsg)
		{
		case WM_LBUTTONUP:
			On_LButtonUP( iProcID, wParam, lParam );
			break;
		default:
			break;

		}
		return uiMsg;
	}
	return 0;
}
bool CStoreDLG::On_LButtonUP( unsigned iProcID, WPARAM wParam , LPARAM lParam )
{
	switch( iProcID )
	{
	case IID_BTN_CLOSE:
		g_itMGR.Close_store();
		break;
	case IID_BTN_TAB1:
		m_nInvType = 0;
		UpdateSlotPosition( m_nInvType );
		break;
	case IID_BTN_TAB2:
		m_nInvType = 1;
		UpdateSlotPosition( m_nInvType );
		break;
	case IID_BTN_TAB3:
		m_nInvType = 2;
		UpdateSlotPosition( m_nInvType );
		break;
	case IID_BTN_TAB4:
		m_nInvType = 3;
		UpdateSlotPosition( m_nInvType );
	default:
		break;
	}
	return false;
}


void CStoreDLG::SetEnableTabButton( int iInvType, bool bEnable )
{
	if( iInvType < 0 || iInvType >= MAX_INV_TYPE )
		return;

	unsigned int iID = 0;
	switch( iInvType )
	{
	case 0: iID = IID_BTN_TAB1; break;
	case 1: iID = IID_BTN_TAB2; break;
	case 2: iID = IID_BTN_TAB3; break;
	case 3: iID = IID_BTN_TAB4; break;
	default:
		return;
	}
	SetEnableChild( iID, bEnable );

}

void CStoreDLG::SetTabButtonText( short iIndex, const char* szText )
{
	unsigned int iID = 0;
	
	switch( iIndex )
	{
	case 0: iID = IID_BTN_TAB1; break;
	case 1: iID = IID_BTN_TAB2; break;
	case 2: iID = IID_BTN_TAB3; break;
	case 3: iID = IID_BTN_TAB4; break;
	default:
		return;
	}

	CWinCtrl* pCtrl = Find( iID );
	if( pCtrl && pCtrl->GetControlType() == CTRL_RADIOBUTTON )
	{
		CTRadioButton* pBtn = (CTRadioButton*)pCtrl;
		pBtn->SetText( (char*)szText );
	}
}

void CStoreDLG::Show()
{
	CTDialog::Show();
	/////Tab1 활성화, 나머지 False;
	CWinCtrl* pCtrl = Find( IID_RADIOBOX );

	m_nInvType = 0;	
	if( pCtrl && pCtrl->GetControlType() == CTRL_RADIOBOX )
	{
		CTRadioBox* pRadioBox = (CTRadioBox*)pCtrl;
		pRadioBox->SetPressedButton( IID_BTN_TAB1 );
	}

	CStore& StoreModel = CStore::GetInstance();

	for( int i = 0 ; i < 4; ++i )
	{
		if( StoreModel.GetTabName(i).empty() )
		{
			SetEnableTabButton( i, false );	
			SetTabButtonText(i, NULL );
		}
		else
		{
			SetEnableTabButton( i, true );	
			SetTabButtonText(i, StoreModel.GetTabName(i).c_str());
		}
	}
	

	
    if (StoreModel.GetTabName(m_nInvType).empty())
        for (int i=0; i<4; ++i)
            if (!StoreModel.GetTabName(i).empty()) { SelectRmlTab(i); break; }
	UpdateSlotPosition( m_nInvType );
}

void CStoreDLG::Hide()
{
    RestoreRml();
    CTDialog::Hide();
}

void CStoreDLG::MoveWindow( POINT pt )
{
	CTDialog::MoveWindow( pt );
	UpdateSlotPosition( m_nInvType );
}

void CStoreDLG::UpdateSlotPosition( int iType )
{
	for( int iSlot = 0; iSlot < c_iSlotCountPerTab; ++iSlot )
		m_Slots[ iType ][ iSlot ].MoveWindow( m_sPosition );
}
void CStoreDLG::Update( POINT ptMouse )
{
	if(!IsVision() ) return;
    if (m_rmlActive && (!LunaRmlDx9::IsReady() || !LunaRmlShop::Fits(::getScreenWidth(),::getScreenHeight())))
        RestoreRml();
    if (m_rmlActive) UpdateRml(ptMouse);
    else
    {
	CTDialog::Update( ptMouse );
		
	for( int iSlot = 0; iSlot < c_iSlotCountPerTab; ++iSlot )
		m_Slots[ m_nInvType ][iSlot].Update( ptMouse );



	if( CTDialog* pDlg = CTDialog::GetProcessMouseOverDialog() )
	{
		if( pDlg == (CTDialog*)this )
		{
			CTRadioButton* pBtn = NULL;	
			CWinCtrl* pCtrl = NULL;
			if( pCtrl = Find( IID_BTN_TAB1 ) )
			{
				pBtn = (CTRadioButton*)pCtrl;
				CSinglelineString& text = pBtn->GetText();
				if( text.is_ellipsis() && pBtn->IsInside( ptMouse.x, ptMouse.y ) )
					CToolTipMgr::GetInstance().RegToolTip( pBtn->GetPosition().x - 10, pBtn->GetPosition().y - 18, text.get_string() );
			}
			
			if( pCtrl = Find( IID_BTN_TAB2 ) )
			{
				pBtn = (CTRadioButton*)pCtrl;
				CSinglelineString& text = pBtn->GetText();
				if( text.is_ellipsis() && pBtn->IsInside( ptMouse.x, ptMouse.y ) )
					CToolTipMgr::GetInstance().RegToolTip( pBtn->GetPosition().x - 10, pBtn->GetPosition().y - 18, text.get_string() );
			}
			
			if( pCtrl = Find( IID_BTN_TAB3 ) )
			{
				pBtn = (CTRadioButton*)pCtrl;
				CSinglelineString& text = pBtn->GetText();
				if( text.is_ellipsis() && pBtn->IsInside( ptMouse.x, ptMouse.y ) )
					CToolTipMgr::GetInstance().RegToolTip( pBtn->GetPosition().x - 10, pBtn->GetPosition().y - 18, text.get_string() );
			}
			
			if( pCtrl = Find( IID_BTN_TAB4 ) )
			{
				pBtn = (CTRadioButton*)pCtrl;
				CSinglelineString& text = pBtn->GetText();
				if( text.is_ellipsis() && pBtn->IsInside( ptMouse.x, ptMouse.y ) )
					CToolTipMgr::GetInstance().RegToolTip( pBtn->GetPosition().x - 10, pBtn->GetPosition().y - 18, text.get_string() );
			}
		}
	}
	



    }

	CObjCHAR* pObjChar = g_pObjMGR->Get_CharOBJ( CStore::GetInstance().GetNpcObjIndex(), false );

	///Object가 없거나 거리가 일정이상이면 닫아버려라.
	if( pObjChar == NULL || !g_pAVATAR )
		g_itMGR.Close_store();
	else if( g_pAVATAR->Get_DISTANCE( pObjChar ) >= 1000 )
		g_itMGR.Close_store();
}

int	 CStoreDLG::IsInValidShow()
{
	if( g_pAVATAR && g_pAVATAR->Get_HP() <= 0 )
		return 99;

	if( g_itMGR.IsDlgOpened( DLG_TYPE_DEAL ) )
		return DLG_TYPE_DEAL;

	if( g_itMGR.IsDlgOpened( DLG_TYPE_EXCHANGE ) )
		return DLG_TYPE_EXCHANGE;

//	if( g_itMGR.IsDlgOpened( DLG_TYPE_QUERY )) // 상점은 Query창에서 불려진다.
//		return DLG_TYPE_QUERY;

	if( g_itMGR.IsDlgOpened( DLG_TYPE_MAKE ))
		return DLG_TYPE_MAKE;

	return 0;
}

void CStoreDLG::Update( CObservable* pObservable, CTObject* pObj )
{
	assert( pObservable );
	if( pObj == NULL )
	{
		assert( pObj && "Invalide Update Argument @CStoreDLG::Update()" );
		return;
	}

	CItem* pItem = (CItem*)pObj;

	int iTab  = pItem->GetIndex() / c_iSlotCountPerTab;
	int iSlot = pItem->GetIndex() % c_iSlotCountPerTab;
	CIcon* pIcon = m_Slots[iTab][iSlot].GetIcon();

	if( pItem->IsEmpty() ) //삭제, 같은 Index를 찾아서 지워라
	{
		if( pIcon )
		{
			CIconItem* pItemIcon = (CIconItem*)pIcon;
			if( pItemIcon->GetIndex() == pItem->GetIndex() )
			{
				m_Slots[iTab][iSlot].DetachIcon();
			}
			else
			{
				assert( 0 && "해당슬롯에 다른 인덱스를 가진 아이콘이 있다 @CStore::Update");
			}
		}
		else
		{
			assert( pIcon && "없는 아이템을 지우려고 한다. @CStoreDLG::Update" );
		}
		
	}
	else///추가
	{
		if( pIcon )
		{
			assert( 0 && "추가할 슬롯에 이미 아이콘이 있다 @CStore::Update") ;
		}
		else
		{
			pIcon = pItem->CreateItemIcon();

			pIcon->SetCommand( m_pCmdOpenNumberInput );

			m_Slots[iTab][iSlot].AttachIcon( pIcon );
		}
	}
}

// Phase 29: Rml shop/exchange shell around the original native CSlot objects.

void CStoreDLG::ResetRmlClicks()
{
    for (int row=0; row<MAX_INV_TYPE; ++row)
        for (int i=0; i<c_iSlotCountPerTab; ++i)
            m_Slots[row][i].ResetClicked();
}

void CStoreDLG::ApplyRml()
{
    using namespace LunaRmlShop;
    if (m_rmlActive) return;
    m_rmlOldWidth=GetWidth();m_rmlOldHeight=GetHeight();
    m_rmlOldPosition=GetPosition();
    ResetRmlClicks();
    m_rmlPressed=m_rmlHover=None;m_rmlMouseOver=false;
    for (int row=0; row<MAX_INV_TYPE; ++row)
        for (int i=0; i<c_iSlotCountPerTab; ++i)
        {
            m_rmlOldSlots[row][i]=m_Slots[row][i].GetOffset();
            const auto p=ShopPoint(i);
            m_Slots[row][i].SetOffset(p.x,p.y);
        }
    m_rmlActive=true;
    SetWidth(Width(false));SetHeight(Height);
    const auto start=Start(false,::getScreenWidth(),::getScreenHeight());
    const POINT offset=GetOffset();
    POINT parent={start.x-offset.x,start.y-offset.y};
    MoveWindow(parent);
}

void CStoreDLG::RestoreRml()
{
    if (!m_rmlActive) return;
    ResetRmlClicks();
    m_rmlPressed=m_rmlHover=LunaRmlShop::None;m_rmlMouseOver=false;
    m_rmlActive=false;
    SetWidth(m_rmlOldWidth);SetHeight(m_rmlOldHeight);
    for (int row=0; row<MAX_INV_TYPE; ++row)
        for (int i=0; i<c_iSlotCountPerTab; ++i)
            m_Slots[row][i].SetOffset(m_rmlOldSlots[row][i]);
    const POINT offset=GetOffset();
    POINT parent={m_rmlOldPosition.x-offset.x,m_rmlOldPosition.y-offset.y};
    MoveWindow(parent);
}

void CStoreDLG::MoveRml(int x,int y)
{
    using namespace LunaRmlShop;
    x=Clamp(x,0,int(::getScreenWidth())-Width(false));
    y=Clamp(y,0,int(::getScreenHeight())-Height);
    const POINT pos=GetPosition(),offset=GetOffset();
    if (pos.x==x && pos.y==y) return;
    POINT parent={x-offset.x,y-offset.y};
    MoveWindow(parent);
}

unsigned CStoreDLG::RmlTabMask()
{
    unsigned mask=0;
    for(int i=0;i<LunaRmlShop::Tabs;++i)
        if(!CStore::GetInstance().GetTabName(i).empty()) mask|=1u<<i;
    return mask;
}

void CStoreDLG::SelectRmlTab(int tab)
{
    if(tab<0||tab>=LunaRmlShop::Tabs||!(RmlTabMask()&(1u<<tab))) return;
    ResetRmlClicks();
    On_LButtonUP(IID_BTN_TAB1+tab,0,0);
    CWinCtrl* ctrl=Find(IID_RADIOBOX);
    if(ctrl&&ctrl->GetControlType()==CTRL_RADIOBOX)
        static_cast<CTRadioBox*>(ctrl)->SetPressedButton(IID_BTN_TAB1+tab);
}

bool CStoreDLG::DrawRml()
{
    using namespace LunaRmlShop;
    static_assert(c_iSlotCountPerTab==ShopSlots,"Update shop slot mapping");
    static_assert(MAX_INV_TYPE==Tabs,"Update shop tab mapping");
    const int sw=::getScreenWidth(),sh=::getScreenHeight();
    View view;
    if(!g_pAVATAR||!EnsurePair(false,sw,sh,view))
    {
        RestoreRml();
        return false;
    }
    ApplyRml();
    POINT pos=GetPosition();
    MoveRml(pos.x,pos.y);
    pos=GetPosition();
    Position(view,pos.x,pos.y,false,m_rmlHover,m_rmlPressed);

    CObjCHAR* npc=g_pObjMGR->Get_CharOBJ(CStore::GetInstance().GetNpcObjIndex(),false);
    Merchant(view,npc?npc->Get_NAME():nullptr);
    const unsigned mask=RmlTabMask();
    for(int i=0;i<Tabs;++i)
    {
        auto* e=view.Get(Id("tab_",i));
        const bool available=(mask&(1u<<i))!=0;
        LunaRmlShop::Show(e,available);
        if(available)
        {
            Text(e,Escape(CStore::GetInstance().GetTabName(i).c_str()));
            Button(e,TabBox(i,mask),TabFirst+i,m_rmlHover,m_rmlPressed,m_nInvType==i);
        }
    }

    for (int i=0; i<c_iSlotCountPerTab; ++i)
        {
            auto& slot=m_Slots[m_nInvType][i];
            const POINT actual=slot.GetPosition();
            Slot(view.Get(Id("slot_",i)),
                actual.x-pos.x,actual.y-pos.y,slot.GetIcon()!=nullptr,
                m_rmlMouseOver&&slot.IsInside(m_rmlMouse.x,m_rmlMouse.y));
        }

    // Flush legacy sprites, draw the new shell, then Draw() paints the real icons.
    if(!::flushSprite()||!LunaRmlDx9::RenderContext(view.context,sw,sh))
    {
        RestoreRml();
        return false;
    }
    return true;
}

void CStoreDLG::ProcessRmlSlots(UINT uiMsg,WPARAM wParam,LPARAM lParam)
{
    for (int i=0; i<c_iSlotCountPerTab; ++i)
        if (m_Slots[m_nInvType][i].Process(uiMsg,wParam,lParam)) return;
}

unsigned CStoreDLG::ProcessRml(UINT uiMsg,WPARAM wParam,LPARAM lParam)
{
    using namespace LunaRmlShop;
    switch(uiMsg)
    {
    case WM_MOUSEMOVE:case WM_LBUTTONDOWN:case WM_LBUTTONUP:
    case WM_LBUTTONDBLCLK:case WM_RBUTTONDOWN:case WM_RBUTTONUP:
    case WM_RBUTTONDBLCLK:case WM_MBUTTONDOWN:case WM_MBUTTONUP:
    case WM_MBUTTONDBLCLK:case WM_MOUSEWHEEL:break;
    default:return 0;
    }
    POINT mouse={static_cast<short>(LOWORD(lParam)),static_cast<short>(HIWORD(lParam))};
    if(uiMsg==WM_MOUSEWHEEL && (!g_pCApp || !ScreenToClient(g_pCApp->GetHWND(),&mouse))) return 0;
    const POINT pos=GetPosition();
    const bool inside=IsInside(mouse.x,mouse.y);
    const int action=inside?Action(false,mouse.x-pos.x,mouse.y-pos.y,RmlTabMask()):None;
    if(uiMsg==WM_MOUSEMOVE && m_rmlPressed==Drag)
    {
        if(wParam&MK_LBUTTON) MoveRml(mouse.x-m_rmlDragOffset.x,mouse.y-m_rmlDragOffset.y);
        else m_rmlPressed=None;
        return uiMsg;
    }
    if(uiMsg==WM_LBUTTONDOWN)
    {
        ResetRmlClicks();m_rmlPressed=action;
        if(!inside) return 0;
        if(action==Drag) m_rmlDragOffset={mouse.x-pos.x,mouse.y-pos.y};
        else if(action==None) ProcessRmlSlots(uiMsg,wParam,lParam);
        return uiMsg;
    }
    if(uiMsg==WM_LBUTTONUP)
    {
        const int pressed=m_rmlPressed;m_rmlPressed=None;
        if(inside&&pressed==None) ProcessRmlSlots(uiMsg,wParam,lParam);
        ResetRmlClicks();
        if(inside&&pressed==action)
        {
            if(action==Close) g_itMGR.Close_store();
            else if(action>=TabFirst&&action<TabFirst+Tabs) SelectRmlTab(action-TabFirst);
        }
        return inside||pressed!=None?uiMsg:0;
    }
    if(inside&&action==None&&uiMsg!=WM_MOUSEWHEEL) ProcessRmlSlots(uiMsg,wParam,lParam);
    return inside?uiMsg:0;
}

void CStoreDLG::UpdateRml(POINT mouse)
{
    using namespace LunaRmlShop;
    const bool active=g_pCApp&&g_pCApp->IsActive();
    if(!active||!(GetAsyncKeyState(VK_LBUTTON)&0x8000))
    {
        ResetRmlClicks();m_rmlPressed=None;
    }
    if(active&&m_rmlPressed==Drag)
        MoveRml(mouse.x-m_rmlDragOffset.x,mouse.y-m_rmlDragOffset.y);
    const auto* top=CTDialog::GetProcessMouseOverDialog();
    m_rmlMouse=mouse;
    m_rmlMouseOver=active&&IsInside(mouse.x,mouse.y)&&(!top||top==this);
    m_rmlHover=None;
    if(m_rmlMouseOver)
    {
        CTDialog::SetProcessMouseOverDialog(this);
        CWinCtrl::SetProcessMouseOver(true);
        const POINT pos=GetPosition();
        m_rmlHover=Action(false,mouse.x-pos.x,mouse.y-pos.y,RmlTabMask());

        if(m_rmlHover>=TabFirst&&m_rmlHover<TabFirst+Tabs)
        {
            const int tab=m_rmlHover-TabFirst;
            const auto box=TabBox(tab,RmlTabMask());
            auto& text=CStore::GetInstance().GetTabName(tab);
            if(static_cast<int>(text.size())*8>box.w-8)
                CToolTipMgr::GetInstance().RegToolTip(pos.x+box.x,pos.y+box.y-18,text.c_str());
        }
    }
    for (int i=0; i<c_iSlotCountPerTab; ++i)
        m_Slots[m_nInvType][i].Update(mouse);
    // Keep the command queue used by the original dialog alive.
    if(CTCommand* command=GetTCommand())
    {
        if(command->Exec(this)) delete command;
        else if(command->IsWaitExecSucceed()) Push_Front_Cmd(command);
        else Push_Back_Cmd(command);
    }
}
