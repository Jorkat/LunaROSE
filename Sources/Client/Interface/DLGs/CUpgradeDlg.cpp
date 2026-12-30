#include "stdafx.h"
#include ".\cupgradedlg.h"
#include "subclass/CUpgradeDlgStateNormal.h"
#include "subclass/CUpgradeDlgStateWait.h"
#include "subclass/CUpgradeDlgStateResult.h"
#include "../../GameData/Event/CTEventUpgrade.h"
#include "../../GameData/CUpgrade.h"
#include "../../GameCommon/Item.h"
#include "../CDragItem.h"
#include "../command/dragcommand.h"
#include "../../object.h"
#include "../../Common/io_stb.h"
#include "../../CApplication.h"
#include "../../Misc/GameUtil.h"
#include "../Icon/CIconItem.h"
#include "TCommand.h"
#include "../RmlUi/LunaRmlRefine.h"


CUpgradeDlg::CUpgradeDlg( int iType )
{
	m_pStates[STATE_NORMAL] = new CUpgradeDlgStateNormal(this);
	m_pStates[STATE_WAIT]	= new CUpgradeDlgStateWait;
	m_pStates[STATE_RESULT]	= new CUpgradeDlgStateResult(this);

	m_pCurrState = m_pStates[STATE_NORMAL];

	POINT pt;

	pt.x = 169;pt.y = 99;

	m_pDragItemTarget = new CDragItem;
	CTCommand* pCmd = new CTCmdDragTakeoutTargetItemFromUpgradeDlg;
	m_pDragItemTarget->AddTarget( CDragItem::TARGET_ALL, pCmd );
	m_pDragItemTarget->AddTarget( iType, NULL );

	m_TargetItemSlot.SetOffset( pt );
	m_TargetItemSlot.SetParent( iType );
	m_TargetItemSlot.SetDragAvailable();
	m_TargetItemSlot.SetDragItem( m_pDragItemTarget );


	pt.x = 169; pt.y = 172;
	m_pDragItemMaterial = new CDragItem;;

	pCmd = new CTCmdDragTakeoutMaterialItemFromUpgradeDlg;
	m_pDragItemMaterial->AddTarget( CDragItem::TARGET_ALL, pCmd );
	m_pDragItemMaterial->AddTarget( iType, NULL );

	
	for(int i = 0 ; i < 3; ++i )
	{
		m_MaterialSlots[i].SetOffset( pt );
		m_MaterialSlots[i].SetParent( iType );
		m_MaterialSlots[i].SetDragAvailable();
		m_MaterialSlots[i].SetDragItem( m_pDragItemMaterial );

		pt.y += 46;
	}

	SetDialogType( iType );

}

CUpgradeDlg::~CUpgradeDlg(void)
{
	SAFE_DELETE( m_pDragItemTarget );
	SAFE_DELETE( m_pDragItemMaterial );


	SAFE_DELETE( m_pStates[STATE_NORMAL] );
	SAFE_DELETE( m_pStates[STATE_WAIT] );
	SAFE_DELETE( m_pStates[STATE_RESULT] );

	m_pCurrState = NULL;
}

void CUpgradeDlg::ChangeState( int iID )
{
	assert( iID >= 0 && iID < STATE_MAX );
	if(  iID >= 0 && iID < STATE_MAX   )
	{
        ResetRmlClicks();
        m_rmlPressed=m_rmlHover=LunaRmlRefine::None;
		m_pCurrState->Leave();
		m_pCurrState = m_pStates[iID];
		m_pCurrState->Enter();
	}
}

