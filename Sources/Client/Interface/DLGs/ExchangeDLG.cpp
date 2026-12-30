#include "stdafx.h"
#include "exchangedlg.h"
#include "../it_mgr.h"
#include "../command/uicommand.h"
#include "../command/dragcommand.h"
#include "../command/ctcmdnumberinput.h"
#include "../CDragItem.h"
#include "../Icon/CIcon.h"
#include "../../game.h"
#include "../../object.h"
#include "../../GameData/CExchange.h"
#include "../../GameData/Event/CTEventExchange.h"
#include "Net_Prototype.h"
#include "../../GameCommon/Item.h"

#include "../../../TGameCtrl/TPushButton.h"
#include "../RmlUi/LunaRmlSocialInput.h"
#include "../../Misc/GameUtil.h"
#include "../../CObjUSER.h"

#define DS_CAPTION_SX	31
#define DS_CAPTION_SY	11

#define DS_TEXT_1X		29
#define DS_TEXT_1Y		46
#define DS_TEXT_2X		140
#define DS_TEXT_2Y		46
#define DS_TEXT_WIDTH	96
#define DS_TEXT_HEIGHT	17

#define DS_S_SX			24				/// 판매 슬롯 시작위치
#define DS_S_SY			64
#define DS_B_SX			139				/// 구입 슬롯 시작위치
#define DS_B_SY			64

#define DS_WIDTH		33				/// 슬롯 가로 크기
#define DS_HEIGHT		33				/// 슬롯 세로 크기

#define DS_COST_BX		48				/// 구입총액
#define DS_COST_BY		168			
#define DS_COST_SX		163				/// 판매총액
#define DS_COST_SY		168			

#define DS_DIGIT_WIDTH	73
#define DS_DIGIT_HEIGHT	17

const int	COLUMN_SPACE	= 2;
const int   ROW_SPACE		= 2;

namespace
{
    // Own the command for the lifetime of the dialog and bind it to a
    // specific trade session, so a delayed number popup cannot edit a later trade.
    class SocialTradeMoneyCommand : public CTCmdNumberInput
    {
        bool m_add;
        DWORD m_session=0;
    public:
        explicit SocialTradeMoneyCommand(bool add):m_add(add){}
        void Arm(DWORD session){m_session=session;}
        bool Exec(CTObject*) override
        {
            auto& data=CExchange::GetInstance();
            if(!data.IsExchange()||data.IsReadyMe()||data.GetSession()!=m_session||m_iNumber<=0)return true;
            const __int64 amount=m_iNumber>CExchange::MoneyLimit()?CExchange::MoneyLimit():m_iNumber;
            data.SetMyTradeMoney(data.GetMyTradeMoney()+(m_add?amount:-amount));
            return true;
        }
    };
}

