
#include "StdAfx.h"
#include "DealDLG.h"
#include "../RmlUi/LunaRmlShop.h"
#include "../../CApplication.h"
#include "TCommand.h"
#include "CMsgBox.h"
#include "../it_mgr.h"
#include "../TypeResource.h"
#include "../InterfaceType.h"
#include "../CTDrawImpl.h"
#include "../IO_ImageRes.h"
#include "../CDragItem.h"
#include "../icon/ciconitem.h"
#include "../../Object.h"

#include "../../System/CGame.h"
#include "../../gamecommon/iconcommand.h"
#include "../../gamecommon/item.h"
#include "../../gamedata/event/cteventdeal.h"
#include "../../gamedata/cstore.h"
#include "../../misc/gameutil.h"


#include "../../../TGameCtrl/ResourceMgr.h"


#define DS_CAPTION_SX	31
#define DS_CAPTION_SY	11

#define DS_TEXT_1X		29
#define DS_TEXT_1Y		46
#define DS_TEXT_2X		140
#define DS_TEXT_2Y		46
#define DS_TEXT_WIDTH	96
#define DS_TEXT_HEIGHT	17

#define DS_B_SX			24				/// 구입 슬롯 시작위치
#define DS_B_SY			64
#define DS_S_SX			139				/// 판매 슬롯 시작위치
#define DS_S_SY			64

#define DS_WIDTH		33				/// 슬롯 가로 크기
#define DS_HEIGHT		33				/// 슬롯 세로 크기

#define DS_COST_BX		48				/// 구입총액
#define DS_COST_BY		165			
#define DS_COST_SX		163				/// 판매총액
#define DS_COST_SY		165			

#define DS_DIGIT_WIDTH	73
#define DS_DIGIT_HEIGHT	17



CDealDLG::CDealDLG( int iType )
{	
	m_pCmdRemoveItemFromBuyList		= NULL;
	m_pCmdRemoveItemFromSellList	= NULL;

	m_pBuyDragItem  = new CDragItem;
	m_pSellDragItem = new CDragItem;

	CTCommand* pCmd = NULL;

	pCmd = new CTCmdRemoveItemInBuyList;
	m_pBuyDragItem->AddTarget( iType, NULL ); 
	m_pBuyDragItem->AddTarget( CDragItem::TARGET_ALL, pCmd );

	pCmd = new CTCmdRemoveItemInSellList;
	m_pSellDragItem->AddTarget( iType, NULL );
	m_pSellDragItem->AddTarget( CDragItem::TARGET_ALL, pCmd );

	POINT ptOffset;

	for( int iSlot = 0; iSlot < TOTAL_DEAL_INVENTORY; ++iSlot )
	{
		m_Slots[DEAL_SELL ][iSlot].SetWidth( 40 );
		m_Slots[DEAL_SELL ][iSlot].SetHeight( 40 );

		ptOffset.x = 10  + ( iSlot % 5 ) * ( m_Slots[DEAL_SELL ][iSlot].GetWidth() + 1 );
		ptOffset.y = 183  + ( iSlot / 5 ) * ( m_Slots[DEAL_SELL ][iSlot].GetHeight() + 1 );
	
		m_Slots[DEAL_SELL ][iSlot].SetOffset( ptOffset );
		m_Slots[DEAL_SELL ][iSlot].SetParent( iType );
		m_Slots[DEAL_SELL ][iSlot].SetDragAvailable();
		m_Slots[DEAL_SELL ][iSlot].SetDragItem( m_pSellDragItem );
	}

	for( int iSlot = 0; iSlot < TOTAL_DEAL_INVENTORY; ++iSlot )
	{
		m_Slots[DEAL_BUY][iSlot].SetWidth( 40 );
		m_Slots[DEAL_BUY][iSlot].SetHeight( 40 );
		ptOffset.x = 10 + ( iSlot % 5 ) * ( m_Slots[DEAL_BUY][iSlot].GetWidth() + 1 ) ;
		ptOffset.y = 52 + ( iSlot / 5 ) * ( m_Slots[DEAL_BUY][iSlot].GetHeight() + 1 );
		m_Slots[DEAL_BUY][iSlot].SetOffset( ptOffset );
		m_Slots[DEAL_BUY][iSlot].SetParent( iType );
		m_Slots[DEAL_BUY][iSlot].SetDragAvailable();
		m_Slots[DEAL_BUY][iSlot].SetDragItem( m_pBuyDragItem );
	}
}

CDealDLG::~CDealDLG()
{
	SAFE_DELETE( m_pCmdRemoveItemFromBuyList );
	SAFE_DELETE( m_pCmdRemoveItemFromSellList );
	SAFE_DELETE( m_pBuyDragItem );
	SAFE_DELETE( m_pSellDragItem );
}