void CUpgradeDlg::Update( POINT ptMouse )
{
	if( !IsVision() ) return;
    if(m_rmlActive&&(!LunaRmlDx9::IsReady()||!LunaRmlRefine::Fits(::getScreenWidth(),::getScreenHeight())))
        RestoreRml();
    if(m_rmlActive) UpdateRml(ptMouse);
    else CTDialog::Update(ptMouse);
    if(!IsVision()) return;


	if( CUpgrade::GetInstance().GetType() == CUpgrade::TYPE_NPC )
	{
		WORD wNpcSvrIdx = CUpgrade::GetInstance().GetNpcSvrIdx();
		CObjCHAR* pNpc = g_pObjMGR->Get_ClientCharOBJ( wNpcSvrIdx, false );
		if( !( pNpc && g_pAVATAR && g_pAVATAR->IsInRANGE( pNpc, AVT_CLICK_EVENT_RANGE )) )
		{
			CUpgrade::GetInstance().RemoveTargetItem();
			Hide();
			return;
		}
	}

	m_pCurrState->Update( ptMouse );

	m_TargetItemSlot.Update( ptMouse );
	for( int i = 0 ; i < 3; ++i )
		m_MaterialSlots[i].Update( ptMouse );

}

void CUpgradeDlg::Draw()
{
	if( !IsVision() ) return;
    const bool rml=DrawRml();
    if(!rml)
    {
        CTDialog::Draw();
        m_pCurrState->Draw();
    }

	m_TargetItemSlot.Draw();
	for( int i = 0 ; i < 3; ++i )
		m_MaterialSlots[i].Draw();

    if(rml) return;

	D3DXMATRIX mat;	
	D3DXMatrixTranslation( &mat, (float)m_sPosition.x, (float)m_sPosition.y,0.0f);
	::setTransformSprite( mat );


	CUpgrade& Upgrade = CUpgrade::GetInstance();
	if( Upgrade.GetTargetItemName() )
	{
		RECT rcTargetItemName = { 40, 122, 40 + 110, 122 + 18 };
		drawFont( g_GameDATA.m_hFONT[ FONT_NORMAL ], true, &rcTargetItemName ,g_dwWHITE,DT_CENTER, Upgrade.GetTargetItemName() );
	}

	RECT  rcDraw = { 27, 189, 27  + 88, 189 + 18 };
	RECT  rcDrawCount = { 115, 189, 145, 205 };


	for( int i = 0; i < 3; ++i )
	{
		if( Upgrade.GetRequireMaterialName( i ) )
		{
			drawFont( g_GameDATA.m_hFONT[ FONT_NORMAL ], true, &rcDraw ,g_dwWHITE,DT_CENTER, Upgrade.GetRequireMaterialName( i ) );
			drawFontf( g_GameDATA.m_hFONT[ FONT_NORMAL ], true, &rcDrawCount ,DT_RIGHT, "%d", Upgrade.GetRequireMaterialCount( i ) );
			
		}
		rcDraw.top		+= 47;
		rcDraw.bottom	+= 47;
		rcDrawCount.top += 47;
		rcDrawCount.bottom += 47;
	}

	///Text Draw
	SetRect( &rcDraw, 79,379,79+34,379+15 );
	drawFontf( g_GameDATA.m_hFONT[ FONT_NORMAL ], true, &rcDraw ,g_dwWHITE,DT_RIGHT,"%d", Upgrade.GetSuccessProb() );

	SetRect( &rcDraw, 176,379,176+34,379+15 );
	switch( Upgrade.GetType() )
	{
	case CUpgrade::TYPE_SKILL:
		drawFontf( g_GameDATA.m_hFONT[ FONT_NORMAL ], true, &rcDraw ,g_dwWHITE,DT_RIGHT,"%d", Upgrade.GetRequireMp() );
		break;
	case CUpgrade::TYPE_NPC:
		drawFontf( g_GameDATA.m_hFONT[ FONT_NORMAL ], true, &rcDraw ,g_dwWHITE,DT_RIGHT,"%d", Upgrade.GetRequireMoney() );
		break;
	default:
		break;
	}
	
}

unsigned CUpgradeDlg::Process( unsigned uiMsg, WPARAM wParam, LPARAM lParam )
{
	if( !IsVision() ) return 0;
    if(m_rmlActive)
    {
        if(LunaRmlDx9::IsReady()&&LunaRmlRefine::Fits(::getScreenWidth(),::getScreenHeight()))
        {
            // The original wait/result states consume input until their server
            // result/confirmation has finished.
            if(m_pCurrState!=m_pStates[STATE_NORMAL])
                return m_pCurrState->Process(uiMsg,wParam,lParam);
            return ProcessRml(uiMsg,wParam,lParam);
        }
        RestoreRml();
    }
	return m_pCurrState->Process( uiMsg, wParam, lParam );
}

