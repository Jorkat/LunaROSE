#include "stdafx.h"
#include ".\cskilllistitem.h"
#include "TButton.h"
#include "ResourceMgr.h"
#include "../../Icon/CIconSkill.h"
#include "../../IO_ImageRes.h"
#include "../../interfaceType.h"
#include "../../CToolTipMgr.h"

#include "TDialog.h"
#include "../../../Object.h"
#include "../../CDragItem.h"
#include "../../command/dragcommand.h"
#include "../../../Network/CNetwork.h"
#include "../../it_mgr.h"
#include "../CSkillDlg.h"
#include "../../../GameCommon/Skill.h"
#include "../../../Country.h"
#include "../../CTDrawImpl.h"
#include "../../../GameProc/UseItemDelay.h"
#include "../../../GameProc/SkillCommandDelay.h"
#include "../../RmlUi/LunaRmlSkillLayout.h"
CSkillListItem::CSkillListItem(void)
{
	CResourceMgr* pResMgr = CResourceMgr::GetInstance();

	m_pButton		= new CTButton;
	m_pButton->Create( 0,0, 17, 17, 
		pResMgr->GetImageNID( IMAGE_RES_UI,"UI09_BTN_PLUS_NORMAL" ),
		pResMgr->GetImageNID( IMAGE_RES_UI,"UI09_BTN_PLUS_OVER" ),
		pResMgr->GetImageNID( IMAGE_RES_UI,"UI09_BTN_PLUS_DOWN" ),
		IMAGE_RES_UI 
	);

	m_pButton->SetDisableGrahicID( pResMgr->GetImageNID( IMAGE_RES_UI,"UI09_BTN_PLUS_DISABLE" ));
	m_pButton->SetOffset( 171, 24 );
	m_pButton->SetControlID( 10 );///임의ID Process에서 리턴을 받기 위해서

	m_Slot.SetOffset( 17, 4 );
	m_Slot.SetParent( DLG_TYPE_SKILL );
	m_Slot.SetTooltipType(INFO_STATUS_SIMPLE);


	m_pDragItem = new CDragItem;
	CTCommand* pCmd = new CTCmdDragSkill2QuickBar;
	m_pDragItem->AddTarget( DLG_TYPE_QUICKBAR, pCmd );

	m_Slot.SetDragAvailable();
	m_Slot.SetDragItem( m_pDragItem );

	SetHeight( 44 );
}

CSkillListItem::~CSkillListItem(void)
{
	SAFE_DELETE( m_pDragItem );
	SAFE_DELETE( m_pButton );
	m_Slot.DetachIcon();
}

CIconSkill*	CSkillListItem::GetIcon()
{
	CIcon* pIcon = m_Slot.GetIcon();
	if( pIcon )
		return (CIconSkill*)pIcon;

	return NULL;
}

void CSkillListItem::SetIcon( CIconSkill* pIcon )
{
	m_Slot.DetachIcon();
	m_Slot.AttachIcon( pIcon );
	assert( pIcon );
	if( pIcon )
	{
		CIconSkill* pSkillIcon = (CIconSkill*)pIcon;
		int iSkillSlotIndex = pSkillIcon->GetSkillSlotFromIcon();
		if( iSkillSlotIndex / MAX_LEARNED_SKILL_PER_PAGE == CSkillDLG::TAB_PASSIVE )
			m_Slot.SetDragDisable();
		else 
			m_Slot.SetDragAvailable();

		Update();
	}
}

