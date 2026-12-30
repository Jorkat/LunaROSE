#include "stdafx.h"
#include ".\cexchange.h"
#include "event/CTEventExchange.h"
#include "../gamecommon/item.h"
#include "../Network/CNetwork.h"
#include "../interface/it_mgr.h"
//#include "../gamecommon/citemequip.h"
//#include "../gamecommon/citemuse.h"
//#include "../gamecommon/citemetc.h"
//#include "../gamecommon/citempat.h"
#include "../gamecommon/item.h"
#include "Event/CTEventItem.h"
#include "../Object.h"

CExchange::CExchange(void)
{
	m_bExchange = false;
    m_bReadyMe=m_bReadyOther=false;
    m_i64MyTradeMoney=m_i64OtherTradeMoney=0;
    m_wOtherServerObjectIdx=0;
	for( int iSlot = 0; iSlot < TOTAL_EXCHANGE_INVENTORY; ++iSlot )
	{
		m_MyItems[iSlot] = NULL;
		m_OtherItems[iSlot] = NULL;
	}
	m_pEventExchange = new CTEventExchange;
}

CExchange::~CExchange(void)
{
	SAFE_DELETE( m_pEventExchange );
	for( int iSlot = 0; iSlot < TOTAL_EXCHANGE_INVENTORY; ++iSlot )
	{
		SAFE_DELETE( m_MyItems[iSlot] );
		SAFE_DELETE( m_OtherItems[iSlot] );
	}
}

CExchange& CExchange::GetInstance()
{
	static CExchange s_Instance;
	return s_Instance;
}

///교환을 요청하는 Packet
bool CExchange::SendCliTradeReq( WORD wObjSvrIdx )
{
	return g_pNet->Send_cli_TRADE_P2P( wObjSvrIdx, RESULT_TRADE_REQUEST );
}

const std::string&	CExchange::GetOtherName()
{
	return m_strTargetAvatarName;
}
__int64 CExchange::GetMyTradeMoney()
{
	return m_i64MyTradeMoney;
}

__int64 CExchange::GetOtherTradeMoney()
{
	return m_i64OtherTradeMoney;
}

void CExchange::SetReadyMe(bool ready)
{
    if(m_bReadyMe==ready)return;
    m_bReadyMe=ready;++m_tradeRevision;
    m_pEventExchange->SetID(CTEventExchange::EID_CHANGE_READYME);
    SetChanged();NotifyObservers(m_pEventExchange);
}

void CExchange::RequestReady(bool ready)
{
    if(!IsExchange()||IsReadyMe()==ready)return;
    SendTradePacket(ready?RESULT_TRADE_CHECK_READY:RESULT_TRADE_UNCHECK_READY);
    SetReadyMe(ready);
}

void CExchange::SetReadyOther( bool bReady )
{
	if(!IsExchange()||m_bReadyOther==bReady)return;
    m_bReadyOther = bReady;
    ++m_tradeRevision;
	m_pEventExchange->SetID( CTEventExchange::EID_CHANGE_READYOTHER );
	m_pEventExchange->SetReadyOther( bReady );
	SetChanged();
	NotifyObservers( m_pEventExchange );
}

bool CExchange::IsReadyMe()
{
	return m_bReadyMe;
}

bool CExchange::IsReadyOther()
{
	return m_bReadyOther;
}

bool CExchange::IsReadyAll()
{
	return ( m_bReadyMe && m_bReadyOther );
}

/////////////////////////////////////////////////////////////////
/// @brief 교환이 시작될때와 교환이 끝났을때 Data를 Clear
/////////////////////////////////////////////////////////////////
void CExchange::Clear()
{
    ++m_tradeRevision;
	m_bReadyMe		= false;
	m_bReadyOther	= false;
	m_i64MyTradeMoney	= 0;
	m_i64OtherTradeMoney = 0;



	for( int iSlot = 0; iSlot < TOTAL_EXCHANGE_INVENTORY; ++iSlot )
	{
		if( m_MyItems[iSlot] )
		{
			m_pEventExchange->SetID( CTEventExchange::EID_REMOVE_MYITEM );
			m_pEventExchange->SetSlotIndex( iSlot );
			SetChanged();
			NotifyObservers( m_pEventExchange );

			delete m_MyItems[iSlot];
			m_MyItems[iSlot] = NULL;
		}

		if( m_OtherItems[iSlot] )
		{
			m_pEventExchange->SetID( CTEventExchange::EID_REMOVE_OTHERITEM );
			m_pEventExchange->SetSlotIndex( iSlot );
			SetChanged();
			NotifyObservers( m_pEventExchange );

			delete m_OtherItems[iSlot];
			m_OtherItems[iSlot] = NULL;
		}
	}
}