void CUpgradeDlg::Update( CObservable* pObservable, CTObject* pObj )
{
	assert( pObservable );
	assert( pObj );
	if( pObj == NULL ) return;

	assert( strcmp(pObj->toString(),"Upgrade") == 0 );
	if( strcmp(pObj->toString(),"Upgrade") ) return;

	CTEventUpgrade* pEvent = (CTEventUpgrade*)pObj;
	switch( pEvent->GetID() )
	{
	case CTEventUpgrade::EID_REMOVE_MATERIALITEM:
		{
			int iIndex = pEvent->GetIndex();
			assert( iIndex >= 0 && iIndex < 3 );
			if( iIndex >= 0 && iIndex < 3 )
			{
				assert( m_MaterialSlots[iIndex].GetIcon() );
				m_MaterialSlots[iIndex].DetachIcon();
			}
			break;
		}
	case CTEventUpgrade::EID_REMOVE_TARGETITEM:
		{
			assert( m_TargetItemSlot.GetIcon() );
			m_TargetItemSlot.DetachIcon();
			break;
		}
	case CTEventUpgrade::EID_SET_MATERIALiTEM:
		{
			int iIndex = pEvent->GetIndex();
			assert( iIndex >= 0 && iIndex < 3 );
			if( iIndex >= 0 && iIndex < 3 )
			{
				assert( m_MaterialSlots[iIndex].GetIcon() == NULL );
				m_MaterialSlots[iIndex].AttachIcon( pEvent->GetItem()->CreateItemIcon() );
			}
			break;
		}
	case  CTEventUpgrade::EID_SET_TARGETITEM:
		{
			assert( m_TargetItemSlot.GetIcon() == NULL );
			if( m_TargetItemSlot.GetIcon() == NULL )
				m_TargetItemSlot.AttachIcon( pEvent->GetItem()->CreateItemIcon() );

			break;
		}
	case CTEventUpgrade::EID_RECEIVE_RESULT:
		{
			ChangeState( STATE_RESULT );
			break;
		}
	default:
		break;
	}
}
void CUpgradeDlg::MoveWindow( POINT pt )
{
	CTDialog::MoveWindow( pt );
	m_TargetItemSlot.MoveWindow( m_sPosition );
	int i = 0;
	for( i = 0 ; i < 3; ++i )
		m_MaterialSlots[i].MoveWindow( m_sPosition );

	for( i = 0 ; i < STATE_MAX; ++i )
		m_pStates[i]->MoveWindow( m_sPosition );;
}

void CUpgradeDlg::Show()
{
	CTDialog::Show();
	switch( CUpgrade::GetInstance().GetType() )
	{
	case CUpgrade::TYPE_SKILL:
		HideChild( IID_TEXT_COST );
		break;
	default:
		break;
	}
}

void CUpgradeDlg::Hide()
{
    RestoreRml();
    ResetRmlClicks();
	CTDialog::Hide();
	CUpgrade::GetInstance().RemoveTargetItem();
}

// Phase 31: Refine shell. Original slots, observer, server request and
// normal/wait/result state transitions remain authoritative.
void CUpgradeDlg::ResetRmlClicks()
{
    m_TargetItemSlot.ResetClicked();
    for(auto& slot:m_MaterialSlots) slot.ResetClicked();
}

unsigned CUpgradeDlg::MaterialMask() const
{
    unsigned mask=0;
    auto& upgrade=CUpgrade::GetInstance();
    for(int i=0;i<LunaRmlRefine::Materials;++i)
        if(upgrade.GetRequireMaterialName(i)||upgrade.GetRequireMaterialCount(i)>0)
            mask|=1u<<i;
    return mask;
}