CExchangeDLG::CExchangeDLG(int iType )
{
	SetDialogType( iType );
	int iSlot = 0;
	POINT ptOffset;
	m_pDragItem = new CDragItem;
	CTCommand* pCmd = new CTCmdRemoveMyItemFromExchange;

	m_pDragItem->AddTarget( iType, NULL );//자기 자신은 아무것도 하지 말것
	m_pDragItem->AddTarget( CDragItem::TARGET_ALL, pCmd );


	for( iSlot = 0; iSlot < TOTAL_EXCHANGE_INVENTORY; ++iSlot )
	{
		m_MySlots[iSlot].SetWidth( 40 );
		m_MySlots[iSlot].SetHeight( 40 );

		ptOffset.x = 10  + ( iSlot % 5 ) * ( m_MySlots[iSlot].GetWidth() + 1 );
		ptOffset.y = 52  + ( iSlot / 5 ) * ( m_MySlots[iSlot].GetHeight() + 1 );

		m_MySlots[iSlot].SetOffset( ptOffset );
		m_MySlots[iSlot].SetParent( iType );
		m_MySlots[iSlot].SetDragAvailable();
		m_MySlots[iSlot].SetDragItem( m_pDragItem );
	}

	m_pOtherItemDragItem = new CDragItem;
	///개인상점으로의 이동 = Wish List에 추가
	pCmd = new CTCmdDragItem2WishList;
	m_pOtherItemDragItem->AddTarget( DLG_TYPE_PRIVATESTORE, pCmd );

	for( iSlot = 0; iSlot < TOTAL_EXCHANGE_INVENTORY; ++iSlot )
	{
		m_OtherSlots[iSlot].SetWidth( 40 );
		m_OtherSlots[iSlot].SetHeight( 40 );

		ptOffset.x = 10 + ( iSlot % 5 ) * ( m_OtherSlots[iSlot].GetWidth() + 1 ) ;
		ptOffset.y = 183 + ( iSlot / 5 ) * ( m_OtherSlots[iSlot].GetHeight() + 1 );

		m_OtherSlots[iSlot].SetOffset( ptOffset );
		m_OtherSlots[iSlot].SetParent( iType );
		m_OtherSlots[iSlot].SetDragAvailable();
		m_OtherSlots[iSlot].SetDragItem( m_pOtherItemDragItem );
	}

	m_pCmdRemoveMyMoneyFromExchange = new SocialTradeMoneyCommand(false);
    m_pCmdAddMyMoneyToExchange=new SocialTradeMoneyCommand(true);
	m_pCmdRemoveMyItemFromExchange  = new CTCmdRemoveMyItemFromExchange;
}

CExchangeDLG::~CExchangeDLG(void)
{
	SAFE_DELETE( m_pCmdRemoveMyItemFromExchange );
	SAFE_DELETE( m_pCmdRemoveMyMoneyFromExchange );
    SAFE_DELETE(m_pCmdAddMyMoneyToExchange);
	SAFE_DELETE( m_pDragItem );
	SAFE_DELETE( m_pOtherItemDragItem );
}

void CExchangeDLG::InitExchangeState()
{
    m_tradeSubmitted=m_offerDirty=false;
    RefreshNativeReady();
}

void CExchangeDLG::Show()
{
	if(!IsVision()&&CExchange::GetInstance().IsExchange())
    {
        CTDialog::Show();InitExchangeState();
        LunaRmlSocial::View view;
        if(LunaRmlSocial::Ensure(LunaRmlSocial::Trade,::getScreenWidth(),::getScreenHeight(),view))
        {
            const POINT pos=GetPosition();const int right=pos.x+GetWidth(),center=pos.y+GetHeight()/2;
            ApplyModern();
            LunaRmlSocial::Move(*this,right-GetWidth(),center-GetHeight()/2);
        }
    }
}

void CExchangeDLG::Draw()
{
	if( !IsVision()) 
		return;
	
	if(DrawModern())
    {
        for(int i=0;i<TOTAL_EXCHANGE_INVENTORY;++i){m_MySlots[i].Draw();m_OtherSlots[i].Draw();}
        return;
    }
    CTDialog::Draw();

	for( int i = 0 ; i < TOTAL_EXCHANGE_INVENTORY; ++i )
	{
		m_MySlots[i].Draw();
		m_OtherSlots[i].Draw();
	}

	D3DXMATRIX mat;	
	D3DXMatrixTranslation( &mat, (float)m_sPosition.x, (float)m_sPosition.y,0.0f);
	::setTransformSprite( mat );

	CExchange& Data = CExchange::GetInstance();

	drawFontf(g_GameDATA.m_hFONT[ FONT_NORMAL ],true, 10,  35 , g_dwWHITE, "%s", g_pAVATAR->Get_NAME() );
	drawFontf(g_GameDATA.m_hFONT[ FONT_NORMAL ],true, 10,  167, g_dwWHITE, "%s", Data.GetOtherName().c_str() );

	drawFontf(g_GameDATA.m_hFONT[ FONT_NORMAL ],true, 39, 139 ,g_dwWHITE, "%d", Data.GetMyTradeMoney() );
	drawFontf(g_GameDATA.m_hFONT[ FONT_NORMAL ],true, 39, 272 ,g_dwWHITE, "%d", Data.GetOtherTradeMoney() );
}

