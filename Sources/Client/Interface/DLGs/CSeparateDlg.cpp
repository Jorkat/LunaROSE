#include "stdafx.h"
#include ".\cseparatedlg.h"
#include "../CDragItem.h"
#include "../icon/ciconitem.h"
#include "../it_mgr.h"
#include "../command/uicommand.h"
#include "../../common/cinventory.h"
#include "../../gamedata/event/cteventseparate.h"
#include "../../gamedata/cseparate.h"
#include "../../gamecommon/item.h"
#include "../../object.h"
#include "../TypeResource.h"
#include "../../CApplication.h"
#include "../../Common/IO_STB.h"
#include "../../Misc/GameUtil.h"
#include "../../GameData/LunaSeparationPreview.h"
#include "TCommand.h"
#include "../RmlUi/LunaRmlSeparation.h"


CSeparateDlg::CSeparateDlg(void)
{
	CSlot Slot;
	POINT pt	=	{ 169, 172 };
	int iType	=	DLG_TYPE_SEPARATE;

	for( int i = 0; i < 4; ++i )
	{
		Slot.SetOffset( pt );		
		Slot.SetParent( iType );

		m_OutputItemSlots.push_back( Slot );
		pt.y += 46;
	}
	
	///제조할 아이템이 들어갈 Slot
	m_pDragItem = new CDragItem;
	CTCommand* pCmd = new CTCmdTakeOutItemFromSeparateDlg;

	m_pDragItem->AddTarget( iType, NULL );
	m_pDragItem->AddTarget( CDragItem::TARGET_ALL, pCmd );


	pt.x = 169;
	pt.y = 99;
	m_MaterialItemSlot.SetOffset( pt );
	m_MaterialItemSlot.SetParent( iType );
	m_MaterialItemSlot.SetDragAvailable();
	m_MaterialItemSlot.SetDragItem( m_pDragItem );

	SetDialogType( iType );
    m_rmlAlternateSlot.SetParent(iType);
}

CSeparateDlg::~CSeparateDlg(void)
{
	SAFE_DELETE( m_pDragItem );
}

void CSeparateDlg::Update( CObservable* pObservable, CTObject* pObj )
{
	assert( pObservable );
	assert( pObj && strcmp( pObj->toString() ,"Separate" ) == 0 );
	if( pObj == NULL || strcmp( pObj->toString() ,"Separate" ) ) return;

	CTEventSeparate* pEvent = (CTEventSeparate*)pObj;
	switch( pEvent->GetID() )
	{
	case CTEventSeparate::EID_REMOVE_MATERIAL_ITEM:
        ResetRmlClicks();
        m_rmlPressed=LunaRmlSeparation::None;
        m_rmlAlternateSlot.DetachIcon();m_altGemNo=0;
		m_MaterialItemSlot.DetachIcon();
		break;
	case CTEventSeparate::EID_SET_MATERIAL_ITEM:
		{
            ResetRmlClicks();m_rmlPressed=LunaRmlSeparation::None;
			CItem* pItem = pEvent->GetItem();
			assert( pItem );
			if( pItem  )
				m_MaterialItemSlot.AttachIcon( pItem->CreateItemIcon() );
		
			break;
		}
	case CTEventSeparate::EID_REMOVE_OUTPUT_ITEM:
		{
			int iIndex = pEvent->GetIndex();
			assert( iIndex >= 0 && iIndex < (int)m_OutputItemSlots.size() );
			if( iIndex  >= 0 && iIndex < (int)m_OutputItemSlots.size() )
				m_OutputItemSlots[iIndex].DetachIcon();	
			break;
		}
	case CTEventSeparate::EID_SET_OUTPUT_ITEM:
		{
			int iIndex = pEvent->GetIndex();
			assert( iIndex >= 0 && iIndex < (int)m_OutputItemSlots.size() );
			if( iIndex  >= 0 && iIndex < (int)m_OutputItemSlots.size() )
			{
				CItem* pItem = pEvent->GetItem();
				assert( pItem && m_OutputItemSlots[iIndex].GetIcon() == NULL );
				if( pItem && m_OutputItemSlots[iIndex].GetIcon() == NULL )
					m_OutputItemSlots[iIndex].AttachIcon( pItem->CreateItemIcon() );
			}
			break;
		}
	default:
		assert( 0 && "Invalid Separate Event Type" );
		break;
	}
}