//--------------------------------------------------------------------------------
/// @brief 스킬에 변경되었을때 호출되어 지는 method( 최초 등록시& 레벨업 )
//--------------------------------------------------------------------------------
void CSkillListItem::Update()
{
	m_strUseAbility.clear();
	CIcon* pIcon = m_Slot.GetIcon();

	if (pIcon != NULL)
	{
		CIconSkill* pSkillIcon =
			(CIconSkill*)pIcon;

		const int iSkillSlotIndex =
			pSkillIcon->GetSkillSlotFromIcon();

		/*
			Alleen de plusknop tonen wanneer deze skill
			daadwerkelijk een volgend level heeft.
		*/
		if (m_pButton)
		{
			if (IsHasNextLevel(iSkillSlotIndex))
				m_pButton->Show();
			else
				m_pButton->Hide();
		}

		RECT rtDraw =
		{
			50,
			25,
			50 + 100,
			25 + 18
		};

		CSkill* pSkill =
			pSkillIcon->GetSkill();

		if (!pSkill || pSkill->GetSkillIndex() <= 0 || pSkill->GetSkillIndex() >= g_SkillList.Get_SkillCNT())
			return;

		const int iSkillNo =
			pSkill->GetSkillIndex();

		int iUseValue = 0;
		std::string strUseAbility;

		for (int i = 0;
			i < SKILL_USE_PROPERTY_CNT;
			++i)
		{
			if (SKILL_USE_PROPERTY(iSkillNo, i))
			{
				iUseValue =
					g_pAVATAR->Skill_ToUseAbilityVALUE(
						iSkillNo,
						i
					);

				strUseAbility.append(
					CStr::Printf(
						"%s:%d",
						CStringManager::GetSingleton().GetAbility(
							SKILL_USE_PROPERTY(iSkillNo, i)
						),
						iUseValue
					)
				);

				strUseAbility.append("   ");
			}
		}

		if (!strUseAbility.empty())
		{
			m_strUseAbility.set_string(
				strUseAbility.c_str(),
				rtDraw,
				FONT_NORMAL
			);
		}
	}
}

void CSkillListItem::Draw()
{
	if( !IsVision() ) return;

	/// 게이지 진행상태를 보여주기 위해서..
	::endSprite();
	::beginSprite( D3DXSPRITE_ALPHABLEND ); 

	m_Slot.Draw();	
	
	CIcon* pIcon = m_Slot.GetIcon();
	if( pIcon )
	{
		CIconSkill* pSkillIcon = (CIconSkill*)pIcon;
		CSkill* pSkill = pSkillIcon->GetSkill();
		
		assert( pSkill );
		
		if( pSkill )
		{
			int iSkillNo = pSkill->GetSkillIndex();
			int iLevel = pSkill->GetSkillLevel();

			CSinglelineString sStrBuf;
			RECT	rtDraw = { 50, 5, 50+110, 5+18 };

			if( pIcon->GetName() )
			{
				if( iLevel <= 0 )
				{
					sStrBuf.set_string( pIcon->GetName(), rtDraw, FONT_NORMAL );
					sStrBuf.draw();					
				}
				else
				{					
					sStrBuf.set_string( CStr::Printf("%s(Lv:%d)", pIcon->GetName(), iLevel ), rtDraw, FONT_NORMAL );
					sStrBuf.draw();					
				}
			}

			m_strUseAbility.draw();
			//m_strUseAbility.draw();
			//char*	pszBuf		= NULL;
			//int		iUseValue	= 0; 

			//SetRect( &rtDraw, 50 , 25 , 50 + 100, 25 + 18 );
			//std::string strUseAbility;
			//			
			//for( int i = 0; i < SKILL_USE_PROPERTY_CNT; ++i )
			//{
			//	if( SKILL_USE_PROPERTY(iSkillNo, i) )
			//	{
			//		iUseValue = g_pAVATAR->Skill_ToUseAbilityVALUE( iSkillNo, i );
			//		strUseAbility.append( CStr::Printf( "%s:%d", CStringManager::GetSingleton().GetAbility( SKILL_USE_PROPERTY(iSkillNo,i) ), iUseValue ) );
			//		strUseAbility.append("   ");
			//		//if( g_pAVATAR->GetCur_AbilityValue(SKILL_USE_PROPERTY( iSkillNo, i)) >= iUseValue )
			//		//{
			//		//	::drawFont( g_GameDATA.m_hFONT[ FONT_NORMAL ], true, ptDraw.x, ptDraw.y, g_dwGREEN ,pszBuf ); 
			//		//	sStrBuf.set_string( pszBuf, rtDraw, FONT_NORMAL );
			//		//}
			//		//else
			//		//{
			//		//	::drawFont( g_GameDATA.m_hFONT[ FONT_NORMAL ], true, ptDraw.x, ptDraw.y, g_dwRED ,pszBuf ); 						
			//		//}
			//		//ptDraw.x += 50;					
			//	}
			//}
			//
			//if( !strUseAbility.empty() )
			//{
			//	sStrBuf.set_string( strUseAbility.c_str(), rtDraw, FONT_NORMAL );
			//	sStrBuf.draw();
			//}
		}
	}
	

	if (m_pButton && m_pButton->IsVision())
		m_pButton->Draw();
}