unsigned int CExchangeDLG::Process( UINT uiMsg, WPARAM wParam, LPARAM lParam )
{
	if(!IsVision())return 0;
    if(m_social.active)
    {
        if(LunaRmlSocial::CanUse(LunaRmlSocial::Trade))return ProcessModern(uiMsg,wParam,lParam);
        RestoreModern();
    }

	unsigned iProcID = 0;
	if( iProcID = CTDialog::Process(uiMsg,wParam,lParam)) 
	{
		int iSlot = 0;

		for( iSlot = 0 ; iSlot < TOTAL_EXCHANGE_INVENTORY; ++iSlot )
			if( !CExchange::GetInstance().IsReadyMe() && m_MySlots[iSlot].Process( uiMsg, wParam, lParam ) )
				return uiMsg;

		for( iSlot = 0 ; iSlot < TOTAL_EXCHANGE_INVENTORY; ++iSlot )
			if( m_OtherSlots[iSlot].Process( uiMsg, wParam, lParam ) )
				return uiMsg;


		switch(uiMsg)
		{
			case WM_LBUTTONDOWN:
				OnLButtonDown( iProcID, wParam, lParam );
				break;
			case WM_LBUTTONUP:
				OnLButtonUp( iProcID, wParam, lParam );
				break;
			default:
				break;
		}
		return uiMsg;
	}
	return 0;
}
void CExchangeDLG::OnLButtonUp(unsigned proc,WPARAM wParam,LPARAM lParam)
{
    if(proc==IID_BTN_MONEY)OpenMoney(false);
    else if(proc==IID_BTN_CLOSE)
    {
        if(CExchange::GetInstance().IsExchange())CExchange::GetInstance().SendTradePacket(RESULT_TRADE_CANCEL);
        Hide();
    }
}

void CExchangeDLG::OnLButtonDown(unsigned proc,WPARAM wParam,LPARAM lParam)
{
    auto& data=CExchange::GetInstance();
    if(proc==IID_BTN_OK&&!data.IsReadyMe()&&data.IsExchange())CommitTrade();
    else if(proc==IID_BTN_EXCHANGE&&data.IsReadyAll())CommitTrade();
}

void CExchangeDLG::Hide()
{
    RestoreModern();
    ResetSlotClicks();
    CTDialog::Hide();
    CExchange::GetInstance().EndExchange();
    m_tradeSubmitted=m_offerDirty=false;
}

void CExchangeDLG::SetOtherReadyState(bool ready)
{
    if(!ready)m_tradeSubmitted=false;
    RefreshNativeReady();
}

void CExchangeDLG::SetMeReadyState(bool ready)
{
    if(!ready){m_tradeSubmitted=false;m_offerDirty=false;}
    ResetSlotClicks();
    RefreshNativeReady();
}

void CExchangeDLG::RefreshNativeReady()
{
    auto& data=CExchange::GetInstance();
    const bool me=data.IsReadyMe(),both=data.IsReadyAll();
    SetEnableChild(IID_BTN_MONEY,!me);
    SetEnableChild(IID_BTN_OK,!me);
    SetEnableChild(IID_BTN_EXCHANGE,both&&!m_tradeSubmitted&&!m_offerDirty);
    if(auto* ctrl=Find(IID_BTN_OK))
        if(ctrl->GetControlType()==CTRL_PUSHBUTTON)static_cast<CTPushButton*>(ctrl)->SetButtonState(me?CTPushButton::BS_CLICKED:CTPushButton::BS_NORMAL);
    if(auto* ctrl=Find(IID_BTN_EXCHANGE))
        if(ctrl->GetControlType()==CTRL_PUSHBUTTON)static_cast<CTPushButton*>(ctrl)->SetButtonState(m_tradeSubmitted?CTPushButton::BS_CLICKED:CTPushButton::BS_NORMAL);
    if(both){ShowChild(IID_BTN_EXCHANGE);HideChild(IID_BTN_OK);}
    else{HideChild(IID_BTN_EXCHANGE);ShowChild(IID_BTN_OK);}
}