CSeparateDlg::StartCheck CSeparateDlg::CheckStart()
{
    auto& separate=CSeparate::GetInstance();
    if(separate.IsWaiting())return Pending;
    if(!g_pAVATAR||!separate.HasSource())return NoSource;
    auto* target=static_cast<CIconItem*>(m_MaterialItemSlot.GetIcon());
    if(!target)return EmptyTarget;
    bool outputs=false;
    for(auto& slot:m_OutputItemSlots)if(slot.GetIcon())outputs=true;
    if(!outputs)return NoOutputs;
    if(separate.GetType()==CSeparate::TYPE_NPC)
    {
        auto* npc=g_pObjMGR->Get_ClientCharOBJ(separate.GetNpcSvrIdx(),false);
        if(!npc||!g_pAVATAR->IsInRANGE(npc,AVT_CLICK_EVENT_RANGE))return NoSource;
        if(separate.GetRequireMoney()>g_pAVATAR->Get_MONEY())return NoMoney;
    }
    else if(separate.GetRequireMp()>g_pAVATAR->Get_MP())return NoMp;
    if(!HasEnoughInventoryEmptySlot(target,m_OutputItemSlots))return NoSpace;
    return Ready;
}

void CSeparateDlg::StartSeparate()
{
    switch(CheckStart())
    {
    case Ready:CSeparate::GetInstance().Send_CRAFT_BREAKUP_REQ();break;
    case EmptyTarget:g_itMGR.OpenMsgBox(STR_SEPARATE_EMPTY_TARGETITEM);break;
    case NoMoney:g_itMGR.OpenMsgBox(STR_NOT_ENOUGH_MONEY);break;
    case NoMp:g_itMGR.OpenMsgBox(STR_NOT_ENOUGH_MANA);break;
    case NoSpace:g_itMGR.OpenMsgBox(STR_NOTENOUGH_EMPTY_INVENTORYSLOT);break;
    case NoOutputs:case NoSource:g_itMGR.OpenMsgBox(STR_CANT_SEPARATE);break;
    default:break;
    }
}

unsigned CSeparateDlg::Process( unsigned uiMsg, WPARAM wParam, LPARAM lParam )
{
    if(!IsVision())return 0;
    if(m_rmlActive)
    {
        if(LunaRmlDx9::IsReady()&&LunaRmlSeparation::Fits(::getScreenWidth(),::getScreenHeight()))
            return ProcessRml(uiMsg,wParam,lParam);
        RestoreRml();
    }
    if(unsigned proc=CTDialog::Process(uiMsg,wParam,lParam))
    {
        if(!CSeparate::GetInstance().IsWaiting()&&m_MaterialItemSlot.Process(uiMsg,wParam,lParam))return uiMsg;
        if(uiMsg==WM_LBUTTONUP)
        {
            if(proc==IID_BTN_START)StartSeparate();
            else if(proc==IID_BTN_CLOSE)Hide();
        }
        return uiMsg;
    }
    return 0;
}

void CSeparateDlg::Update( POINT ptMouse )
{
	if( !IsVision() ) return;
	if(m_rmlActive&&(!LunaRmlDx9::IsReady()||!LunaRmlSeparation::Fits(::getScreenWidth(),::getScreenHeight()))) RestoreRml();
    if(m_rmlActive)UpdateRml(ptMouse);
    else CTDialog::Update(ptMouse);
    if(!IsVision())return;

	if(CSeparate::GetInstance().IsWaiting())m_MaterialItemSlot.ResetClicked();
    m_MaterialItemSlot.Update(ptMouse);
	std::vector< CSlot >::iterator iter;
	for( iter = m_OutputItemSlots.begin(); iter != m_OutputItemSlots.end(); ++iter )
		iter->Update( ptMouse );
    if(m_rmlActive&&m_rmlAlternateSlot.GetIcon())m_rmlAlternateSlot.Update(ptMouse);


	if( CSeparate::GetInstance().GetType() == CSeparate::TYPE_NPC )
	{
		WORD wNpcSvrIdx = CSeparate::GetInstance().GetNpcSvrIdx();
		CObjCHAR* pNpc = g_pObjMGR->Get_ClientCharOBJ( wNpcSvrIdx, false );
		if( !( pNpc && g_pAVATAR && g_pAVATAR->IsInRANGE( pNpc, AVT_CLICK_EVENT_RANGE )) )
		{
			Hide();
		}
	}
}