void CSkillListItem::MoveWindow( POINT pt )
{
	CWinCtrl::MoveWindow( pt );
	m_Slot.MoveWindow( m_sPosition );

	if( m_pButton )
		m_pButton->MoveWindow( m_sPosition );
}

void CSkillListItem::Update( POINT ptMouse )
{
	if( !IsVision() ) return;

	m_Slot.Update( ptMouse );

	if( m_pButton )
	{
		m_pButton->Update( ptMouse );
		CIcon* pIcon = m_Slot.GetIcon();
		if( pIcon )
		{
			CTDialog* pDlg = CTDialog::GetProcessMouseOverDialog();
			if( pDlg && pDlg->GetDialogType() != DLG_TYPE_SKILL)
				return;

		
			if( m_strUseAbility.is_ellipsis() )
			{

				POINT ptPoint = { ptMouse.x - m_sPosition.x , ptMouse.y - m_sPosition.y };

				const RECT& rect_useability = m_strUseAbility.get_rect();

				if( PtInRect( &rect_useability, ptPoint ) )
				{
					CToolTipMgr::GetInstance().RegToolTip( m_sPosition.x , m_sPosition.y + 20, m_strUseAbility.get_string() );
					return;
				}
			}
			
			
			CWinCtrl* pCtrl = CWinCtrl::GetProcessMouseOverCtrl();
			if( pCtrl && pCtrl == m_pButton )
			{
				CIconSkill* pSkillIcon = (CIconSkill*)pIcon;
				
				if( IsHasNextLevel( pSkillIcon->GetSkillSlotFromIcon() ) )
				{
					int iNeedSkillPoint = g_pAVATAR->Get_NeedPoint2SkillUP( pSkillIcon->GetSkillSlotFromIcon() );
					int iRequireJuly    = SKILL_LEVELUP_NEED_ZULY( pSkillIcon->GetSkillIndex() + 1) * 100;
					int iRequireLevel   = SKILL_NEED_ABILITY_VALUE( pSkillIcon->GetSkillIndex() + 1, 0 );

					CInfo Info;
					Info.Clear();
					
					DWORD text_color = g_dwWHITE;

					///필요 SP
					if( iNeedSkillPoint > g_pAVATAR->GetCur_SkillPOINT() )
						text_color = g_dwRED;
					else
						text_color = g_dwWHITE;
					Info.AddString(
						CStr::Printf(
							"%s: %d",
							STR_REQUIRE_SP,
							iNeedSkillPoint
						),
						text_color,
						g_GameDATA.m_hFONT[FONT_NORMAL],
						DT_LEFT,
						false
					);

					if( CCountry::GetSingleton().IsApplyNewVersion() )
					{
						//필요 줄리
						if( iRequireJuly > g_pAVATAR->Get_MONEY() )
							text_color = g_dwRED;
						else
							text_color = g_dwWHITE;

						Info.AddString(
							CStr::Printf(
								"%s: %d",
								STR_REQUIRE_JULY,
								iRequireJuly
							),
							text_color,
							g_GameDATA.m_hFONT[FONT_NORMAL],
							DT_LEFT,
							false
						);
						
						//필요 레벨
						if( iRequireLevel > g_pAVATAR->Get_LEVEL() )
							text_color = g_dwRED;
						else
							text_color = g_dwWHITE;

						Info.AddString(
							CStr::Printf(
								"%s: %d",
								STR_REQUIRE_LEVEL,
								iRequireLevel
							),
							text_color,
							g_GameDATA.m_hFONT[FONT_NORMAL],
							DT_LEFT,
							false
						);
					}

					POINT ptDraw = ptMouse;
					ptDraw.y -= Info.GetHeight();
					Info.SetPosition( ptDraw );
					CToolTipMgr::GetInstance().RegistInfo( Info );

				}
			}
		}
	}
}

void CSkillListItem::Show()
{
	CWinCtrl::Show();
	m_Slot.Show();

	if (!m_pButton)
		return;

	CIconSkill* pSkillIcon = GetIcon();

	if (pSkillIcon &&
		IsHasNextLevel(
			pSkillIcon->GetSkillSlotFromIcon()
		))
	{
		m_pButton->Show();
	}
	else
	{
		m_pButton->Hide();
	}
}