void CUpgradeDlg::ApplyRml(int rows)
{
    using namespace LunaRmlRefine;
    if(m_rmlActive) {m_rmlRows=rows;SetHeight(Height(rows));return;}
    ResetRmlClicks();
    m_rmlOldWidth=GetWidth();m_rmlOldHeight=GetHeight();
    m_rmlOldTarget=m_TargetItemSlot.GetOffset();
    m_TargetItemSlot.SetOffset(TargetPoint.x,TargetPoint.y);
    for(int i=0;i<Materials;++i)
    {
        m_rmlOldMaterials[i]=m_MaterialSlots[i].GetOffset();
        const auto p=MaterialPoint(i);
        m_MaterialSlots[i].SetOffset(p.x,p.y);
    }
    m_rmlRows=rows;
    m_rmlPressed=m_rmlHover=None;m_rmlMouseOver=false;
    m_rmlActive=true;
    SetWidth(Width);SetHeight(Height(rows));
    const POINT pos=GetPosition(),off=GetOffset();
    POINT parent={Clamp(pos.x,0,int(::getScreenWidth())-Width)-off.x,
        Clamp(pos.y,0,int(::getScreenHeight())-Height(rows))-off.y};
    MoveWindow(parent);
}

void CUpgradeDlg::RestoreRml()
{
    if(!m_rmlActive) return;
    ResetRmlClicks();
    m_rmlActive=false;m_rmlMouseOver=false;
    m_rmlPressed=m_rmlHover=LunaRmlRefine::None;
    SetWidth(m_rmlOldWidth);SetHeight(m_rmlOldHeight);
    m_TargetItemSlot.SetOffset(m_rmlOldTarget);
    for(int i=0;i<LunaRmlRefine::Materials;++i) m_MaterialSlots[i].SetOffset(m_rmlOldMaterials[i]);
    const POINT pos=GetPosition(),off=GetOffset();
    POINT parent={LunaRmlRefine::Clamp(pos.x,0,int(::getScreenWidth())-GetWidth())-off.x,
        LunaRmlRefine::Clamp(pos.y,0,int(::getScreenHeight())-GetHeight())-off.y};
    MoveWindow(parent);
}

void CUpgradeDlg::MoveRml(int x,int y)
{
    using namespace LunaRmlRefine;
    x=Clamp(x,0,int(::getScreenWidth())-Width);
    y=Clamp(y,0,int(::getScreenHeight())-Height(m_rmlRows));
    const POINT pos=GetPosition(),off=GetOffset();
    if(pos.x==x&&pos.y==y) return;
    POINT parent={x-off.x,y-off.y};
    MoveWindow(parent);
}

bool CUpgradeDlg::ReadyRml() const
{
    if(!g_pAVATAR||m_pCurrState!=m_pStates[STATE_NORMAL]) return false;
    if(g_pAVATAR->Get_STATE()!=CS_STOP||
        (g_pAVATAR->GetPetMode()>=0&&g_pAVATAR->GetPetState()!=CS_STOP)) return false;
    return CUpgrade::GetInstance().CheckUpgradeCondition()==CUpgrade::ALL_OK;
}

std::string CUpgradeDlg::RmlStatus(bool ready)
{
    auto& upgrade=CUpgrade::GetInstance();
    if(!upgrade.GetTargetItem()) return "Add equipment to refine.";
    if(!upgrade.GetTargetItem()->GetItem().IsEnableUpgrade()) return "This item cannot be refined further.";
    for(int i=0;i<LunaRmlRefine::Materials;++i)
    {
        const int required=upgrade.GetRequireMaterialCount(i);
        auto* icon=static_cast<CIconItem*>(m_MaterialSlots[i].GetIcon());
        const int added=icon?icon->GetQuantity():0;
        if(required>added)
        {
            const char* name=upgrade.GetRequireMaterialName(i);
            return "Need "+std::to_string(required-added)+" more "+(name?name:"materials");
        }
    }
    if(ready) return "Ready to refine.";
    if(!g_pAVATAR) return "Refinement unavailable.";
    switch(upgrade.CheckUpgradeCondition())
    {
    case CUpgrade::NOTENOUGH_MONEY:return "Not enough Zulie.";
    case CUpgrade::NOTENOUGH_MP:return "Not enough MP.";
    case CUpgrade::NOTENOUGH_MATERIAL:
    case CUpgrade::INVALID_MATERIAL:return "Add the required materials.";
    case CUpgrade::INVALID_TARGETITEM:return "This item cannot be refined.";
    case CUpgrade::INVALID_TYPE:return "Refinement unavailable.";
    default:return "Stop moving to refine.";
    }
}