void CSeparateDlg::Show()
{
	if( IsVision() ) return;
	CTDialog::Show();

	switch( CSeparate::GetInstance().GetType() )
	{
	case CSeparate::TYPE_SKILL:
		HideChild( IID_TEXT_COST );
		break;
	default:
        ShowChild( IID_TEXT_COST );
		break;
	}
}

//*-------------------------------------------------------------------/
/// 분리/분해후 아이템이 들어갈 자리가 충분히 있는가?
//*-------------------------------------------------------------------/
bool CSeparateDlg::HasEnoughInventoryEmptySlot( CIconItem* pItemIcon, std::vector<CSlot>& OutputItems )
{
	assert( pItemIcon );
	if( pItemIcon == NULL ) return false;

    if(!g_pAVATAR||!g_pAVATAR->GetInventory())return false;
    short freeCount[MAX_INV_TYPE]={};
    for(int i=INV_WEAPON;i<MAX_INV_TYPE;++i)
        freeCount[i]=g_pAVATAR->GetInventory()->GetEmptyInvenSlotCount((t_InvTYPE)i);
    const bool gem=CSeparate::GetInstance().GetOperation()==CSeparate::TYPE_SEPARATE;
    for(size_t i=0;i<OutputItems.size();++i)
    {
        if(gem&&i==0)continue; // Retained equipment does not need another slot.
        auto* icon=static_cast<CIconItem*>(OutputItems[i].GetIcon());
        if(!icon)continue;
        const int page=CInventory::GetInvPageTYPE(icon->GetItem());
        if(page<INV_WEAPON||page>=MAX_INV_TYPE||freeCount[page]<=0)return false;
        --freeCount[page];
    }
    // Conservative original free-slot policy; existing stacks may also accept outputs.
	return true;
}

void CSeparateDlg::Draw()
{
	if( !IsVision() ) return;

	if(DrawRml())
    {
        m_MaterialItemSlot.Draw();
        for(auto& slot:m_OutputItemSlots)slot.Draw();
        m_rmlAlternateSlot.Draw();
        return;
    }
    CTDialog::Draw();
    m_MaterialItemSlot.Draw();
	CIcon* pIcon = NULL;
	RECT rcDraw;

	if( pIcon = m_MaterialItemSlot.GetIcon() )
	{
		SetRect( &rcDraw, -130, 21, -17, 39 );
		drawFont( g_GameDATA.m_hFONT[ FONT_NORMAL ], true, &rcDraw ,g_dwWHITE,DT_CENTER | DT_VCENTER, pIcon->GetName() );

		///필요 MP or 줄리
		D3DXMATRIX mat;	
		D3DXMatrixTranslation( &mat, (float)m_sPosition.x, (float)m_sPosition.y,0.0f);
		::setTransformSprite( mat );
		
		SetRect( &rcDraw, 176,379,176+34,379+15 );
		CSeparate& Separate = CSeparate::GetInstance();
		switch( Separate.GetType() )
		{
		case CSeparate::TYPE_SKILL:
			drawFontf( g_GameDATA.m_hFONT[ FONT_NORMAL ], true, &rcDraw ,g_dwWHITE,DT_RIGHT,"%d", Separate.GetRequireMp() );
			break;
		case CSeparate::TYPE_NPC:
			drawFontf( g_GameDATA.m_hFONT[ FONT_NORMAL ], true, &rcDraw ,g_dwWHITE,DT_RIGHT,"%d", Separate.GetRequireMoney() );
			break;
		default:
			break;

		}
	}

	SetRect( &rcDraw, -140, 15, -55, 33 );
	std::vector< CSlot >::iterator iter;
	for( iter = m_OutputItemSlots.begin(); iter != m_OutputItemSlots.end(); ++iter )
	{
		iter->Draw();
		if( pIcon = iter->GetIcon() )
			drawFont( g_GameDATA.m_hFONT[ FONT_NORMAL ], true, &rcDraw ,g_dwWHITE,DT_CENTER | DT_VCENTER , pIcon->GetName() );

	}
}