int  CExchangeDLG::IsInValidShow()
{
	if( g_pAVATAR && g_pAVATAR->Get_HP() <= 0 )
		return 99;

	if( g_itMGR.IsDlgOpened( DLG_TYPE_DEAL ) )
		return DLG_TYPE_DEAL;

	if( g_itMGR.IsDlgOpened( DLG_TYPE_EXCHANGE ))
		return DLG_TYPE_EXCHANGE;

	if( g_itMGR.IsDlgOpened( DLG_TYPE_DIALOG ))
		return DLG_TYPE_DIALOG;

	if( g_itMGR.IsDlgOpened( DLG_TYPE_MAKE ))
		return DLG_TYPE_MAKE;

	return 0;
}


/** @param	if( pObj is NULL) 
*				기타 설정 변경( 상대방 설정, 내설정은 내가 패킷 보내기 전에 바꾼다 )
*			else 
*				나 혹은 상대방의 아이템 변경
*/
void CExchangeDLG::Update( CObservable* pObservable, CTObject* pObj )
{
	assert( pObservable );
	if( pObj == NULL )
	{
		assert( pObj && "pObj is NULL @CExchangeDLG::Update" );
		return;
	}
	
	if( strcmp( pObj->toString(), "CTEventExchange" ) )
	{
		assert( 0 && "CTObject's Type is Invalid @CExchangeDLG::Update" );	
		return;
	}


	CTEventExchange* pEvent = (CTEventExchange*)pObj;
	switch( pEvent->GetID() )
	{
	case CTEventExchange::EID_ADD_MYITEM :
		{
			int iSlotIndex = pEvent->GetSlotIndex();
            if(iSlotIndex<0||iSlotIndex>=TOTAL_EXCHANGE_INVENTORY)break;
			if( m_MySlots[iSlotIndex].GetIcon() )
			{
				assert( 0 && "Attach Icon to Not Empty Slot @CExchangeDLG::Update" );
			}
			else
			{
				CItem* pItem = pEvent->GetItem();

				CIcon* pIcon = pItem->CreateItemIcon();
				pIcon->SetCommand( m_pCmdRemoveMyItemFromExchange );

				m_MySlots[iSlotIndex].AttachIcon( pIcon );
			}
			break;
		}
	case CTEventExchange::EID_REMOVE_MYITEM:
		{
			int iSlotIndex = pEvent->GetSlotIndex();
            if(iSlotIndex<0||iSlotIndex>=TOTAL_EXCHANGE_INVENTORY)break;		
			if( m_MySlots[ iSlotIndex ].GetIcon() == NULL )
				assert( m_MySlots[ iSlotIndex ].GetIcon() && "Detach Icon From Empty Slot @CExchangeDLG::Update" );

			m_MySlots[ iSlotIndex ].ResetClicked();
            m_MySlots[iSlotIndex].DetachIcon();
            if(CExchange::GetInstance().IsReadyMe()&&!m_tradeSubmitted){m_offerDirty=true;RefreshNativeReady();}
			break;
		}
	case CTEventExchange::EID_ADD_OTHERITEM:
		{
			int iSlotIndex = pEvent->GetSlotIndex();
            if(iSlotIndex<0||iSlotIndex>=TOTAL_EXCHANGE_INVENTORY)break;
			if( m_OtherSlots[iSlotIndex].GetIcon() )
			{
				assert( 0 && "Attach Icon to Not Empty Slot @CExchangeDLG::Update" );
			}
			else
			{
				CItem* pItem = pEvent->GetItem();
				CIcon* pIcon = pItem->CreateItemIcon();
				pItem->SetIndex( iSlotIndex );
				m_OtherSlots[iSlotIndex].AttachIcon( pIcon );
			}
			break;
		}
	case CTEventExchange::EID_REMOVE_OTHERITEM:
		{
			int iSlotIndex = pEvent->GetSlotIndex();
            if(iSlotIndex<0||iSlotIndex>=TOTAL_EXCHANGE_INVENTORY)break;		
			if( m_OtherSlots[ iSlotIndex ].GetIcon() == NULL )
				assert( m_OtherSlots[ iSlotIndex ].GetIcon() && "Detach Icon From Empty Slot @CExchangeDLG::Update" );

			m_OtherSlots[iSlotIndex].ResetClicked();
            m_OtherSlots[ iSlotIndex ].DetachIcon();
			break;
		}
	case CTEventExchange::EID_CHANGE_READYME:
        SetMeReadyState(CExchange::GetInstance().IsReadyMe());
        break;
    case CTEventExchange::EID_CHANGE_READYOTHER:
		SetOtherReadyState( pEvent->GetReadyOther() );
		break;
	default:
		assert( 0 && "Event's ID is Invalid @CExchangDLG::Update" );
		break;
	}
}
void CExchangeDLG::MoveWindow( POINT pt )
{
	CTDialog::MoveWindow( pt );
	for( int i = 0 ; i < TOTAL_EXCHANGE_INVENTORY; ++i )
	{
		m_MySlots[i].MoveWindow( m_sPosition );
		m_OtherSlots[i].MoveWindow( m_sPosition );
	}

}
void CExchangeDLG::Update( POINT ptMouse )
{
	if( !IsVision() ) return;
	if(m_social.active)
    {
        if(LunaRmlSocial::CanUse(LunaRmlSocial::Trade)){ApplyModern();UpdateModern(ptMouse);}
        else{RestoreModern();CTDialog::Update(ptMouse);}
    }
    else CTDialog::Update(ptMouse);
    if(!IsVision())return;
	for( int i = 0 ; i < TOTAL_EXCHANGE_INVENTORY; ++i )
	{
		if(CExchange::GetInstance().IsReadyMe())m_MySlots[i].ResetClicked();
        m_MySlots[i].Update(ptMouse);
		m_OtherSlots[i].Update( ptMouse );
	}
}