void CExchange::StartExchange( WORD wServerObjectIdx, const char* pszName )
{
	m_bExchange = true;
    ++m_tradeSession;
	assert( pszName );
	m_wOtherServerObjectIdx = wServerObjectIdx;
	m_strTargetAvatarName = pszName;
	Clear();
}

void CExchange::EndExchange()
{
	Clear();
	m_bExchange = false;
	m_wOtherServerObjectIdx = 0;
	m_strTargetAvatarName.clear();
}
//////////////////////////////////////////////////////////////////////////////
/// @brief 현재 교환중인가?
bool CExchange::IsExchange()
{
	return m_bExchange;
}

void CExchange::SendTradePacket( BYTE btResult, char cSlotIdx )
{
	g_pNet->Send_cli_TRADE_P2P( m_wOtherServerObjectIdx, btResult, cSlotIdx );

}
//
//bool CExchange::IsItemInTradeList( short iItemInvenIdx )
//{
//	for( int iSlot = 0; iSlot < TOTAL_EXCHANGE_INVENTORY; ++iSlot )
//		if( m_MyItems[iSlot] && m_MyItems[iSlot]->GetIndex() == iItemInvenIdx )
//			return true;
//
//	return false;
//}
//
//int  CExchange::GetItemQuantityInTradeList( short iItemInvenIdx )
//{
//	for( int iSlot = 0; iSlot < TOTAL_EXCHANGE_INVENTORY; ++iSlot )
//		if( m_MyItems[iSlot] && m_MyItems[iSlot]->GetIndex() == iItemInvenIdx )
//			return m_MyItems[iSlot]->GetQuantity();
//
//	return 0;
//}
//

///인벤타입별로 상대방의 아이템갯수에서 내아이템 갯수( ItemNo가 같을경우만 )뺀다
int CExchange::GetCountTradeItem(t_InvTYPE InvenType )
{
	int iCount = 0;
	for( int i = 0; i < TOTAL_EXCHANGE_INVENTORY ; ++i)
	{
		if( m_OtherItems[i] )
		{
			tagITEM& Item = m_OtherItems[i]->GetItem();
			if( CInventory::GetInvPageTYPE( Item ) == InvenType )
				++iCount;
		}
	}

	for( int i = 0; i < TOTAL_EXCHANGE_INVENTORY; ++i )
	{
		if( m_MyItems[i] )
		{
			tagITEM& Item = m_MyItems[i]->GetItem();
			if( CInventory::GetInvPageTYPE( Item ) == InvenType )
				--iCount;
		}
	}
	return iCount;
}

/// 인벤토리의 빈슬롯 - 내교환아이템갯수 >= 상대방교환아이템갯수가 되는가?
//bool	CExchange::IsEnoughEmptyInvenSlots( tagITEM& item )
//{
//	t_InvTYPE InvType = CInventory::GetInvPageTYPE( item );
//
//	CInventory* pInven = g_pAVATAR->GetInventory();
//
//	if( pInven->GetEmptyInvenSlotCount( InvType ) >= GetCountTradeItem( InvType ))
//		return true;
//
//	return false;
//}

void CExchange::SetMyTradeMoney(__int64 amount)
{
    if(!IsExchange()||IsReadyMe()||!g_pAVATAR)return;
    if(amount<0)amount=0;
    if(amount>MoneyLimit())amount=MoneyLimit();
    const __int64 balance=g_pAVATAR->Get_MONEY();
    if(amount>balance)amount=balance>0?balance:0;
    if(amount==m_i64MyTradeMoney)return;
    m_i64MyTradeMoney=amount;++m_tradeRevision;
    g_pNet->Send_cli_TRADE_P2P_ITEM(TRADE_MONEY_SLOT_NO,0,(DWORD)amount);
}