void CSeparateDlg::MoveWindow( POINT pt )
{
	CTDialog::MoveWindow( pt );
	m_MaterialItemSlot.MoveWindow( m_sPosition );
	std::vector< CSlot >::iterator iter;
	for( iter = m_OutputItemSlots.begin(); iter != m_OutputItemSlots.end(); ++iter )
		iter->MoveWindow( m_sPosition );
    m_rmlAlternateSlot.MoveWindow(m_sPosition);
}

void CSeparateDlg::Hide()
{
    RestoreRml();
    ResetRmlClicks();
    CTDialog::Hide();
    CSeparate::GetInstance().RemoveItem();
}

// Phase 33: LunaROSE separation shell. Native inventory slots, tooltips,
// observers and the existing server reply/animation remain authoritative.
void CSeparateDlg::ResetRmlClicks()
{
    m_MaterialItemSlot.ResetClicked();
    for(auto& slot:m_OutputItemSlots)slot.ResetClicked();
    m_rmlAlternateSlot.ResetClicked();
}

void CSeparateDlg::ApplyRml()
{
    using namespace LunaRmlSeparation;
    if(m_rmlActive)return;
    ResetRmlClicks();
    m_rmlOldWidth=GetWidth();m_rmlOldHeight=GetHeight();
    m_rmlOldTarget=m_MaterialItemSlot.GetOffset();
    m_MaterialItemSlot.SetOffset(TargetPoint.x,TargetPoint.y);
    for(int i=0;i<Outputs;++i)
    {
        m_rmlOldOutputs[i]=m_OutputItemSlots[i].GetOffset();
        const auto point=OutputPoint(i);
        m_OutputItemSlots[i].SetOffset(point.x,point.y);
    }
    // The third row is an alternative gem outcome, not another inventory output.
    const auto alt=OutputPoint(2);m_rmlAlternateSlot.SetOffset(alt.x,alt.y);
    m_rmlActive=true;m_rmlPressed=m_rmlHover=None;m_rmlMouseOver=false;
    SetWidth(Width);SetHeight(Height);
    const POINT pos=GetPosition(),off=GetOffset();
    POINT parent={Clamp(pos.x,0,int(::getScreenWidth())-Width)-off.x,
        Clamp(pos.y,0,int(::getScreenHeight())-Height)-off.y};
    MoveWindow(parent);
}

void CSeparateDlg::RestoreRml()
{
    if(!m_rmlActive)return;
    ResetRmlClicks();
    m_rmlAlternateSlot.DetachIcon();m_altGemNo=0;
    m_rmlActive=false;m_rmlMouseOver=false;m_rmlPressed=m_rmlHover=LunaRmlSeparation::None;
    SetWidth(m_rmlOldWidth);SetHeight(m_rmlOldHeight);
    m_MaterialItemSlot.SetOffset(m_rmlOldTarget);
    for(int i=0;i<LunaRmlSeparation::Outputs;++i)m_OutputItemSlots[i].SetOffset(m_rmlOldOutputs[i]);
    const POINT pos=GetPosition(),off=GetOffset();
    POINT parent={LunaRmlSeparation::Clamp(pos.x,0,int(::getScreenWidth())-GetWidth())-off.x,
        LunaRmlSeparation::Clamp(pos.y,0,int(::getScreenHeight())-GetHeight())-off.y};
    MoveWindow(parent);
}