void CExchangeDLG::ResetSlotClicks()
{
    for(int i=0;i<TOTAL_EXCHANGE_INVENTORY;++i){m_MySlots[i].ResetClicked();m_OtherSlots[i].ResetClicked();}
}

void CExchangeDLG::OpenMoney(bool add)
{
    auto& data=CExchange::GetInstance();
    if(!g_pAVATAR||!data.IsExchange()||data.IsReadyMe())return;
    const __int64 offered=data.GetMyTradeMoney();
    __int64 maximum=offered;
    if(add)
    {
        maximum=g_pAVATAR->Get_MONEY()-offered;
        const __int64 limit=CExchange::MoneyLimit()-offered;
        if(maximum>limit)maximum=limit;
    }
    if(maximum<=0)return;
    auto* cmd=static_cast<SocialTradeMoneyCommand*>(add?m_pCmdAddMyMoneyToExchange:m_pCmdRemoveMyMoneyFromExchange);
    cmd->Arm(data.GetSession());
    CTCmdOpenNumberInputDlg input;
    input.SetCommand(cmd);input.SetMaximum(maximum);input.Exec(nullptr);
}

bool CExchangeDLG::CanCommit() const
{
    auto& data=CExchange::GetInstance();
    return g_pAVATAR&&data.IsExchange()&&!m_tradeSubmitted&&!m_offerDirty&&
        (!data.IsReadyMe()||data.IsReadyAll())&&data.GetMyTradeMoney()<=g_pAVATAR->Get_MONEY();
}

void CExchangeDLG::CommitTrade()
{
    auto& data=CExchange::GetInstance();
    if(!CanCommit())return;
    if(!data.IsReadyMe())
    {
        data.RequestReady(true);ResetSlotClicks();
    }
    else if(data.IsReadyAll())
    {
        // Only a second, explicit click can submit final confirmation.
        m_tradeSubmitted=true;
        data.SendTradePacket(RESULT_TRADE_DONE);
        RefreshNativeReady();
    }
}