void CExchange::AddMyItem( CItem* pItem, int iQuantity )
{
	if(!pItem||!IsExchange()||iQuantity<=0)return;
    assert(pItem);

	tagITEM& Item = pItem->GetItem();

	if( !Item.IsEnableExchange() )
	{
		g_itMGR.AppendChatMsg(STR_DONT_EXCHANGE_ITEM, IT_MGR::CHAT_TYPE_SYSTEM );
		return;
	}

	if(  IsReadyMe() ) 
		return;

	//if( CInventory::GetInvPageTYPE( Item ) == INV_WEAPON )
	//{
	int iSlot = 0;
	///같은 아이템일경우 무시
	for( iSlot = 0; iSlot < TOTAL_EXCHANGE_INVENTORY ; ++iSlot)
		if( m_MyItems[iSlot] && m_MyItems[iSlot]->GetIndex() == pItem->GetIndex() )
			return ;

	for( iSlot = 0; iSlot < TOTAL_EXCHANGE_INVENTORY ; ++iSlot)
	{
		if( m_MyItems[iSlot] == NULL )
		{
			CItemFragment* pFragmentItem = new CItemFragment( pItem );
			pFragmentItem->SetQuantity( iQuantity );

			m_pEventExchange->SetID( CTEventExchange::EID_ADD_MYITEM );
			m_pEventExchange->SetItem( pFragmentItem );
			m_pEventExchange->SetSlotIndex( iSlot );
			
			m_MyItems[iSlot] = pFragmentItem;
            ++m_tradeRevision;

			SetChanged();
			NotifyObservers( m_pEventExchange );

			g_pNet->Send_cli_TRADE_P2P_ITEM( (char)iSlot, pItem->GetIndex(), iQuantity );
			return;
		}
	}
	//}
	//else
	//{
	//	int i;
	//	///같은 종류의 아이템이 있을경우
	//	for( i = 0; i < TOTAL_EXCHANGE_INVENTORY ; ++i)
	//	{
	//		if( pExchangeDlg->m_MySlots[i].m_nInvenIdx == m_ExchangeItem.m_nInvenIdx )
	//		{
	//			pExchangeDlg->m_MySlots[i].m_sItem.m_iQuantity += m_iNumber;
	//			pExchangeDlg->SetMeReadyState( false );
	//			g_pNet->Send_cli_TRADE_P2P_ITEM( (char)i, m_ExchangeItem.m_nInvenIdx, pExchangeDlg->m_MySlots[i].m_sItem.m_iQuantity );
	//			return true;
	//		}
	//	}


	//	for( i = 0; i < TOTAL_EXCHANGE_INVENTORY ; ++i)
	//	{
	//		if( pExchangeDlg->m_MySlots[i].m_sItem.GetItemNO() <= 0 )
	//		{
	//			m_ExchangeItem.m_iQuantity	= (int)m_iNumber;
	//			pExchangeDlg->m_MySlots[i]  = m_ExchangeItem;
	//			pExchangeDlg->SetMeReadyState( false );
	//			g_pNet->Send_cli_TRADE_P2P_ITEM( (char)i, m_ExchangeItem.m_nInvenIdx, m_ExchangeItem.m_iQuantity );
	//			break;
	//		}
	//	}
	//}
	//
	//
}

void CExchange::RemoveMyItemByInvenIndex( int iInvenIndex )
{
	for( int iSlot = 0; iSlot < TOTAL_EXCHANGE_INVENTORY; ++iSlot )
	{
		if( m_MyItems[iSlot] && m_MyItems[iSlot]->GetIndex() == iInvenIndex )
		{
			RemoveMyItemBySlotIndex( iSlot );
			return;
		}
	}
}

void CExchange::RemoveMyItemBySlotIndex( int iSlotIndex , bool bSendPacket )
{
	if( iSlotIndex < 0 || iSlotIndex >= TOTAL_EXCHANGE_INVENTORY )
	{
		assert( 0 && "Invalid SlotIndex @CExchange::RemoveMyItem" );	
		return;
	}

	if( m_MyItems[iSlotIndex] == NULL )
	{
		assert( m_MyItems[iSlotIndex] && "빈슬롯의 아이템을 빼려고 합니다 @CExchange::RemoveMyItem" );
		return;
	}
	
    if(bSendPacket&&IsReadyMe())RequestReady(false);
    ++m_tradeRevision;
	m_pEventExchange->SetID( CTEventExchange::EID_REMOVE_MYITEM );
	m_pEventExchange->SetSlotIndex( iSlotIndex );

	SetChanged();
	NotifyObservers( m_pEventExchange );///혹은 Event사용
	
	if( bSendPacket )
		g_pNet->Send_cli_TRADE_P2P_ITEM( (char)iSlotIndex, m_MyItems[iSlotIndex]->GetIndex(), 0 );

	delete m_MyItems[iSlotIndex];
	m_MyItems[iSlotIndex] = NULL;
}