void CSeparateDlg::MoveRml(int x,int y)
{
    using namespace LunaRmlSeparation;
    x=Clamp(x,0,int(::getScreenWidth())-Width);
    y=Clamp(y,0,int(::getScreenHeight())-Height);
    const POINT pos=GetPosition(),off=GetOffset();
    if(pos.x==x&&pos.y==y)return;
    POINT parent={x-off.x,y-off.y};MoveWindow(parent);
}

void CSeparateDlg::SyncAlternate()
{
    int no=0;
    auto* icon=static_cast<CIconItem*>(m_MaterialItemSlot.GetIcon());
    if(icon&&CSeparate::GetInstance().GetOperation()==CSeparate::TYPE_SEPARATE)
    {
        const int gem=icon->GetItem().GetGemNO();
        const int quality=ITEM_QUALITY(ITEM_TYPE_GEM,gem);
        if(LunaSeparationPreview::GemRisk(quality)>0&&!LunaSeparationPreview::GemLostOnRisk(quality))
        {
            const int candidate=gem-1;
            if(candidate>0&&candidate<g_TblGEMITEM.m_nDataCnt&&g_TblGEMITEM.m_ppDATA&&g_TblGEMITEM.m_ppDATA[candidate])
                no=candidate;
        }
    }
    if(no==m_altGemNo)return;
    m_rmlAlternateSlot.DetachIcon();m_altGemNo=no;
    if(no)
    {
        tagITEM gem;gem.Init(ITEM_TYPE_GEM*1000+no,1);
        m_rmlAlternateSlot.AttachIcon(new CIconItem(&gem));
    }
}

