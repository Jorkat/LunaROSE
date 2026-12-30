#include "stdafx.h"
#include ".\cseparate.h"
#include "../GameCommon/Item.h"
#include "../interface/it_mgr.h"
#include "../Common/CItem.h"
#include "../Common/IO_STB.h"
#include "../Network/CNetwork.h"
#include "event/CTEventItem.h"
#include "../Common/Calculation.h"
#include "LunaSeparationPreview.h"
CSeparate::CSeparate(void)
{
	m_pMaterialItem = NULL;///ｺﾐｸｮ ﾇﾏｰ暲ﾚ ﾇﾏｴﾂ ｾﾆﾀﾌﾅﾛ
	m_iRequireMp    = 0;
    m_iRequireMoney = 0;
    m_iType = TYPE_NONE;
	m_wNpcSvrIdx    = 0;
	m_iSkillSlotIdx = 0;
	m_bWaitServerReply = false;
}

CSeparate::~CSeparate(void)
{

}

CSeparate& CSeparate::GetInstance()
{
	static CSeparate s_Instance;
	return s_Instance;
}

void CSeparate::Update( CObservable* pObservable, CTObject* pObj )
{
	assert( pObservable );
	assert( pObj );

	if( m_pMaterialItem && pObj && strcmp( pObj->toString(), "CTEventItem") == 0  )
	{
		CTEventItem* pEvent = (CTEventItem*)pObj;
		int iIndex = pEvent->GetIndex();
		if( pEvent->GetID() == CTEventItem::EID_DEL_ITEM || 
			pEvent->GetID() == CTEventItem::EID_CHANGE_ITEM )
		{
			if( iIndex == m_pMaterialItem->GetIndex() )
			{
				m_bWaitServerReply = false;

				m_Event.SetID( CTEventSeparate::EID_REMOVE_MATERIAL_ITEM );
				SetChanged();
				NotifyObservers( &m_Event );
				delete m_pMaterialItem;
				m_pMaterialItem = NULL;

				std::vector< CItem* >::iterator iter;
				int iIndex = 0;
				for( iter = m_pItems.begin(); iter != m_pItems.end(); ++iIndex )
				{
					m_Event.SetID( CTEventSeparate::EID_REMOVE_OUTPUT_ITEM );
					m_Event.SetIndex( iIndex );
					SetChanged();
					NotifyObservers( &m_Event );

					delete *iter;
					iter = m_pItems.erase( iter );
				}
			}
		}
	}
}

void CSeparate::RemoveItem()
{
    // Keep the submitted target and costs alive until the original reply.
    if(m_bWaitServerReply) return;
//	assert( m_pMaterialItem );
	if( m_pMaterialItem )
	{
		m_Event.SetID( CTEventSeparate::EID_REMOVE_MATERIAL_ITEM );
		SetChanged();
		NotifyObservers( &m_Event );
		delete m_pMaterialItem;
		m_pMaterialItem = NULL;
	}

	std::vector< CItem* >::iterator iter;
	int iIndex = 0;
	for( iter = m_pItems.begin(); iter != m_pItems.end(); ++iIndex )
	{
		m_Event.SetID( CTEventSeparate::EID_REMOVE_OUTPUT_ITEM );
		m_Event.SetIndex( iIndex );
		SetChanged();
		NotifyObservers( &m_Event );

		delete *iter;
		iter = m_pItems.erase( iter );
	}

	m_iRequireMoney = 0;
}

namespace
{
    bool ValidSeparateItem(int type,int no)
    {
        return type>=ITEM_TYPE_FACE_ITEM&&type<=ITEM_TYPE_RIDE_PART&&
            g_pTblSTBs[type]&&g_pTblSTBs[type]->m_ppDATA&&
            no>0&&no<g_pTblSTBs[type]->m_nDataCnt&&g_pTblSTBs[type]->m_ppDATA[no];
    }
}