void CSkillListItem::Hide()
{
	CWinCtrl::Hide();
	m_Slot.Hide();
	if( m_pButton )
		m_pButton->Hide();
}

unsigned CSkillListItem::Process( unsigned uiMsg, WPARAM wParam, LPARAM lParam )
{
	if( !IsVision() ) return 0;
	if( m_Slot.Process( uiMsg, wParam, lParam ) )
		return GetControlID();

	if (m_pButton &&
		m_pButton->IsVision() &&
		m_pButton->Process(uiMsg, wParam, lParam))
	{
		if( uiMsg == WM_LBUTTONUP )///서버에 Level Up을 요청한다.그전에 레벨업이 가능한지 한번더 체크할것
		{
			CIcon* pIcon = m_Slot.GetIcon();
			if( pIcon )
			{
				CIconSkill* pSkillIcon = (CIconSkill*)pIcon;			
				if( IsValidLevelUp( pSkillIcon->GetSkillSlotFromIcon() )  )
					g_pNet->Send_cli_SKILL_LEVELUP_REQ( (BYTE)pSkillIcon->GetSkillSlotFromIcon() );
				else
					g_itMGR.AppendChatMsg( m_error_msg.c_str(), IT_MGR::CHAT_TYPE_SYSTEM );
			}
		}
		return GetControlID();
	}

	return 0;
}

bool CSkillListItem::IsHasNextLevel( int iSkillSlotIdx )
{
	if( !g_pAVATAR || iSkillSlotIdx < 0 || iSkillSlotIdx >= MAX_LEARNED_SKILL_CNT ) 
		return false;

	short nSkillIDX = g_pAVATAR->m_Skills.m_nSkillINDEX[iSkillSlotIdx];
	if (nSkillIDX <= 0 || nSkillIDX + 1 >= g_SkillList.Get_SkillCNT()) return false;

	///스킬레벨이 10이상이거나 필요 포인트보다 현재 포인트가 적다면 false
	if ( SKILL_1LEV_INDEX( nSkillIDX) != SKILL_1LEV_INDEX( nSkillIDX + 1 ) ||
		 SKILL_LEVEL( nSkillIDX ) + 1   != SKILL_LEVEL( nSkillIDX + 1) ) 
	{
		//g_itMGR.AppendChatMsg( STR_CANT_LEVELUP, IT_MGR::CHAT_TYPE_SYSTEM  );		
		m_error_msg = STR_CANT_LEVELUP;
		return false;
	}
	return true;
}

bool CSkillListItem::IsValidLevelUp( int iSkillSlotIdx )
{
	if( !g_pAVATAR || iSkillSlotIdx < 0 || iSkillSlotIdx >= MAX_LEARNED_SKILL_CNT ) 
		return false;

	short nSkillIDX = g_pAVATAR->m_Skills.m_nSkillINDEX[iSkillSlotIdx];
	if (nSkillIDX <= 0 || nSkillIDX + 1 >= g_SkillList.Get_SkillCNT()) return false;

	///스킬레벨이 10이상이거나 필요 포인트보다 현재 포인트가 적다면 false
	if ( SKILL_1LEV_INDEX( nSkillIDX) != SKILL_1LEV_INDEX( nSkillIDX + 1 ) ||
		 SKILL_LEVEL( nSkillIDX ) + 1   != SKILL_LEVEL( nSkillIDX + 1) ) 
	{
		//g_itMGR.AppendChatMsg( STR_CANT_LEVELUP, IT_MGR::CHAT_TYPE_SYSTEM  );		
		m_error_msg = STR_CANT_LEVELUP;
		return false;
	}

/*	if( g_pAVATAR->Get_NeedPoint2SkillUP( iSkillSlotIdx ) <= 0 )
	{
		g_itMGR.AppendChatMsg( STR_CANT_LEVELUP, IT_MGR::CHAT_TYPE_SYSTEM );		
		return false;
	}
*/
	if( g_pAVATAR->Get_NeedPoint2SkillUP( iSkillSlotIdx ) > g_pAVATAR->GetCur_SkillPOINT() )
	{
		//g_itMGR.AppendChatMsg( STR_NOT_ENOUGH_SKILLPOINT,IT_MGR::CHAT_TYPE_SYSTEM );	
		m_error_msg = STR_NOT_ENOUGH_SKILLPOINT;
		return false;
	}


	int iNeedAbilityType = 0;
	for( int i = 0; i < SKILL_NEED_ABILITY_TYPE_CNT; ++i)
	{
		iNeedAbilityType  = SKILL_NEED_ABILITY_TYPE( nSkillIDX,i );
		if( iNeedAbilityType )
		{
			if( g_pAVATAR->Get_AbilityValue( iNeedAbilityType ) < SKILL_NEED_ABILITY_VALUE( nSkillIDX, i ))
			{
				//g_itMGR.AppendChatMsg( CStr::Printf(STR_NEED_ABILITY, 
				//	CStringManager::GetSingleton().GetAbility( iNeedAbilityType ),
				//	SKILL_NEED_ABILITY_VALUE( nSkillIDX, i ) ),
				//	IT_MGR::CHAT_TYPE_SYSTEM
				//);		
				m_error_msg = CStr::Printf(STR_NEED_ABILITY, 
					CStringManager::GetSingleton().GetAbility( iNeedAbilityType ),
					SKILL_NEED_ABILITY_VALUE( nSkillIDX, i ) );
				return false;
			}
		}
	}
	return true;
}