bool CSeparateDlg::DrawRml()
{
    using namespace LunaRmlSeparation;
    View view;
    const int sw=::getScreenWidth(),sh=::getScreenHeight();
    if(!g_pAVATAR||!LunaRmlSeparation::Ensure(sw,sh,view))
    {
        RestoreRml();return false;
    }
    ApplyRml();
    POINT pos=GetPosition();MoveRml(pos.x,pos.y);pos=GetPosition();
    Px(view.Get("panel"),"left",pos.x);Px(view.Get("panel"),"top",pos.y);
    auto& separate=CSeparate::GetInstance();
    const auto check=CheckStart();
    const bool ready=check==Ready,waiting=check==Pending;
    auto* target=static_cast<CIconItem*>(m_MaterialItemSlot.GetIcon());
    const bool has=target!=nullptr;
    const bool gem=has&&separate.GetOperation()==CSeparate::TYPE_SEPARATE;
    const bool breakdown=has&&!gem;
    Button(view.Get("close"),CloseBox,Close,m_rmlHover,m_rmlPressed,true);
    Button(view.Get("clear"),ClearBox,Clear,m_rmlHover,m_rmlPressed,has&&!waiting);
    LunaRmlSeparation::Show(view.Get("clear"),has);
    Button(view.Get("begin"),BeginBox,Begin,m_rmlHover,m_rmlPressed,ready);
    view.Get("begin")->SetClass("breakdown",breakdown);
    Text(view.Get("target_name"),has?Escape(target->GetName()):"Select an item");
    auto* mode=view.Get("mode");
    mode->SetClass("gem",gem);mode->SetClass("breakdown",breakdown);
    Text(mode,gem?"GEM REMOVAL":breakdown?"BREAK DOWN":"TARGET ITEM");
    std::string detail="Drag from your inventory";
    int quality=0,risk=0;
    if(has)
    {
        auto& item=target->GetItem();
        if(gem)
        {
            quality=ITEM_QUALITY(ITEM_TYPE_GEM,item.GetGemNO());
            risk=LunaSeparationPreview::GemRisk(quality);
            detail="Socketed: "+Escape(ITEM_NAME(ITEM_TYPE_GEM,item.GetGemNO()));
        }
        else detail="Quality "+std::to_string(ITEM_QUALITY(item.GetTYPE(),item.GetItemNO()))+
            (item.IsEquipITEM()?"  |  Durability "+std::to_string(item.GetDurability()):"");
    }
    Text(view.Get("target_detail"),detail);
    Slot(view.Get("target_slot"),TargetPoint.x,TargetPoint.y,has,m_rmlMouseOver&&!waiting&&m_MaterialItemSlot.IsInside(m_rmlMouse.x,m_rmlMouse.y));
    LunaRmlSeparation::Show(view.Get("empty"),!has);
    Text(view.Get("output_title"),gem?"Gem removal results":breakdown?"Recoverable materials":"Possible returns");
    Text(view.Get("output_hint"),gem?"Chance":breakdown?"Quantity":"Amount / chance");
    SyncAlternate();
    for(int i=0;i<Outputs;++i)
    {
        auto* icon=static_cast<CIconItem*>(m_OutputItemSlots[i].GetIcon());
        if(!has)Row(view,i,false,false,"","","");
        else if(gem)
        {
            if(i==0&&icon)Row(view,i,true,true,Escape(icon->GetName()),"Your equipment, without its gem","Always",100);
            else if(i==1&&icon)Row(view,i,true,true,Escape(icon->GetName()),"Original gem retained",std::to_string(100-risk)+"%",100-risk);
            else if(i==2&&risk>0)
            {
                const bool lost=LunaSeparationPreview::GemLostOnRisk(quality);
                auto* alternate=m_rmlAlternateSlot.GetIcon();
                Row(view,i,true,alternate!=nullptr,lost?"Gem lost":alternate?Escape(alternate->GetName()):"Lower-grade gem",
                    lost?"Gem is destroyed":"Alternative result",std::to_string(risk)+"%",risk,!lost,lost);
            }
            else Row(view,i,false,false,"","","");
        }
        else if(icon)
        {
            const int low=separate.GetMinimum(i),high=separate.GetMaximum(i);
            const std::string amount="x"+std::to_string(low)+(low!=high?"-"+std::to_string(high):"");
            Row(view,i,true,true,Escape(icon->GetName()),low==high?"Recovered material":"Possible quantity",amount);
        }
        else Row(view,i,false,false,"","","");
    }
    Text(view.Get("risk"),gem?(risk>0?"Gem recovery is not guaranteed. Equipment is retained.":"Equipment is retained; no gem downgrade risk at this quality."):
        breakdown?"This consumes one target item. Material recovery varies with its condition.":"Select an item to see its possible returns and cost.");
    view.Get("risk")->SetClass("warning",breakdown||(gem&&risk>0));
    const char* status="Add an item to continue.";
    switch(check)
    {
    case Ready:status="Ready. Hold the button, then release.";break;
    case Pending:status="Waiting for server result...";break;
    case NoOutputs:status="No recoverable materials.";break;
    case NoMoney:status="Not enough Zulie.";break;
    case NoMp:status="Not enough MP.";break;
    case NoSpace:status="Not enough free inventory slots.";break;
    case NoSource:status="Separation service unavailable.";break;
    default:break;
    }
    const int percent=ready&&m_rmlPressed==Begin?HoldPercent(GetTickCount()-m_rmlHoldStart):0;
    if(percent>=100)status="Release to confirm.";
    Text(view.Get("status"),status);
    view.Get("status")->SetClass("problem",has&&!ready&&!waiting);
    view.Get("status")->SetClass("ready",ready);
    Hold(view,percent);
    Text(view.Get("begin"),waiting?"Separating...":percent>=100?"Release to confirm":gem?"Hold to remove gem":breakdown?"Hold to break down":"Hold to begin");
    const bool npc=separate.GetType()==CSeparate::TYPE_NPC;
    Text(view.Get("cost_label"),npc?"Zulie cost":"MP cost");
    char cost[64]={};
    if(has)
    {
        CGameUtil::ConvertMoney2String(npc?separate.GetRequireMoney():separate.GetRequireMp(),cost,sizeof(cost));
        Text(view.Get("cost_value"),Escape(cost));
    }
    else Text(view.Get("cost_value"),"--");
    if(!::flushSprite()||!LunaRmlDx9::RenderContext(view.context,sw,sh))
    {
        RestoreRml();return false;
    }
    return true;
}