void CSeparate::SetItem( CItem* pItem )
{
    if(!pItem||m_bWaitServerReply) return;
    tagITEM& item=pItem->GetItem();
    if(item.IsEmpty()||!ValidSeparateItem(item.GetTYPE(),item.GetItemNO())||!item.IsEnableSeparate())
    {
        g_itMGR.OpenMsgBox(STR_ITEM_CANT_SEPARATED);
        return;
    }

    using namespace LunaSeparationPreview;
    const bool gem=!item.IsEnableDupCNT()&&item.HasSocket()&&item.GetGemNO()>300;
    const int quality=ITEM_QUALITY(item.GetTYPE(),item.GetItemNO());
    tagITEM outputs[Slots];
    Range ranges[Slots]={};
    int count=0,mp=0,money=0;
    if(gem)
    {
        const int no=item.GetGemNO();
        if(!ValidSeparateItem(ITEM_TYPE_GEM,no))
        {
            g_itMGR.OpenMsgBox(STR_CANT_SEPARATE);
            return;
        }
        // The server retains the actual equipment, clearing only its gem.
        outputs[0]=item;
        outputs[0].m_nGEM_OP=0;
        outputs[1].Init(ITEM_TYPE_GEM*1000+no,1);
        ranges[0]={1,1};ranges[1]={1,1};
        count=2;
        const int gemQuality=ITEM_QUALITY(ITEM_TYPE_GEM,no);
        mp=CCal::GetMP_WhenBreakupGEM(quality,gemQuality);
        money=CCal::GetMONEY_WhenBreakupGEM(quality,gemQuality);
    }
    else
    {
        const int product=ITEM_PRODUCT_IDX(item.GetTYPE(),item.GetItemNO());
        if(product<=0||product>=g_TblPRODUCT.m_nDataCnt||
            !g_TblPRODUCT.m_ppDATA||!g_TblPRODUCT.m_ppDATA[product]||g_TblPRODUCT.m_nColCnt<10)
        {
            g_itMGR.OpenMsgBox(STR_CANT_SEPARATE);
            return;
        }
        for(int step=0;step<Slots;++step)
        {
            int code=PRODUCT_NEED_ITEM_NO(product,step);
            if(step==0&&PRODUCT_RAW_MATERIAL(product))
            {
                const int rawNo=RawMaterialNo(PRODUCT_RAW_MATERIAL(product),quality);
                if(!ValidSeparateItem(ITEM_TYPE_NATURAL,rawNo))
                {
                    g_itMGR.OpenMsgBox(STR_CANT_SEPARATE);
                    return;
                }
                code=ITEM_TYPE_NATURAL*1000+rawNo;
            }
            if(!code) break; // Server stops at the first missing recipe step.
            const int type=code/1000,no=code%1000;
            if(!ValidSeparateItem(type,no))
            {
                g_itMGR.OpenMsgBox(STR_CANT_SEPARATE);
                return;
            }
            const bool equip=item.IsEquipITEM();
            const Range range=MaterialRange(PRODUCT_NEED_ITEM_CNT(product,step),equip,
                equip?item.GetDurability():0,equip?item.GetLife():100);
            if(range.high<=0) continue;
            outputs[count].Init(code,1);
            // The icon shows the maximum, and the Rml row displays the range.
            if(outputs[count].IsEnableDupCNT()) outputs[count].m_uiQuantity=range.high;
            ranges[count]=range;
            ++count;
        }
        if(!count)
        {
            g_itMGR.OpenMsgBox(STR_CANT_SEPARATE);
            return;
        }
        mp=CCal::GetMP_WhenBreakupMAT(quality);
        money=CCal::GetMONEY_WhenBreakupMAT(quality);
    }

    // Only replace the previous selection after the new preview is valid.
    RemoveItem();
    m_iType=gem?TYPE_SEPARATE:TYPE_DECOMPOSITION;
    m_iRequireMp=mp;
    m_iRequireMoney=money;
    m_pMaterialItem=new CItemFragment(pItem);
    if(item.IsEnableDupCNT()) m_pMaterialItem->SetQuantity(1);
    m_Event.SetID(CTEventSeparate::EID_SET_MATERIAL_ITEM);
    m_Event.SetItem(m_pMaterialItem);
    SetChanged();
    NotifyObservers(&m_Event);
    for(int i=0;i<count;++i)
    {
        m_minimum[i]=ranges[i].low;
        m_maximum[i]=ranges[i].high;
        CItem* output=new CItem(&outputs[i]);
        m_pItems.push_back(output);
        m_Event.SetID(CTEventSeparate::EID_SET_OUTPUT_ITEM);
        m_Event.SetIndex(i);
        m_Event.SetItem(output);
        SetChanged();
        NotifyObservers(&m_Event);
    }
}

int CSeparate::GetRequireMp()
{
    return m_iRequireMp;
}

void CSeparate::Send_CRAFT_BREAKUP_REQ()
{
	if( m_bWaitServerReply ) return;

	assert( m_pMaterialItem );
	if( m_pMaterialItem )
	{
		if( m_iSkillSlotIdx && m_wNpcSvrIdx == 0 )
		{
			g_pNet->Send_cli_CRAFT_BREAKUP_REQ( 
				CRAFT_BREAKUP_USE_SKILL, 
				m_iSkillSlotIdx, 
				m_pMaterialItem->GetIndex() 
			);
			m_bWaitServerReply = true;
		}
		else if( m_wNpcSvrIdx && m_iSkillSlotIdx == 0)
		{
			g_pNet->Send_cli_CRAFT_BREAKUP_REQ( 
				CRAFT_BREAKUP_FROM_NPC, 
				m_wNpcSvrIdx, 
				m_pMaterialItem->GetIndex() 
			);
			m_bWaitServerReply = true;
		}
		else
		{
			assert( 0 && "Invalid BreakUp Req Type" );
		}
	}
}

void CSeparate::SetSkillSlotIdx( int iSkillSlotIdx )
{
    if(m_bWaitServerReply) return;
	m_iSkillSlotIdx = iSkillSlotIdx;
	m_wNpcSvrIdx    = 0;
}

void CSeparate::SetNpcSvrIdx( WORD wNpcSvrIdx )
{
    if(m_bWaitServerReply) return;
	m_wNpcSvrIdx    = wNpcSvrIdx;
	m_iSkillSlotIdx = 0;
}

WORD CSeparate::GetNpcSvrIdx()
{
	return m_wNpcSvrIdx;
}

int CSeparate::GetType()
{
	if( m_iSkillSlotIdx && m_wNpcSvrIdx == 0 )
		return TYPE_SKILL;
	else if( m_wNpcSvrIdx && m_iSkillSlotIdx == 0)
		return TYPE_NPC;

	return TYPE_NONE;
}
int CSeparate::GetRequireMoney()
{
	return m_iRequireMoney;
}