bool CSkillListItem::RmlValid()
{
    CIconSkill* icon = GetIcon();
    if (!g_pAVATAR || !icon) return false;
    const int slot = icon->GetSkillSlotFromIcon();
    if (slot < 0 || slot >= MAX_LEARNED_SKILL_CNT) return false;
    const int skill = icon->GetSkillIndex();
    return skill > 0 && skill < g_SkillList.Get_SkillCNT();
}

bool CSkillListItem::RmlHasNext()
{
    return RmlValid() && IsHasNextLevel(GetIcon()->GetSkillSlotFromIcon());
}

void CSkillListItem::RmlPlace(POINT iconPos)
{
    // Do not change the stored XML row or slot offsets. The native
    // CZListBox can restore its original positions without new XML.
    const POINT offset = m_Slot.GetOffset();
    POINT parent = {iconPos.x-offset.x,iconPos.y-offset.y};
    m_Slot.MoveWindow(parent);
}

std::string CSkillListItem::RmlMeta()
{
    std::string result;
    if (!RmlValid()) return result;
    const int skill = GetIcon()->GetSkillIndex();
    const int level = SKILL_LEVEL(skill);
    if (level > 0)
        result = "Lv. " + std::to_string(level);
    for (int i=0;i<SKILL_USE_PROPERTY_CNT;++i)
    {
        const int prop = SKILL_USE_PROPERTY(skill,i);
        if (!prop) continue;
        const char* name = CStringManager::GetSingleton().GetAbility(prop);
        if (!name || !*name) continue;
        if (!result.empty()) result += "  |  ";
        result += name;
        result += ": ";
        result += std::to_string(g_pAVATAR->Skill_ToUseAbilityVALUE(skill,i));
    }
    return result;
}

float CSkillListItem::RmlCooldown()
{
    using LunaRmlSkill::CooldownRatio;
    if (!RmlValid()) return 0.0f;
    CSkill* skill = GetIcon()->GetSkill();
    if (!skill) return 0.0f;
    const int index = skill->GetSkillIndex();
    if (CCountry::GetSingleton().IsUseItemDelayNewVersion())
    {
        const int group = SKILL_RELOAD_TYPE(index);
        return group
            ? CooldownRatio(g_UseSkillDelay.GetUseItemDelay(group),
                g_CurSkillDelayTick.GetUseItemDelay(group))
            : CooldownRatio(g_SoloSkillDelayTick.GetUseItemDelay(index),
                g_SkillList.GetDelayTickCount(index));
    }
    const float own = CooldownRatio(float(skill->GetSkillDelayTime()),
        float(SKILL_RELOAD_TIME(index))*200.0f);
    CSkillCommandDelay& global = CSkillCommandDelay::GetSingleton();
    const float shared = global.CanCastSkill() ? 0.0f :
        CooldownRatio(float(100-global.GetSkillCommandDelayProgressRatio()),100.0f);
    return own > shared ? own : shared;
}