void CDealDLG::Update( CObservable* pObservable, CTObject* pObj )
{
	assert( pObservable );
	if( pObj && strcmp( pObj->toString(), "CTEventDeal") == 0 )
	{

		CTEventDeal*	pEvent			= ( CTEventDeal* ) pObj;
		CItemFragment*	pFragmentItem	= pEvent->GetItem();

		CIcon*	pIcon = NULL;

		switch( pEvent->GetID() )
		{
		case CTEventDeal::EID_ADD_BUYITEM:
			{
				if( pFragmentItem == NULL )
				{
					assert( pFragmentItem && "Event has not Item @CTEventDeal::EID_ADD_SELLITEM" );				
					break;
				}

				for( int iSlot = 0 ; iSlot < TOTAL_DEAL_INVENTORY; ++iSlot )
				{
					if( m_Slots[DEAL_BUY][iSlot].GetIcon() == NULL )
					{
						pIcon = pFragmentItem->CreateItemIcon();
						pIcon->SetCommand( m_pCmdRemoveItemFromBuyList );
						m_Slots[DEAL_BUY][iSlot].AttachIcon( pIcon );
						return;
					}
				}
				assert( 0 && "Has not Empty Slot @CDealDLG::Update@EID_ADD_BUYITEM" );
				break;
			}
		case CTEventDeal::EID_ADD_SELLITEM:
			{
				if( pFragmentItem == NULL )
				{
					assert( pFragmentItem && "Event has not Item @CTEventDeal::EID_ADD_SELLITEM" );				
					break;
				}

				for( int iSlot = 0 ; iSlot < TOTAL_DEAL_INVENTORY; ++iSlot )
				{
					if( m_Slots[DEAL_SELL][iSlot].GetIcon() == NULL )
					{
						pIcon = pFragmentItem->CreateItemIcon();
						pIcon->SetCommand( m_pCmdRemoveItemFromSellList );
						m_Slots[DEAL_SELL][iSlot].AttachIcon( pIcon );
						return;
					}
				}
				assert( 0 && "Has not Empty Slot @CDealDLG::Update::EID_ADD_SELLITEM" );
				break;
			}
		case CTEventDeal::EID_REMOVE_BUYITEM:
			{
				if( pFragmentItem == NULL )
				{
					assert( pFragmentItem && "Event has not Item @CTEventDeal::EID_REMOVE_BUYITEM" );				
					break;
				}

				for( int iSlot = 0 ; iSlot < TOTAL_DEAL_INVENTORY ; ++iSlot )
				{
					if( pIcon = m_Slots[DEAL_BUY][iSlot].GetIcon() )
					{
						if( ((CIconItem*)pIcon)->GetCItem() == (CItem*)pFragmentItem )
						{
							m_Slots[DEAL_BUY][iSlot].DetachIcon();
							return;
						}
					}
				}
				assert( 0 && "Trade List에 없는 아이템을 지우려고 합니다 @CDealDlg::Update@EID_REMOVE_BUYITEM" );			
				break;
			}
		case CTEventDeal::EID_REMOVE_SELLITEM:
			{
				if( pFragmentItem == NULL )
				{
					assert( pFragmentItem && "Event has not Item @CTEventDeal::EID_REMOVE_SELLITEM" );				
					break;
				}

				for( int iSlot = 0; iSlot < TOTAL_DEAL_INVENTORY  ; ++iSlot )
				{
					if( pIcon = m_Slots[DEAL_SELL][iSlot].GetIcon() )
					{
						if( ((CIconItem*)pIcon)->GetCItem() == (CItem*)pFragmentItem )
						{
							m_Slots[DEAL_SELL][iSlot].DetachIcon();
							return;
						}
					}
				}
				assert( 0 && "Trade List에 없는 아이템을 지우려고 합니다 @CDealDlg::Update@EID_REMOVE_BUYITEM" );			
			

				break;
			}
		case CTEventDeal::EID_CLEAR:
			{
				for( int i = 0; i < MAX_DEAL_SELLBUY; ++i )
					for( int iSlot = 0; iSlot < TOTAL_DEAL_INVENTORY; ++iSlot )
						m_Slots[i][iSlot].DetachIcon();
			
				break;
			}
		default:
			assert( 0 && "Event Type is Invalid @CDealDlg::Update" );
			break;
		}
	}
	else
	{
		assert( 0 && "Event is NULL or Invalid Type @CDealDlg::Update" );
	}
}

void CDealDLG::MoveWindow( POINT pt )
{
	CTDialog::MoveWindow( pt );
	for( int i = 0; i < MAX_DEAL_SELLBUY; ++i )
		for( int iSlot = 0; iSlot < TOTAL_DEAL_INVENTORY; ++iSlot )
			m_Slots[i][iSlot].MoveWindow( m_sPosition );
}