namespace
{
    // Match the native item tooltip's base stat formulas. The grade table
    // supplies the real per-grade values; do not assume any fixed increments.
    void SetRefineStats(const LunaRmlRefine::View& view,tagITEM* item)
    {
        using namespace LunaRmlRefine;
        for(int i=0;i<4;++i) LunaRmlRefine::Show(view.Get(Id("stat_",i)),false);
        if(!item)
        {
            Text(view.Get("empty_stats"),"Select equipment to preview its refinement bonuses.");
            LunaRmlRefine::Show(view.Get("empty_stats"),true);
            return;
        }
        const int grade=item->GetGrade(),next=NextGrade(grade);
        if(!g_TblItemGRADE.m_ppDATA||g_TblItemGRADE.m_nColCnt<5||
            grade<0||grade>=g_TblItemGRADE.m_nDataCnt||next>=g_TblItemGRADE.m_nDataCnt||
            !g_TblItemGRADE.m_ppDATA[grade]||!g_TblItemGRADE.m_ppDATA[next])
        {
            Text(view.Get("empty_stats"),"Grade bonus data unavailable.");
            LunaRmlRefine::Show(view.Get("empty_stats"),true);
            return;
        }
        LunaRmlRefine::Show(view.Get("empty_stats"),false);
        const int type=item->GetTYPE(),no=item->GetItemNO();
        if(type==ITEM_TYPE_WEAPON)
        {
            const int attack=item->GetLife()<1?0:WEAPON_ATTACK_POWER(no);
            const int hit=item->GetHitRate();
            Stat(view,0,"Attack Power",WithGrade(attack,grade,ITEMGRADE_ATK(grade),true),
                WithGrade(attack,next,ITEMGRADE_ATK(next),true));
            Stat(view,1,"Accuracy",WithGrade(hit,grade,ITEMGRADE_HIT(grade)),
                WithGrade(hit,next,ITEMGRADE_HIT(next)));
            Stat(view,2,"Durability",item->GetDurability(),0,false);
        }
        else
        {
            const int defence=item->GetLife()<1?0:ITEM_DEFENCE(type,no);
            const int resist=ITEM_RESISTENCE(type,no),avoid=item->GetAvoidRate();
            Stat(view,0,"Defense Power",WithGrade(defence,grade,ITEMGRADE_DEF(grade)),
                WithGrade(defence,next,ITEMGRADE_DEF(next)));
            Stat(view,1,"Magic Resistance",WithGrade(resist,grade,ITEMGRADE_RES(grade)),
                WithGrade(resist,next,ITEMGRADE_RES(next)));
            Stat(view,2,"Dodge",WithGrade(avoid,grade,ITEMGRADE_AVOID(grade)),
                WithGrade(avoid,next,ITEMGRADE_AVOID(next)));
            Stat(view,3,"Durability",item->GetDurability(),0,false);
        }
    }
}