void CSkillListItem::RmlDrawIcon(POINT pos)
{
    if (!RmlValid()) return;
    CSkill* skill = GetIcon()->GetSkill();
    if (!skill) return;
    const int graphic = SKILL_ICON_NO(skill->GetSkillIndex());
    CImageRes* res = CImageResManager::GetSingleton().GetImageRes(IMAGE_RES_SKILL_ICON);
    if (!res || graphic < 0 || graphic >= res->GetSpriteCount()) return;
    stTexture* texture = res->GetTexture(graphic);
    if (!texture || !texture->m_Texture || !res->GetSprite(graphic)) return;

    // Always use the actual skill atlas through the ordinary sprite path.
    // The RML row shows cooldown separately: no legacy DrawCover or
    // skilldelay.dds overlay (and no begin/endSprite inside the list).
    const DWORD color = skill->IsEnable() ? D3DCOLOR_RGBA(255,255,255,255)
        : D3DCOLOR_RGBA(128,128,128,255);
    g_DrawImpl.Draw(pos.x,pos.y,IMAGE_RES_SKILL_ICON,graphic,color);
}

unsigned CSkillListItem::RmlProcessIcon(UINT msg,WPARAM wParam,LPARAM lParam)
{
    if (!RmlValid()) return 0;
    return m_Slot.Process(msg,wParam,lParam);
}

void CSkillListItem::RmlUpdateIcon(POINT mouse)
{
    if (RmlValid()) m_Slot.Update(mouse);
    else m_Slot.ResetClicked();
}

void CSkillListItem::RmlResetIcon()
{
    m_Slot.ResetClicked();
}

void CSkillListItem::RmlLevelUp()
{
    if (!RmlHasNext()) return;
    const int slot = GetIcon()->GetSkillSlotFromIcon();
    if (IsValidLevelUp(slot))
        g_pNet->Send_cli_SKILL_LEVELUP_REQ((BYTE)slot);
    else
        g_itMGR.AppendChatMsg(m_error_msg.c_str(),IT_MGR::CHAT_TYPE_SYSTEM);
}

void CSkillListItem::RmlTooltip(POINT mouse,bool levelUp)
{
    if (!RmlValid()) return;
    CInfo info;
    CIconSkill* icon = GetIcon();
    const int skill = icon->GetSkillIndex();

    if (levelUp && RmlHasNext())
    {
        const int points = g_pAVATAR->Get_NeedPoint2SkillUP(icon->GetSkillSlotFromIcon());
        info.AddString(CStr::Printf("%s: %d",STR_REQUIRE_SP,points),
            points > g_pAVATAR->GetCur_SkillPOINT() ? g_dwRED : g_dwWHITE,
            g_GameDATA.m_hFONT[FONT_NORMAL],DT_LEFT,false);
        if (CCountry::GetSingleton().IsApplyNewVersion())
        {
            const long long zuly = static_cast<long long>(SKILL_LEVELUP_NEED_ZULY(skill+1))*100;
            const int level = SKILL_NEED_ABILITY_VALUE(skill+1,0);
            info.AddString(CStr::Printf("%s: %I64d",STR_REQUIRE_JULY,zuly),
                zuly > g_pAVATAR->Get_MONEY() ? g_dwRED : g_dwWHITE,
                g_GameDATA.m_hFONT[FONT_NORMAL],DT_LEFT,false);
            info.AddString(CStr::Printf("%s: %d",STR_REQUIRE_LEVEL,level),
                level > g_pAVATAR->Get_LEVEL() ? g_dwRED : g_dwWHITE,
                g_GameDATA.m_hFONT[FONT_NORMAL],DT_LEFT,false);
        }
    }
    else
    {
        // This is the same CInfo / tooltip-manager path as inventory.
        // Basic-tab skills always include their descriptions; active and
        // passive skills retain the original right-button detail mode.
        const DWORD mode = icon->GetSkillSlotFromIcon()/MAX_LEARNED_SKILL_PER_PAGE
            == CSkillDLG::TAB_BASIC ? INFO_STATUS_DETAIL : INFO_STATUS_SIMPLE;
        icon->GetToolTip(info,DLG_TYPE_SKILL,mode);
        if (info.IsEmpty())
        {
            const char* name = icon->GetName();
            info.AddString(name && *name ? name : "Skill",g_dwYELLOW,
                g_GameDATA.m_hFONT[FONT_NORMAL_BOLD],DT_LEFT,false);
        }
    }
    if (!info.IsEmpty())
    {
        mouse.x += 20;
        info.SetPosition(mouse);
        CToolTipMgr::GetInstance().RegistInfo(info);
    }
}