void CDealDLG::Update(POINT ptMouse)
{
	if( !IsVision() ) return;
    if (m_rmlActive)
    {
        if (LunaRmlDx9::IsReady() && LunaRmlShop::Fits(::getScreenWidth(),::getScreenHeight()))
        {
            UpdateRml(ptMouse);
            return;
        }
        RestoreRml();
    }
	CTDialog::Update( ptMouse );
	for( int i = 0; i < MAX_DEAL_SELLBUY; ++i )
		for( int iSlot = 0; iSlot < TOTAL_DEAL_INVENTORY; ++iSlot )
			m_Slots[i][iSlot].Update( ptMouse );
}

void CDealDLG::Draw()
{
	if(!IsVision()) return ;
    if (DrawRml())
    {
        for (int row=0; row<MAX_DEAL_SELLBUY; ++row)
        for (int i=0; i<TOTAL_DEAL_INVENTORY; ++i)
            m_Slots[row][i].Draw();
        return;
    }
	CTDialog::Draw();

	for( int i = 0; i < MAX_DEAL_SELLBUY; ++i )
		for( int iSlot = 0; iSlot < TOTAL_DEAL_INVENTORY; ++iSlot )
			m_Slots[i][iSlot].Draw();


	D3DXMATRIX mat;	
	D3DXMatrixTranslation( &mat, (float)m_sPosition.x, (float)m_sPosition.y,0.0f);
	::setTransformSprite( mat );
	
	__int64	Price;
	//총구입가 
	Price = CDealData::GetInstance().GetTotal_BUY();

	const int money_buffer_size = 64;
	char money_buffer[money_buffer_size];
	CGameUtil::ConvertMoney2String( Price, money_buffer, money_buffer_size );
	::drawFontf( g_GameDATA.m_hFONT[ FONT_NORMAL ], true, 39, 139, g_dwWHITE, "%s", money_buffer );
	
	//총판매가 
	Price = CDealData::GetInstance().GetTotal_SELL();
	CGameUtil::ConvertMoney2String( Price, money_buffer, money_buffer_size );
	::drawFontf( g_GameDATA.m_hFONT[ FONT_NORMAL ], true, 39, 272, g_dwWHITE, "%s", money_buffer ); 


	if( CStore::GetInstance().IsUnionStore() )
		g_DrawImpl.Draw( m_sPosition.x + 12, m_sPosition.y + 135, IMAGE_RES_STATE_ICON, UNION_MARK( CStore::GetInstance().GetUnionNo() ) );
}

void CDealDLG::Hide()
{
    RestoreRml();
	CTDialog::Hide();
	CDealData::GetInstance().ClearTradeList();
}