bool CExchange::UpdateOtherItem(int index,tagITEM& item)
{
    if(!IsExchange()||index<0||index>=MAX_TRADE_ITEM_SLOT)return false;
    if(index!=TRADE_MONEY_SLOT_NO&&index>=TOTAL_EXCHANGE_INVENTORY)return false;

    // A changed incoming offer requires a fresh review from us.
    // The existing protocol clears our ready and the partner's final bit.
    ++m_tradeRevision;
    if(IsReadyMe())RequestReady(false);

    if(index==TRADE_MONEY_SLOT_NO)
    {
        m_i64OtherTradeMoney=item.GetTYPE()==0?0:item.GetMoney();
        return true;
    }
    // Replacement is handled explicitly so the displayed item can never
    // remain stale if an updated offer is received for an occupied slot.
    if(m_OtherItems[index])
    {
        m_pEventExchange->SetID(CTEventExchange::EID_REMOVE_OTHERITEM);
        m_pEventExchange->SetSlotIndex(index);
        SetChanged();NotifyObservers(m_pEventExchange);
        delete m_OtherItems[index];m_OtherItems[index]=nullptr;
    }
    if(item.GetTYPE()==0)return true;
    CItem* output=new CItem;
    output->SetItem(item);output->SetIndex(index);
    m_OtherItems[index]=output;
    m_pEventExchange->SetID(CTEventExchange::EID_ADD_OTHERITEM);
    m_pEventExchange->SetItem(output);m_pEventExchange->SetSlotIndex(index);
    SetChanged();NotifyObservers(m_pEventExchange);
    std::list<tagITEM> appendItems;appendItems.push_back(item);
    if(g_pAVATAR&&g_pAVATAR->IsInventoryFull(appendItems))
    {
        SendTradePacket(RESULT_TRADE_OUT_OF_INV,index);
        g_itMGR.OpenMsgBox(STR_NOT_ENOUGH_INVENTORY_SPACE);
    }
    return true;
}

//
//CItem* CExchange::CreateItem( tagITEM& Item )
//{
//	CItem* pItem = NULL;
//	switch( Item.GetTYPE() )
//	{
//	case ITEM_TYPE_FACE_ITEM:
//	case ITEM_TYPE_HELMET:
//	case ITEM_TYPE_ARMOR:
//	case ITEM_TYPE_GAUNTLET:
//	case ITEM_TYPE_BOOTS:
//	case ITEM_TYPE_KNAPSACK:
//	case ITEM_TYPE_JEWEL:
//	case ITEM_TYPE_WEAPON:
//	case ITEM_TYPE_SUBWPN:
//		pItem = new CItemEquip;
//		break;
//	case ITEM_TYPE_USE:
//		pItem = new CItemUse;
//		break;
//	case ITEM_TYPE_ETC:
//	case ITEM_TYPE_NATURAL:
//		pItem = new CItemEtc;
//		break;
//	case ITEM_TYPE_RIDE_PART:
//		pItem = new CItemPat;
//		break;
//	default:
//		assert( 0 && "Invalid Item Type @CBank::CreatItem" );
//		break;
//	}
//
//	return pItem;	
//
//}

void CExchange::Update( CObservable* pObservable, CTObject* pObj )
{
	assert( pObservable );
	if( pObj && strcmp( pObj->toString(), "CTEventItem") == 0 )
	{

		CTEventItem* pEvent = (CTEventItem*)pObj;
		int iIndex = pEvent->GetIndex();
		switch( pEvent->GetID() )
		{
		case CTEventItem::EID_DEL_ITEM:
			{
				for( int i = 0 ;i < TOTAL_EXCHANGE_INVENTORY; ++i )
				{
					if( m_MyItems[i] && m_MyItems[i]->GetIndex() == iIndex )
					{
						RemoveMyItemBySlotIndex( i , false );
						return;
					}
				}
				break;
			}
		case CTEventItem::EID_CHANGE_ITEM :
			{
				CItem* pItem = pEvent->GetItem();
				for( int i = 0 ;i < TOTAL_EXCHANGE_INVENTORY; ++i )
				{
					if( m_MyItems[i] && m_MyItems[i]->GetIndex() == iIndex )
					{
						if( pItem->GetQuantity() < m_MyItems[i]->GetQuantity() )
                            RemoveMyItemBySlotIndex(i,!IsReadyMe());
						return;
					}
				}
				break;
			}
		default:
			break;
		}
	}
	else
	{
		assert( 0 && "pObj is NULL or Invalid Type@CExchange::Update" );
	}

}