unsigned CSeparateDlg::ProcessRml(unsigned uiMsg,WPARAM wParam,LPARAM lParam)
{
    using namespace LunaRmlSeparation;
    switch(uiMsg)
    {
    case WM_MOUSEMOVE:case WM_LBUTTONDOWN:case WM_LBUTTONUP:
    case WM_LBUTTONDBLCLK:case WM_RBUTTONDOWN:case WM_RBUTTONUP:
    case WM_RBUTTONDBLCLK:case WM_MBUTTONDOWN:case WM_MBUTTONUP:
    case WM_MBUTTONDBLCLK:case WM_MOUSEWHEEL:break;
    default:return 0;
    }
    POINT mouse={static_cast<short>(LOWORD(lParam)),static_cast<short>(HIWORD(lParam))};
    if(uiMsg==WM_MOUSEWHEEL&&(!g_pCApp||!ScreenToClient(g_pCApp->GetHWND(),&mouse)))return 0;
    const POINT pos=GetPosition();
    const bool inside=IsInside(mouse.x,mouse.y);
    const int action=inside?Action(mouse.x-pos.x,mouse.y-pos.y):None;
    const bool waiting=CSeparate::GetInstance().IsWaiting();
    if(uiMsg==WM_MOUSEMOVE)
    {
        if(m_rmlPressed==Drag)
        {
            if(wParam&MK_LBUTTON)MoveRml(mouse.x-m_rmlDragOffset.x,mouse.y-m_rmlDragOffset.y);
            else m_rmlPressed=None;
            return uiMsg;
        }
        if(m_rmlPressed==Begin&&(action!=Begin||!(wParam&MK_LBUTTON)))
        {
            m_rmlPressed=None;
            return uiMsg;
        }
    }
    if(uiMsg==WM_LBUTTONDOWN)
    {
        ResetRmlClicks();m_rmlPressed=None;
        if(!inside)return 0;
        if(action==Drag){m_rmlPressed=Drag;m_rmlDragOffset={mouse.x-pos.x,mouse.y-pos.y};}
        else if(action==Begin&&CheckStart()==Ready){m_rmlPressed=Begin;m_rmlHoldStart=GetTickCount();}
        else if(action==Close||(action==Clear&&!waiting))m_rmlPressed=action;
        else if(action==None&&!waiting)m_MaterialItemSlot.Process(uiMsg,wParam,lParam);
        return uiMsg;
    }
    if(uiMsg==WM_LBUTTONUP)
    {
        const int pressed=m_rmlPressed;m_rmlPressed=None;
        if(inside&&pressed==None&&!waiting)m_MaterialItemSlot.Process(uiMsg,wParam,lParam);
        ResetRmlClicks();
        if(inside&&pressed==action)
        {
            if(action==Close)Hide();
            else if(action==Clear&&!waiting)CSeparate::GetInstance().RemoveItem();
            else if(action==Begin&&!waiting&&HoldPercent(GetTickCount()-m_rmlHoldStart)==100&&CheckStart()==Ready)StartSeparate();
        }
        return inside||pressed!=None?uiMsg:0;
    }
    // Native slot drag-out and tooltips. Preview slots are display-only.
    if(inside&&action==None&&!waiting&&uiMsg!=WM_LBUTTONDBLCLK&&uiMsg!=WM_MOUSEWHEEL)
        m_MaterialItemSlot.Process(uiMsg,wParam,lParam);
    return inside?uiMsg:0;
}

void CSeparateDlg::UpdateRml(POINT mouse)
{
    using namespace LunaRmlSeparation;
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
        m_rmlHover=Action(mouse.x-pos.x,mouse.y-pos.y);
    }
    if(m_rmlPressed==Begin&&(!m_rmlMouseOver||m_rmlHover!=Begin||CheckStart()!=Ready))
        m_rmlPressed=None;
    if(CTCommand* command=GetTCommand())
    {
        if(command->Exec(this))delete command;
        else if(command->IsWaitExecSucceed())Push_Front_Cmd(command);
        else Push_Back_Cmd(command);
    }
}