unsigned int CDealDLG::Process(UINT uiMsg,WPARAM wParam,LPARAM lParam)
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
		for( int i = 0; i < MAX_DEAL_SELLBUY; ++i )
		{
			for( int iSlot = 0; iSlot < TOTAL_DEAL_INVENTORY; ++iSlot )
			{
				if( m_Slots[i][iSlot].Process( uiMsg, wParam, lParam ) )
					return uiMsg;
			}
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


bool CDealDLG::On_LButtonUP( unsigned iProcID, WPARAM wParam, LPARAM lParam )
{
	switch(iProcID)
	{
	case DEAL_BTN_CLOSE:
		g_itMGR.Close_store();
		return true;
	case DEAL_BTN_OK:
		CDealData::GetInstance().SendTradeReq();
		return true;
	default:
		break;
	}

	return false;
}



// Phase 29: Rml shop/exchange shell around the original native CSlot objects.

void CDealDLG::ResetRmlClicks()
{
    for (int row=0; row<MAX_DEAL_SELLBUY; ++row)
        for (int i=0; i<TOTAL_DEAL_INVENTORY; ++i)
            m_Slots[row][i].ResetClicked();
}

void CDealDLG::ApplyRml()
{
    using namespace LunaRmlShop;
    if (m_rmlActive) return;
    m_rmlOldWidth=GetWidth();m_rmlOldHeight=GetHeight();
    m_rmlOldPosition=GetPosition();
    ResetRmlClicks();
    m_rmlPressed=m_rmlHover=None;m_rmlMouseOver=false;
    for (int row=0; row<MAX_DEAL_SELLBUY; ++row)
        for (int i=0; i<TOTAL_DEAL_INVENTORY; ++i)
        {
            m_rmlOldSlots[row][i]=m_Slots[row][i].GetOffset();
            const auto p=DealPoint(row==DEAL_BUY,i);
            m_Slots[row][i].SetOffset(p.x,p.y);
        }
    m_rmlActive=true;
    SetWidth(Width(true));SetHeight(Height);
    const auto start=Start(true,::getScreenWidth(),::getScreenHeight());
    const POINT offset=GetOffset();
    POINT parent={start.x-offset.x,start.y-offset.y};
    MoveWindow(parent);
}

void CDealDLG::RestoreRml()
{
    if (!m_rmlActive) return;
    ResetRmlClicks();
    m_rmlPressed=m_rmlHover=LunaRmlShop::None;m_rmlMouseOver=false;
    m_rmlActive=false;
    SetWidth(m_rmlOldWidth);SetHeight(m_rmlOldHeight);
    for (int row=0; row<MAX_DEAL_SELLBUY; ++row)
        for (int i=0; i<TOTAL_DEAL_INVENTORY; ++i)
            m_Slots[row][i].SetOffset(m_rmlOldSlots[row][i]);
    const POINT offset=GetOffset();
    POINT parent={m_rmlOldPosition.x-offset.x,m_rmlOldPosition.y-offset.y};
    MoveWindow(parent);
}

void CDealDLG::MoveRml(int x,int y)
{
    using namespace LunaRmlShop;
    x=Clamp(x,0,int(::getScreenWidth())-Width(true));
    y=Clamp(y,0,int(::getScreenHeight())-Height);
    const POINT pos=GetPosition(),offset=GetOffset();
    if (pos.x==x && pos.y==y) return;
    POINT parent={x-offset.x,y-offset.y};
    MoveWindow(parent);
}

bool CDealDLG::DrawRml()
{
    using namespace LunaRmlShop;
    static_assert(TOTAL_DEAL_INVENTORY==DealSlots,"Update shop slot mapping");
    static_assert(MAX_DEAL_SELLBUY==2,"Update shop tab mapping");
    const int sw=::getScreenWidth(),sh=::getScreenHeight();
    View view;
    if(!g_pAVATAR||!EnsurePair(true,sw,sh,view))
    {
        RestoreRml();
        return false;
    }
    ApplyRml();
    POINT pos=GetPosition();
    MoveRml(pos.x,pos.y);
    pos=GetPosition();
    Position(view,pos.x,pos.y,true,m_rmlHover,m_rmlPressed);

    auto& trade=CDealData::GetInstance();
    const long long buy=trade.GetTotal_BUY(),sell=trade.GetTotal_SELL();
    const bool unionStore=CStore::GetInstance().IsUnionStore();
    // A union purchase costs points; sales always return Zulie. Never net them.
    const auto balance=Net(buy,sell);
    const auto money=[](long long amount)
    {
        char buffer[64]={};
        CGameUtil::ConvertMoney2String(amount,buffer,sizeof(buffer));
        return std::string(buffer);
    };
    Totals(view,unionStore,money(buy),money(sell),money(balance.amount),balance);
    Button(view.Get("confirm"),ConfirmBox,Confirm,m_rmlHover,m_rmlPressed,false,trade.GetTradeItemCnt()>0);

    for (int row=0; row<MAX_DEAL_SELLBUY; ++row)
        for (int i=0; i<TOTAL_DEAL_INVENTORY; ++i)
        {
            auto& slot=m_Slots[row][i];
            const POINT actual=slot.GetPosition();
            Slot(view.Get(Id(row==DEAL_BUY?"buy_":"sell_",i)),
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

void CDealDLG::ProcessRmlSlots(UINT uiMsg,WPARAM wParam,LPARAM lParam)
{
    for (int row=0; row<MAX_DEAL_SELLBUY; ++row)
        for (int i=0; i<TOTAL_DEAL_INVENTORY; ++i)
        if (m_Slots[row][i].Process(uiMsg,wParam,lParam)) return;
}

unsigned CDealDLG::ProcessRml(UINT uiMsg,WPARAM wParam,LPARAM lParam)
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
    const int action=inside?Action(true,mouse.x-pos.x,mouse.y-pos.y,0):None;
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
            else if(action==Confirm&&CDealData::GetInstance().GetTradeItemCnt()>0) On_LButtonUP(DEAL_BTN_OK,wParam,lParam);
        }
        return inside||pressed!=None?uiMsg:0;
    }
    if(inside&&action==None&&uiMsg!=WM_MOUSEWHEEL) ProcessRmlSlots(uiMsg,wParam,lParam);
    return inside?uiMsg:0;
}

void CDealDLG::UpdateRml(POINT mouse)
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
        m_rmlHover=Action(true,mouse.x-pos.x,mouse.y-pos.y,0);
    }
    for (int row=0; row<MAX_DEAL_SELLBUY; ++row)
        for (int i=0; i<TOTAL_DEAL_INVENTORY; ++i)
        m_Slots[row][i].Update(mouse);
    // Keep the command queue used by the original dialog alive.
    if(CTCommand* command=GetTCommand())
    {
        if(command->Exec(this)) delete command;
        else if(command->IsWaitExecSucceed()) Push_Front_Cmd(command);
        else Push_Back_Cmd(command);
    }
}