bool CUpgradeDlg::DrawRml()
{
    using namespace LunaRmlRefine;
    const int sw=::getScreenWidth(),sh=::getScreenHeight();
    View view;
    if(!g_pAVATAR||!LunaRmlRefine::Ensure(sw,sh,view))
    {
        RestoreRml();
        return false;
    }

    auto& upgrade=CUpgrade::GetInstance();
    auto* target=upgrade.GetTargetItem();
    tagITEM* item=target?&target->GetItem():nullptr;
    const bool has=item&&!item->IsEmpty();
    const unsigned mask=has?MaterialMask():0;
    const int rows=Rows(mask);
    ApplyRml(rows);
    POINT pos=GetPosition();
    MoveRml(pos.x,pos.y);pos=GetPosition();
    Px(view.Get("panel"),"left",pos.x);Px(view.Get("panel"),"top",pos.y);
    Px(view.Get("panel"),"height",Height(rows)-2);
    const bool normal=m_pCurrState==m_pStates[STATE_NORMAL];
    const bool result=m_pCurrState==m_pStates[STATE_RESULT];
    const bool ready=ReadyRml();
    Button(view.Get("close"),CloseBox,Close,m_rmlHover,m_rmlPressed,normal);
    Button(view.Get("begin"),BeginBox(rows),Begin,m_rmlHover,m_rmlPressed,ready);
    Text(view.Get("begin"),normal?"Begin":"Refining...");

    Text(view.Get("target_name"),has?Escape(upgrade.GetTargetItemName()):"Select equipment");
    Grades(view,has,has?item->GetGrade():0);
    const POINT targetPos=m_TargetItemSlot.GetPosition();
    Slot(view.Get("target_slot"),targetPos.x-pos.x,targetPos.y-pos.y,m_TargetItemSlot.GetIcon()!=nullptr,
        normal&&m_rmlMouseOver&&m_TargetItemSlot.IsInside(m_rmlMouse.x,m_rmlMouse.y));
    SetRefineStats(view,has?item:nullptr);

    LunaRmlRefine::Show(view.Get("empty_materials"),!mask);
    for(int i=0;i<Materials;++i)
    {
        auto* row=view.Get(Id("material_",i));
        auto* frame=view.Get(Id("mat_slot_",i));
        const bool required=(mask&(1u<<i))!=0;
        LunaRmlRefine::Show(row,required);LunaRmlRefine::Show(frame,required);
        if(!required) continue;
        Place(row,MaterialBox(i),1);
        auto* icon=static_cast<CIconItem*>(m_MaterialSlots[i].GetIcon());
        const int count=upgrade.GetRequireMaterialCount(i),added=icon?icon->GetQuantity():0;
        const char* name=upgrade.GetRequireMaterialName(i);
        Text(view.Get(Id("mat_name_",i)),Escape(name?name:"Material"));
        Text(view.Get(Id("mat_detail_",i)),icon?Escape(icon->GetName()):"Drag material here");
        auto* amount=view.Get(Id("mat_amount_",i));
        Text(amount,std::to_string(added)+" / "+std::to_string(count));
        amount->SetClass("complete",added>=count&&icon!=nullptr);
        const POINT actual=m_MaterialSlots[i].GetPosition();
        Slot(frame,actual.x-pos.x,actual.y-pos.y,icon!=nullptr,
            normal&&m_rmlMouseOver&&m_MaterialSlots[i].IsInside(m_rmlMouse.x,m_rmlMouse.y));
    }

    // Existing client chance is an estimate based on the chosen materials.
    const int estimate=has?Clamp(upgrade.GetSuccessProb(),0,100):0;
    int progress=estimate;
    bool known=normal&&estimate>0,success=false,failure=false;
    std::string status,chance="--";
    if(normal)
    {
        Text(view.Get("chance_label"),"Estimated success rate");
        if(known) chance=std::to_string(estimate)+"%";
        status=RmlStatus(ready);
    }
    else if(result)
    {
        auto* state=static_cast<CUpgradeDlgStateResult*>(m_pStates[STATE_RESULT]);
        progress=ProgressPercent(state->GetProgressValue(),state->GetProgressLimit());
        known=true;
        const bool revealed=state->IsResultRevealed();
        success=revealed&&upgrade.GetResult()==CRAFT_UPGRADE_SUCCESS;
        failure=revealed&&upgrade.GetResult()==CRAFT_UPGRADE_FAILED;
        Text(view.Get("chance_label"),"Refinement progress");
        chance=std::to_string(progress)+"%";
        status=success?"Refinement successful!":failure?"Refinement failed.":"Processing refinement result...";
    }
    else
    {
        Text(view.Get("chance_label"),"Refinement progress");
        chance="--";status="Waiting for server...";
        known=false;progress=0;
    }
    Footer(view,rows,progress,known,result,success,failure);
    Text(view.Get("chance_value"),chance);
    Text(view.Get("status"),Escape(status.c_str()));
    view.Get("status")->SetClass("problem",normal&&has&&!ready||failure);
    view.Get("status")->SetClass("ready",normal&&ready||success);

    const bool skill=upgrade.GetType()==CUpgrade::TYPE_SKILL;
    Text(view.Get("cost_label"),skill?"MP cost":"Zulie cost");
    char cost[64]={};
    if(has&&(upgrade.GetType()==CUpgrade::TYPE_NPC||(skill&&estimate>0)))
    {
        CGameUtil::ConvertMoney2String(skill?upgrade.GetRequireMp():upgrade.GetRequireMoney(),cost,sizeof(cost));
        Text(view.Get("cost_value"),Escape(cost));
    }
    else Text(view.Get("cost_value"),"--");

    if(!::flushSprite()||!LunaRmlDx9::RenderContext(view.context,sw,sh))
    {
        RestoreRml();
        return false;
    }
    return true; // Draw() paints the original icons immediately afterwards.
}