void CExchangeDLG::ApplyModern()
{
    using namespace LunaRmlSocial;
    const bool compact=CompactTrade(::getScreenWidth());
    if(m_social.active&&compact==m_compactTrade)return;
    ResetSlotClicks();
    if(!m_social.active)
    {
        for(int i=0;i<TOTAL_EXCHANGE_INVENTORY;++i){m_oldMy[i]=m_MySlots[i].GetOffset();m_oldOther[i]=m_OtherSlots[i].GetOffset();}
    }
    m_compactTrade=compact;
    for(int i=0;i<TOTAL_EXCHANGE_INVENTORY;++i)
    {
        auto my=TradePoint(compact,0,i),other=TradePoint(compact,1,i);
        m_MySlots[i].SetOffset(my.x,my.y);
        m_OtherSlots[i].SetOffset(other.x,other.y);
    }
    Apply(*this,m_social,TradeW(compact),TradeH(compact));
    Reposition(*this);
}

void CExchangeDLG::RestoreModern()
{
    if(!m_social.active)return;
    ResetSlotClicks();
    for(int i=0;i<TOTAL_EXCHANGE_INVENTORY;++i){m_MySlots[i].SetOffset(m_oldMy[i]);m_OtherSlots[i].SetOffset(m_oldOther[i]);}
    LunaRmlSocial::Restore(*this,m_social);LunaRmlSocial::Reposition(*this);
}

bool CExchangeDLG::DrawModern()
{
    using namespace LunaRmlSocial;
    static_assert(TOTAL_EXCHANGE_INVENTORY==TradeSlots,"Trade layout slot count must match native inventory");
    View view;
    auto& data=CExchange::GetInstance();
    if(!g_pAVATAR||!data.IsExchange()||!LunaRmlSocial::Ensure(Trade,::getScreenWidth(),::getScreenHeight(),view))
    {RestoreModern();return false;}
    ApplyModern();
    const POINT pos=GetPosition();LunaRmlSocial::Move(*this,pos.x,pos.y);
    const POINT actual=GetPosition();Panel(view,actual.x,actual.y,GetWidth(),GetHeight());
    const bool mine=data.IsReadyMe(),theirs=data.IsReadyOther(),both=data.IsReadyAll();
    char myMoney[64]={},otherMoney[64]={};
    CGameUtil::ConvertMoney2String(data.GetMyTradeMoney(),myMoney,sizeof(myMoney));
    CGameUtil::ConvertMoney2String(data.GetOtherTradeMoney(),otherMoney,sizeof(otherMoney));
    Card(view,m_compactTrade,0,Escape(g_pAVATAR->Get_NAME()),"Zulie "+Escape(myMoney),mine,m_tradeSubmitted?"Confirmed":mine?"Ready":"Your offer");
    Card(view,m_compactTrade,1,Escape(data.GetOtherName().c_str()),"Zulie "+Escape(otherMoney),theirs,theirs?"Ready":"Editing");
    for(int i=0;i<TOTAL_EXCHANGE_INVENTORY;++i)
    {
        Slot(view.Get(SlotId(0,i)),TradePoint(m_compactTrade,0,i),m_MySlots[i].GetIcon()!=nullptr,
            m_social.over&&m_MySlots[i].IsInside(m_social.mx,m_social.my));
        Slot(view.Get(SlotId(1,i)),TradePoint(m_compactTrade,1,i),m_OtherSlots[i].GetIcon()!=nullptr,
            m_social.over&&m_OtherSlots[i].IsInside(m_social.mx,m_social.my));
    }
    const bool canAdd=!mine&&data.GetMyTradeMoney()<g_pAVATAR->Get_MONEY()&&data.GetMyTradeMoney()<CExchange::MoneyLimit();
    Button(view.Get("add_money"),MoneyAdd(m_compactTrade),AddMoney,m_social,canAdd);
    Button(view.Get("remove_money"),MoneyRemove(m_compactTrade),RemoveMoney,m_social,!mine&&data.GetMyTradeMoney()>0);
    Button(view.Get("close"),TradeClose(m_compactTrade),Close,m_social);
    Button(view.Get("cancel"),TradeCancel(m_compactTrade),Close,m_social);
    Button(view.Get("unlock"),TradeUnlock(m_compactTrade),Unlock,m_social,mine&&!m_tradeSubmitted);
    Button(view.Get("commit"),TradeCommit(m_compactTrade),Commit,m_social,CanCommit());
    Text(view.Get("commit"),m_tradeSubmitted?"Waiting...":both?"Confirm trade":mine?"Waiting...":"Ready");
    const char* status=m_tradeSubmitted?"Waiting for final server result.":m_offerDirty?"Offer changed. Unlock and review.":both?"Both ready. Verify items and confirm.":mine?"Offer locked. Waiting for partner.":theirs?"Partner ready. Review both offers.":"Drag items here or add Zulie.";
    if(data.GetMyTradeMoney()>g_pAVATAR->Get_MONEY())status="Not enough Zulie for this offer.";
    auto* label=view.Get("status");Place(label,{12,GetHeight()-65,GetWidth()-24,20});Text(label,status);
    label->SetClass("ready",both&&!m_offerDirty);label->SetClass("warning",m_offerDirty||data.GetMyTradeMoney()>g_pAVATAR->Get_MONEY());
    if(!Render(view)){RestoreModern();return false;}
    return true;
}

unsigned CExchangeDLG::ProcessModern(UINT msg,WPARAM wp,LPARAM lp)
{
    using namespace LunaRmlSocial;
    POINT mouse;
    if(!MouseMessage(msg)||!MousePoint(msg,lp,mouse))return 0;
    auto& data=CExchange::GetInstance();
    const bool inside=IsInside(mouse.x,mouse.y);const POINT pos=GetPosition();
    const int action=inside?TradeAction(m_compactTrade,mouse.x-pos.x,mouse.y-pos.y):None;
    if(DragMessage(*this,m_social,msg,wp,mouse))return msg;
    if(msg==WM_LBUTTONDOWN)
    {
        ResetSlotClicks();m_social.pressed=None;
        if(!inside)return 0;
        BeginClick(*this,m_social,action,mouse);m_pressedRevision=data.GetRevision();
        if(action==None)
        {
            for(int i=0;i<TOTAL_EXCHANGE_INVENTORY;++i)
            {
                if(!data.IsReadyMe()&&m_MySlots[i].Process(msg,wp,lp))return msg;
                if(m_OtherSlots[i].Process(msg,wp,lp))return msg;
            }
        }
        return msg;
    }
    if(msg==WM_LBUTTONUP)
    {
        const int pressed=m_social.pressed;m_social.pressed=None;
        if(inside&&pressed==None)
        {
            for(int i=0;i<TOTAL_EXCHANGE_INVENTORY;++i)
            {
                if(!data.IsReadyMe())m_MySlots[i].Process(msg,wp,lp);
                m_OtherSlots[i].Process(msg,wp,lp);
            }
        }
        ResetSlotClicks();
        if(inside&&pressed==action)
        {
            if(action==Close)OnLButtonUp(IID_BTN_CLOSE,wp,lp);
            else if(action==AddMoney)OpenMoney(true);
            else if(action==RemoveMoney)OpenMoney(false);
            else if(action==Unlock&&data.IsReadyMe()&&!m_tradeSubmitted)data.RequestReady(false);
            else if(action==Commit&&m_pressedRevision==data.GetRevision())CommitTrade();
        }
        return inside||pressed!=None?msg:0;
    }
    if(inside&&action==None&&msg!=WM_MOUSEWHEEL)
    {
        for(int i=0;i<TOTAL_EXCHANGE_INVENTORY;++i)
        {
            if(!data.IsReadyMe()&&m_MySlots[i].Process(msg,wp,lp))return msg;
            if(m_OtherSlots[i].Process(msg,wp,lp))return msg;
        }
    }
    return inside?msg:0;
}

void CExchangeDLG::UpdateModern(POINT mouse)
{
    using namespace LunaRmlSocial;
    if(!g_pCApp||!g_pCApp->IsActive()||!(GetAsyncKeyState(VK_LBUTTON)&0x8000))ResetSlotClicks();
    UpdatePointer(*this,m_social,mouse);
    if(m_social.over){const POINT pos=GetPosition();m_social.hover=TradeAction(m_compactTrade,mouse.x-pos.x,mouse.y-pos.y);}
    Commands(*this);
}