void CUpgradeDlg::ProcessRmlSlots(unsigned uiMsg,WPARAM wParam,LPARAM lParam)
{
    if(m_TargetItemSlot.Process(uiMsg,wParam,lParam)) return;
    const unsigned mask=MaterialMask();
    for(int i=0;i<LunaRmlRefine::Materials;++i)
        if((mask&(1u<<i))&&m_MaterialSlots[i].Process(uiMsg,wParam,lParam)) return;
}

unsigned CUpgradeDlg::ProcessRml(unsigned uiMsg,WPARAM wParam,LPARAM lParam)
{
    using namespace LunaRmlRefine;
    switch(uiMsg)
    {
    case WM_MOUSEMOVE:case WM_LBUTTONDOWN:case WM_LBUTTONUP:
    case WM_LBUTTONDBLCLK:case WM_RBUTTONDOWN:case WM_RBUTTONUP:
    case WM_RBUTTONDBLCLK:case WM_MBUTTONDOWN:case WM_MBUTTONUP:
    case WM_MBUTTONDBLCLK:case WM_MOUSEWHEEL:break;
    default:return 0;
    }
    POINT mouse={static_cast<short>(LOWORD(lParam)),static_cast<short>(HIWORD(lParam))};
    if(uiMsg==WM_MOUSEWHEEL&&(!g_pCApp||!ScreenToClient(g_pCApp->GetHWND(),&mouse))) return 0;
    const POINT pos=GetPosition();
    const bool inside=IsInside(mouse.x,mouse.y);
    const int action=inside?Action(mouse.x-pos.x,mouse.y-pos.y,m_rmlRows):None;
    if(uiMsg==WM_MOUSEMOVE&&m_rmlPressed==Drag)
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
            if(action==Close) Hide();
            else if(action==Begin&&ReadyRml())
                static_cast<CUpgradeDlgStateNormal*>(m_pStates[STATE_NORMAL])->StartUpgrade();
        }
        return inside||pressed!=None?uiMsg:0;
    }
    if(inside&&action==None&&uiMsg!=WM_MOUSEWHEEL) ProcessRmlSlots(uiMsg,wParam,lParam);
    return inside?uiMsg:0;
}

void CUpgradeDlg::UpdateRml(POINT mouse)
{
    using namespace LunaRmlRefine;
    const bool active=g_pCApp&&g_pCApp->IsActive();
    const bool normal=m_pCurrState==m_pStates[STATE_NORMAL];
    if(!active||!normal||!(GetAsyncKeyState(VK_LBUTTON)&0x8000))
    {
        ResetRmlClicks();m_rmlPressed=None;
    }
    if(active&&normal&&m_rmlPressed==Drag)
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
        if(normal) m_rmlHover=Action(mouse.x-pos.x,mouse.y-pos.y,m_rmlRows);
    }
    // Preserve the native command queue, state Update(), and slot Update().
    if(CTCommand* command=GetTCommand())
    {
        if(command->Exec(this)) delete command;
        else if(command->IsWaitExecSucceed()) Push_Front_Cmd(command);
        else Push_Back_Cmd(command);
    }
}
