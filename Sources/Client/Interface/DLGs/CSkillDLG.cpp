#include "stdafx.h"
#include "CSkillDLG.h"
#include "../it_Mgr.h"
#include "../CToolTipMgr.h"
#include "../Object.h"
#include "../IO_ImageRes.h"
#include "../icon/ciconskill.h"
#include "../../Network/CNetwork.h"
#include "../../GameCommon/Skill.h"
#include "../../gamecommon/item.h"
#include "subclass/CSkillListItem.h"


#include "JContainer.h"
#include "TabbedPane.h"
#include "TContainer.h"
#include "JListBox.h"
#include "TButton.h"
#include "TCommand.h"
#include "../../CApplication.h"
#include "../RmlUi/LunaRmlSkill.h"

#define SKILL_SLOT_SX		24
#define SKILL_SLOT_SY		91

#define SKILL_SLOT_WIDTH	33
#define SKILL_SLOT_HEIGHT	33

#define SKILL_NEED_POINT_SX 85
#define SKILL_NEED_POINT_SY 251

#define SKILL_POINT_SX		151
#define SKILL_POINT_SY		301

#define SKILL_POINTTEXT_WIDTH	54
#define SKILL_POINTTEXT_HEIGHT	19

#include "ZListBox.h"
CSkillDLG::CSkillDLG( int iType )
{
	m_iCurrentSkillTab	= TAB_BASIC;
}

CSkillDLG::~CSkillDLG()
{
	
}

 
unsigned int CSkillDLG::Process(UINT uiMsg,WPARAM wParam,LPARAM lParam)
{
    if (!IsVision()) return 0;
    if (m_rmlActive)
    {
        if (LunaRmlDx9::IsReady() && LunaRmlSkill::Fits(::getScreenWidth(),::getScreenHeight()))
            return RmlProcess(uiMsg,wParam,lParam);
        RmlRestore();
    }
	unsigned iProcID = 0;
	if( iProcID = CTDialog::Process(uiMsg,wParam,lParam)) 
	{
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


void CSkillDLG::Draw()
{
	if( !IsVision() ) return ;
	if (RmlDraw()) return;
	CTDialog::Draw();

	DrawTexts();
}

bool CSkillDLG::On_LButtonUP( unsigned iProcID , WPARAM wParam, LPARAM lParam )
{
	switch( iProcID )
	{
	case IID_BTN_ICONIZE:
		g_itMGR.AddDialogIcon( 	GetDialogType() );
		break;
	case IID_BTN_CLOSE:
		Hide();
		break;
	case IID_BTN_OPEN_SKILLTREE:
		g_itMGR.OpenDialog( DLG_TYPE_SKILLTREE );
		break;
	default:
		break;
	}
	
	return true;
}


void CSkillDLG::DrawTexts()
{
	D3DXMATRIX mat;	
	
	D3DXMatrixTranslation( &mat, (float)( m_sPosition.x + 41 ), (float)(m_sPosition.y + m_iHeight - 22 ),0.0f);
	::setTransformSprite( mat );

	

	::drawFontf( g_GameDATA.m_hFONT[ FONT_NORMAL ], true, 0,0, g_dwWHITE, "%d" , g_pAVATAR->GetCur_SkillPOINT());		

}

bool CSkillDLG::IsValidLevelUp( int iSkillSlotIdx )
{
	if( iSkillSlotIdx  < 0 ) 
		return false;

	short nSkillIDX = g_pAVATAR->m_Skills.m_nSkillINDEX[iSkillSlotIdx];

	///스킬레벨이 10이상이거나 필요 포인트보다 현재 포인트가 적다면 false
	if ( SKILL_1LEV_INDEX( nSkillIDX) != SKILL_1LEV_INDEX( nSkillIDX + 1 ) ||
		 SKILL_LEVEL( nSkillIDX ) + 1   != SKILL_LEVEL( nSkillIDX + 1) ) {
		return false;
	}

	if( g_pAVATAR->Get_NeedPoint2SkillUP( (short)iSkillSlotIdx ) <= 0 )
		return false;

	if( g_pAVATAR->Get_NeedPoint2SkillUP( (short)iSkillSlotIdx ) > g_pAVATAR->GetCur_SkillPOINT() )
		return false;


	int iNeedAbilityType = 0;
	for( int i = 0; i < SKILL_NEED_ABILITY_TYPE_CNT; ++i)
	{
		iNeedAbilityType  = SKILL_NEED_ABILITY_TYPE( nSkillIDX,i );
		if( iNeedAbilityType )
		{
			if( g_pAVATAR->Get_AbilityValue( iNeedAbilityType ) < SKILL_NEED_ABILITY_VALUE( nSkillIDX, i ))
				return false;
		}
	}

	return true;
}

bool CSkillDLG::IsVision()
{
	if( g_pAVATAR == NULL )
		return CTDialog::IsVision();
	else
		return( CTDialog::IsVision() && g_pAVATAR->Get_HP() > 0 );

	return false;
}
//-----------------------------------------------------------------------------------------------------
/// @brief 스킬에 대한 소모 능력치및 기타 변경사항에 대한 인터페이스 적용을 위한 Method
//-----------------------------------------------------------------------------------------------------
void CSkillDLG::UpdateSkillLists()
{
	CZListBox*		pListBox	= NULL;
	CJContainer *pContainer		= NULL;
	CTabbedPane* pTabbedPane	= NULL;
	CWinCtrl* pCtrl = Find( IID_TABBEDPANE );
	assert( pCtrl );
	if( pCtrl == NULL )
		return;

	pTabbedPane = (CTabbedPane*)pCtrl;


	pContainer = pTabbedPane->GetTabContainer( IID_TAB_BASIC );
	pCtrl = pContainer->Find( IID_ZLISTBOX_BASIC );
	assert( pCtrl );

	if( pCtrl )
	{
		pListBox =(CZListBox*)pCtrl;
		UpdateSkillListBySkillLevelUp( pListBox );
	}

	pContainer = pTabbedPane->GetTabContainer( IID_TAB_ACTIVE );
	pCtrl = pContainer->Find( IID_ZLISTBOX_ACTIVE );
	assert( pCtrl );
	if( pCtrl )
	{
		pListBox =(CZListBox*)pCtrl;
		UpdateSkillListBySkillLevelUp( pListBox );
	}


	pContainer = pTabbedPane->GetTabContainer( IID_TAB_PASSIVE );
	pCtrl = pContainer->Find( IID_ZLISTBOX_PASSIVE );
	assert( pCtrl );
	if( pCtrl )
	{
		pListBox =(CZListBox*)pCtrl;
		UpdateSkillListBySkillLevelUp( pListBox );
	}

}
void CSkillDLG::UpdateSkillListBySkillLevelUp( CZListBox* pListBox )
{

	assert( pListBox );
	if( NULL == pListBox )
		return;

	CSkillListItem* pSkillListItem = NULL;
	int max_size = pListBox->GetSize();

	for( int i = 0 ; i < max_size; ++i )
	{
		pSkillListItem = (CSkillListItem*)pListBox->GetItem( i );
		pSkillListItem->Update();
	}
}

void CSkillDLG::Update( CObservable* pObservable, CTObject* pObj )
{
	assert( pObservable );
	assert( pObj );

	if( pObj == NULL || strcmp( pObj->toString(), "CTEventSkill" ) )
	{
		assert( 0 && "Invalid Event Type or Null" );
		return;
	}

	CTEventSkill* pEvent = (CTEventSkill*)pObj;

	int iSkillSlotIndex = pEvent->GetIndex();
	int iPage = iSkillSlotIndex / MAX_LEARNED_SKILL_PER_PAGE;
	if (m_rmlActive) RmlResetInput();


	switch( pEvent->GetID() )
	{
	case CTEventSkill::EID_LEVELUP :
		{
			UpdateSkillLists();
		}
		break;
	case CTEventSkill::EID_ADD_SKILL :
		{
			CZListBox*		pListBox	= NULL;
			CJContainer *pContainer		= NULL;
			CTabbedPane* pTabbedPane	= NULL;
			CWinCtrl* pCtrl = Find( IID_TABBEDPANE );
			assert( pCtrl );
			if( pCtrl == NULL )
				break;

			pTabbedPane = (CTabbedPane*)pCtrl;

			switch( iPage )
			{
			case TAB_BASIC:
				pContainer = pTabbedPane->GetTabContainer( IID_TAB_BASIC );
				pCtrl = pContainer->Find( IID_ZLISTBOX_BASIC );
				assert( pCtrl );
				if( pCtrl )
					pListBox =(CZListBox*)pCtrl;
				break;
			case TAB_ACTIVE:
				pContainer = pTabbedPane->GetTabContainer( IID_TAB_ACTIVE );
				pCtrl = pContainer->Find( IID_ZLISTBOX_ACTIVE );
				assert( pCtrl );
				if( pCtrl )
					pListBox =(CZListBox*)pCtrl;
				break;
			case TAB_PASSIVE:
				pContainer = pTabbedPane->GetTabContainer( IID_TAB_PASSIVE );
				pCtrl = pContainer->Find( IID_ZLISTBOX_PASSIVE );
				assert( pCtrl );
				if( pCtrl )
					pListBox =(CZListBox*)pCtrl;
				break;
			default:
				break;
			}

			if( pListBox )
			{
				CIconSkill* pIcon		= new CIconSkill( iSkillSlotIndex );
				CSkillListItem* pItem	= new CSkillListItem;
				pItem->Show();
				pItem->SetIcon(pIcon );
				pListBox->Add( pItem );
			}
			break;
		}
	case CTEventSkill::EID_DEL_SKILL :
		{
			CJContainer*	pContainer	= NULL;
			CTabbedPane*	pTabbedPane	= NULL;
			CZListBox*		pListBox	= NULL;
			CWinCtrl* pCtrl = Find( IID_TABBEDPANE );
			assert( pCtrl );
			if( pCtrl == NULL )
				break;

			pTabbedPane = (CTabbedPane*)pCtrl;

			switch( iPage )
			{
			case TAB_BASIC:
				pContainer = pTabbedPane->GetTabContainer( IID_TAB_BASIC );
				pCtrl = pContainer->Find( IID_ZLISTBOX_BASIC );
				assert( pCtrl );
				if( pCtrl )
					pListBox =(CZListBox*)pCtrl;
				break;
			case TAB_ACTIVE:
				pContainer = pTabbedPane->GetTabContainer( IID_TAB_ACTIVE );
				pCtrl = pContainer->Find( IID_ZLISTBOX_ACTIVE );
				assert( pCtrl );
				if( pCtrl )
					pListBox =(CZListBox*)pCtrl;
				break;
			case TAB_PASSIVE:
				pContainer = pTabbedPane->GetTabContainer( IID_TAB_PASSIVE );
				pCtrl = pContainer->Find( IID_ZLISTBOX_PASSIVE );
				assert( pCtrl );
				if( pCtrl )
					pListBox =(CZListBox*)pCtrl;

				break;
			default:
				break;
			}

			if( pListBox )
				RemoveSkillListItem( pListBox, iSkillSlotIndex );

			break;
		}
	default:
//		assert( 0 && "Invalid Event Skill Type");
		break;
	}
}

void CSkillDLG::RemoveSkillListItem( CZListBox* pListBox, int iSkillSlotIndex )
{
	CSkillListItem* pItem;
	CWinCtrl* pCtrl = NULL;
	CIconSkill* pSkillIcon = NULL;
	for( int i = 0 ; i < pListBox->GetSize(); ++i )
	{
		pCtrl = pListBox->GetItem( i );
		assert( pCtrl );
		if( pCtrl )
		{
			pItem = (CSkillListItem*)pCtrl;
			pSkillIcon = pItem->GetIcon();
			assert( pSkillIcon );
			if( pSkillIcon )
			{
				if( pSkillIcon->GetSkillSlotFromIcon() == iSkillSlotIndex )
				{
					pListBox->DelItem( i );
					break;
				}
			}
		}
	}
}

bool CSkillDLG::Create( const char* IDD )
{
	if( CTDialog::Create( IDD ) )
	{
		if( CWinCtrl* p = Find( IID_BTN_OPEN_SKILLTREE ) )
		{
			if( p->GetControlType() == CTRL_BUTTON )
			{
				CTButton* pBtn = (CTButton*)p;
				pBtn->SetText( STR_SKILLTREE );
			}
		}
		return true;
	}
	return false;
}

void CSkillDLG::Show( )
{
	CTDialog::Show();
	if( g_pAVATAR )
	{
		if( g_pAVATAR->Get_JOB() )
			ShowChild( IID_BTN_OPEN_SKILLTREE );
		else
			HideChild( IID_BTN_OPEN_SKILLTREE );
	}

	UpdateSkillLists();

}
CZListBox* CSkillDLG::RmlList(int tab)
{
    CWinCtrl* control = Find(IID_TABBEDPANE);
    if (!control || control->GetControlType() != CTRL_TABBEDPANE) return nullptr;
    CTabbedPane* pane = static_cast<CTabbedPane*>(control);
    const int nativeTabs[] = {IID_TAB_BASIC,IID_TAB_ACTIVE,IID_TAB_PASSIVE};
    const int lists[] = {IID_ZLISTBOX_BASIC,IID_ZLISTBOX_ACTIVE,IID_ZLISTBOX_PASSIVE};
    if (tab<0 || tab>2) return nullptr;
    CJContainer* container = pane->GetTabContainer(nativeTabs[tab]);
    if (!container) return nullptr;
    control = container->Find(lists[tab]);
    return control && control->GetControlType()==CTRL_ZLISTBOX
        ? static_cast<CZListBox*>(control) : nullptr;
}

int CSkillDLG::RmlCount()
{
    CZListBox* list=RmlList(m_iCurrentSkillTab);
    return list ? list->GetSize() : 0;
}

CSkillListItem* CSkillDLG::RmlItem(int row)
{
    using namespace LunaRmlSkill;
    CZListBox* list=RmlList(m_iCurrentSkillTab);
    if (!list || row<0 || row>=Rows) return nullptr;
    int& offset=m_rmlScroll[m_iCurrentSkillTab];
    offset=Clamp(offset,0,Last(list->GetSize()));
    const int index=offset+row;
    if (index>=list->GetSize()) return nullptr;
    return static_cast<CSkillListItem*>(list->GetItem(index));
}

bool CSkillDLG::RmlTreeVisible()
{
    CWinCtrl* tree=Find(IID_BTN_OPEN_SKILLTREE);
    return tree && tree->IsVision() && tree->IsEnable() &&
        g_pAVATAR && g_pAVATAR->Get_JOB()!=0;
}

void CSkillDLG::RmlResetClicks()
{
    for (int tab=0;tab<3;++tab)
    {
        CZListBox* list=RmlList(tab);
        if (!list) continue;
        for (int i=0;i<list->GetSize();++i)
            if (CSkillListItem* item=static_cast<CSkillListItem*>(list->GetItem(i)))
                item->RmlResetIcon();
    }
}

void CSkillDLG::RmlResetInput()
{
    RmlResetClicks();
    m_rmlPressed=LunaRmlSkill::Nothing;
    m_rmlHover=LunaRmlSkill::Nothing;
    m_rmlPressedSlot=-1;
    m_rmlWheel=0;
}

void CSkillDLG::RmlMove(int x,int y)
{
    using namespace LunaRmlSkill;
    const POINT offset=GetOffset();
    const int sw=::getScreenWidth(), sh=::getScreenHeight();
    POINT parent={Clamp(x,0,sw>Width?sw-Width:0)-offset.x,
        Clamp(y,0,sh>Height?sh-Height:0)-offset.y};
    CTDialog::MoveWindow(parent);
}

void CSkillDLG::RmlPlaceRows()
{
    using namespace LunaRmlSkill;
    const POINT pos=GetPosition();
    for (int i=0;i<Rows;++i)
    {
        CSkillListItem* item=RmlItem(i);
        if (!item) continue;
        const Box box=Icon(i);
        POINT iconPos={pos.x+box.x,pos.y+box.y};
        item->RmlPlace(iconPos);
    }
}

bool CSkillDLG::RmlApply()
{
    using namespace LunaRmlSkill;
    if (!m_rmlActive)
    {
        // Preserve the actual legacy selected tab, and keep the original
        // CZListBox data/observer machinery. RML owns only visible layout.
        for (int i=0;i<3;++i) if (!RmlList(i)) return false;
        CTabbedPane* pane=static_cast<CTabbedPane*>(Find(IID_TABBEDPANE));
        const int selected=pane->GetSelectedIndex();
        m_iCurrentSkillTab=selected==IID_TAB_ACTIVE?TAB_ACTIVE:
            selected==IID_TAB_PASSIVE?TAB_PASSIVE:TAB_BASIC;
        m_rmlOldWidth=GetWidth();
        m_rmlOldHeight=GetHeight();
        for (int i=0;i<3;++i)
            m_rmlScroll[i]=Clamp(m_rmlScroll[i],0,Last(RmlList(i)->GetSize()));
        RmlResetInput();
        SetWidth(Width); SetHeight(Height);
        m_rmlActive=true;
    }
    const POINT pos=GetPosition();
    if (pos.x<0||pos.y<0||pos.x+Width>::getScreenWidth()||pos.y+Height>::getScreenHeight())
        RmlMove(pos.x,pos.y);
    RmlPlaceRows();
    return true;
}

void CSkillDLG::RmlRestore()
{
    if (!m_rmlActive) return;
    RmlResetInput();
    const POINT pos=GetPosition(), offset=GetOffset();
    SetWidth(m_rmlOldWidth); SetHeight(m_rmlOldHeight);
    for (int i=0;i<3;++i)
        if (CZListBox* list=RmlList(i)) list->SetValue(m_rmlScroll[i]);
    POINT parent={pos.x-offset.x,pos.y-offset.y};
    CTDialog::MoveWindow(parent);
    m_rmlActive=false;
}

void CSkillDLG::RmlSelectTab(int tab)
{
    if (tab<0 || tab>2 || tab==m_iCurrentSkillTab) return;
    RmlResetInput();
    const int order[]={IID_TAB_BASIC,IID_TAB_ACTIVE,IID_TAB_PASSIVE};
    CTabbedPane* pane=static_cast<CTabbedPane*>(Find(IID_TABBEDPANE));
    if (pane && pane->SetSelectedIndex(order[tab]))
    {
        m_iCurrentSkillTab=tab;
        RmlPlaceRows();
    }
}

void CSkillDLG::RmlScrollTo(int value)
{
    using namespace LunaRmlSkill;
    int& offset=m_rmlScroll[m_iCurrentSkillTab];
    const int next=Clamp(value,0,Last(RmlCount()));
    if (next==offset) return;
    RmlResetClicks();
    if (m_rmlPressed!=Track)
    {
        m_rmlPressed=Nothing;
        m_rmlPressedSlot=-1;
    }
    offset=next;
    RmlPlaceRows();
}

int CSkillDLG::RmlHit(POINT mouse)
{
    using namespace LunaRmlSkill;
    const POINT pos=GetPosition();
    const int x=mouse.x-pos.x,y=mouse.y-pos.y;
    const int count=RmlCount();
    const int offset=m_rmlScroll[m_iCurrentSkillTab];
    int action=Hit(x,y,Visible(count,offset),RmlTreeVisible());
    if (action>=PlusFirst && action<PlusFirst+Rows)
    {
        const int row=action-PlusFirst;
        CSkillListItem* item=RmlItem(row);
        if (!item || !item->RmlHasNext()) action=RowFirst+row;
    }
    return action;
}

bool CSkillDLG::RmlDraw()
{
    using namespace LunaRmlSkill;
    const int sw=::getScreenWidth(),sh=::getScreenHeight();
    View view;
    if (!g_pAVATAR || !Ensure(sw,sh,view) || !RmlApply())
    {
        RmlRestore();
        return false;
    }
    const POINT pos=GetPosition();
    Px(view.Get("panel"),"left",pos.x);
    Px(view.Get("panel"),"top",pos.y);

    const char* tabs[]={"basic","active","passive"};
    for (int i=0;i<3;++i)
        Button(view.Get(tabs[i]),Tab(i),TabFirst+i,m_rmlHover,m_rmlPressed,i==m_iCurrentSkillTab);
    Button(view.Get("close"),CloseBox,Close,m_rmlHover,m_rmlPressed);
    LunaRmlSkill::Show(view.Get("tree"),RmlTreeVisible());
    Button(view.Get("tree"),TreeBox,Tree,m_rmlHover,m_rmlPressed);
    Text(view.Get("sp"),std::to_string(g_pAVATAR->GetCur_SkillPOINT()));

    const int count=RmlCount();
    int& offset=m_rmlScroll[m_iCurrentSkillTab];
    offset=Clamp(offset,0,Last(count));
    const bool scrollable=Last(count)>0;
    Button(view.Get("scroll_up"),ScrollUp,Up,m_rmlHover,m_rmlPressed,false,offset>0);
    Button(view.Get("scroll_down"),ScrollDown,Down,m_rmlHover,m_rmlPressed,false,offset<Last(count));
    Place(view.Get("scroll_track"),ScrollTrack,1);
    Place(view.Get("scroll_thumb"),Thumb(count,offset),1);
    view.Get("scroll_thumb")->SetClass("is-hover",scrollable&&(m_rmlHover==Track||m_rmlPressed==Track));
    LunaRmlSkill::Show(view.Get("empty"),count==0);

    for (int i=0;i<Rows;++i)
    {
        CSkillListItem* item=RmlItem(i);
        const bool valid=item&&item->RmlValid();
        auto* row=view.Get(Id("row_",i));
        auto* iconFrame=view.Get(Id("icon_",i));
        auto* name=view.Get(Id("name_",i));
        auto* meta=view.Get(Id("meta_",i));
        auto* plus=view.Get(Id("plus_",i));
        auto* cooldown=view.Get(Id("cool_",i));
        for (auto* element:{row,iconFrame,name,meta,plus,cooldown}) LunaRmlSkill::Show(element,valid);
        if (!valid) continue;
        const Box r=Row(i), b=Icon(i);
        Place(row,r,1);
        row->SetClass("is-hover",m_rmlHover==RowFirst+i ||
            m_rmlHover==IconFirst+i || m_rmlHover==PlusFirst+i);
        Place(iconFrame,{b.x-1,b.y-1,b.w+2,b.h+2},1);
        const bool next=item->RmlHasNext();
        const int textWidth=r.w-57-(next?31:0);
        const char* raw=item->GetIcon()->GetName();
        Rml::String title=Escape(raw);
        if (title.empty()) title="Skill "+std::to_string(item->GetIcon()->GetSkillIndex());
        const Rml::String details=Escape(item->RmlMeta().c_str());
        Place(name,{r.x+52,r.y+(details.empty()?12:4),textWidth,19});
        Text(name,title);
        Place(meta,{r.x+52,r.y+23,textWidth,16});
        Text(meta,details);
        LunaRmlSkill::Show(meta,!details.empty());
        LunaRmlSkill::Show(plus,next);
        Button(plus,Plus(i),PlusFirst+i,m_rmlHover,m_rmlPressed);
        const float ratio=item->RmlCooldown();
        const int pixels=ratio>0.0f?Clamp(int(textWidth*ratio+0.5f),1,textWidth):0;
        LunaRmlSkill::Show(cooldown,pixels>0);
        Place(cooldown,{r.x+52,r.y+r.h-4,pixels,3});
    }

    // Render the themed list first, then its real skill-atlas icons.
    // No new scene or sprite pass is opened.
    if (!::flushSprite() || !LunaRmlDx9::RenderContext(view.context,sw,sh))
    {
        RmlRestore();
        return false;
    }
    for (int i=0;i<Rows;++i)
        if (CSkillListItem* item=RmlItem(i))
        {
            const Box b=Icon(i);
            POINT iconPos={pos.x+b.x,pos.y+b.y};
            item->RmlDrawIcon(iconPos);
        }
    return true;
}

unsigned CSkillDLG::RmlProcess(UINT msg,WPARAM wParam,LPARAM lParam)
{
    using namespace LunaRmlSkill;
    switch(msg)
    {
    case WM_MOUSEMOVE: case WM_LBUTTONDOWN: case WM_LBUTTONUP:
    case WM_LBUTTONDBLCLK: case WM_RBUTTONDOWN: case WM_RBUTTONUP:
    case WM_RBUTTONDBLCLK: case WM_MBUTTONDOWN: case WM_MBUTTONUP:
    case WM_MBUTTONDBLCLK: case WM_MOUSEWHEEL: break;
    default: return 0;
    }
    POINT mouse={static_cast<short>(LOWORD(lParam)),static_cast<short>(HIWORD(lParam))};
    if (msg==WM_MOUSEWHEEL && (!g_pCApp || !ScreenToClient(g_pCApp->GetHWND(),&mouse))) return 0;
    const bool inside=IsInside(mouse.x,mouse.y);
    const bool captured=m_rmlPressed!=Nothing;
    const bool consume=ConsumesMouse(inside,m_rmlPressed);
    if (!inside && !captured) return 0;
    const int action=inside?RmlHit(mouse):Nothing;
    m_rmlHover=action;
    const POINT pos=GetPosition();

    if (msg==WM_MOUSEWHEEL && inside)
    {
        m_rmlWheel+=static_cast<short>(HIWORD(wParam));
        const int steps=m_rmlWheel/WHEEL_DELTA;
        m_rmlWheel%=WHEEL_DELTA;
        if (steps) RmlScrollTo(m_rmlScroll[m_iCurrentSkillTab]-steps*3);
    }
    else if (msg==WM_LBUTTONDOWN && inside)
    {
        RmlResetClicks();
        m_rmlPressed=action;
        m_rmlPressedSlot=-1;
        if (action==Drag)
            m_rmlDragOffset={mouse.x-pos.x,mouse.y-pos.y};
        else if (action==Track)
        {
            const Box thumb=Thumb(RmlCount(),m_rmlScroll[m_iCurrentSkillTab]);
            const int y=mouse.y-pos.y;
            m_rmlScrollGrab=Inside(thumb,mouse.x-pos.x,y)?y-thumb.y:thumb.h/2;
            RmlScrollTo(ScrollAt(RmlCount(),y,m_rmlScrollGrab));
        }
        else if (action>=IconFirst && action<IconFirst+Rows)
        {
            if (CSkillListItem* item=RmlItem(action-IconFirst))
                if (item->RmlValid())
                {
                    m_rmlPressedSlot=item->GetIcon()->GetSkillSlotFromIcon();
                    RmlPlaceRows();
                    item->RmlProcessIcon(msg,wParam,lParam);
                }
        }
        else if (action>=PlusFirst && action<PlusFirst+Rows)
        {
            if (CSkillListItem* item=RmlItem(action-PlusFirst))
                if (item->RmlHasNext())
                    m_rmlPressedSlot=item->GetIcon()->GetSkillSlotFromIcon();
        }
    }
    else if (msg==WM_LBUTTONDBLCLK && inside && action>=IconFirst && action<IconFirst+Rows)
    {
        if (CSkillListItem* item=RmlItem(action-IconFirst))
        {
            RmlPlaceRows();
            item->RmlProcessIcon(msg,wParam,lParam);
        }
        RmlResetClicks(); m_rmlPressed=Nothing; m_rmlPressedSlot=-1;
    }
    else if (msg==WM_LBUTTONUP)
    {
        const int pressed=m_rmlPressed;
        const int slot=m_rmlPressedSlot;
        RmlResetClicks();
        m_rmlPressed=Nothing;
        m_rmlPressedSlot=-1;
        if (inside && pressed==action)
        {
            if (action==Close) Hide();
            else if (action==Tree && RmlTreeVisible()) On_LButtonUP(IID_BTN_OPEN_SKILLTREE,wParam,lParam);
            else if (action>=TabFirst && action<TabFirst+3) RmlSelectTab(action-TabFirst);
            else if (action==Up) RmlScrollTo(m_rmlScroll[m_iCurrentSkillTab]-1);
            else if (action==Down) RmlScrollTo(m_rmlScroll[m_iCurrentSkillTab]+1);
            else if (action>=PlusFirst && action<PlusFirst+Rows)
                if (CSkillListItem* item=RmlItem(action-PlusFirst))
                    if (item->RmlHasNext() && item->GetIcon()->GetSkillSlotFromIcon()==slot)
                        item->RmlLevelUp();
        }
    }
    // An outside icon release must reach DLG_TYPE_QUICKBAR in CITStateNormal.
    return consume?msg:0;
}

void CSkillDLG::RmlUpdate(POINT mouse)
{
    using namespace LunaRmlSkill;
    const bool active=g_pCApp && g_pCApp->IsActive();
    if (!active || !(GetAsyncKeyState(VK_LBUTTON)&0x8000))
    {
        if (m_rmlPressed!=Nothing)
        {
            RmlResetClicks(); m_rmlPressed=Nothing; m_rmlPressedSlot=-1;
        }
    }
    if (active && m_rmlPressed==Drag)
        RmlMove(mouse.x-m_rmlDragOffset.x,mouse.y-m_rmlDragOffset.y);
    if (active && m_rmlPressed==Track)
        RmlScrollTo(ScrollAt(RmlCount(),mouse.y-GetPosition().y,m_rmlScrollGrab));
    RmlPlaceRows();
    const auto* top=CTDialog::GetProcessMouseOverDialog();
    const bool over=active && IsInside(mouse.x,mouse.y) && (!top||top==this);
    m_rmlHover=Nothing;
    if (over)
    {
        CTDialog::SetProcessMouseOverDialog(this);
        CWinCtrl::SetProcessMouseOver(true);
        m_rmlHover=RmlHit(mouse);
    }

    if (active && m_rmlPressed>=IconFirst && m_rmlPressed<IconFirst+Rows)
    {
        if (CSkillListItem* item=RmlItem(m_rmlPressed-IconFirst))
            if (item->RmlValid() && item->GetIcon()->GetSkillSlotFromIcon()==m_rmlPressedSlot)
                item->RmlUpdateIcon(mouse);
    }
    if (over)
    {
        int row=-1;
        bool plus=false;
        if (m_rmlHover>=PlusFirst && m_rmlHover<PlusFirst+Rows)
        { row=m_rmlHover-PlusFirst; plus=true; }
        else if (m_rmlHover>=IconFirst && m_rmlHover<IconFirst+Rows)
            row=m_rmlHover-IconFirst;
        else if (m_rmlHover>=RowFirst && m_rmlHover<RowFirst+Rows)
            row=m_rmlHover-RowFirst;
        if (row>=0)
            if (CSkillListItem* item=RmlItem(row))
                item->RmlTooltip(mouse,plus);
    }

    // The logical dialog keeps its command queue and network behavior.
    if (CTCommand* command=GetTCommand())
    {
        if (command->Exec(this)) delete command;
        else if (command->IsWaitExecSucceed()) Push_Front_Cmd(command);
        else Push_Back_Cmd(command);
    }
}

void CSkillDLG::Update(POINT mouse)
{
    if (!IsVision())
    {
        if (m_rmlActive) RmlResetInput();
        return;
    }
    if (m_rmlActive)
    {
        if (!LunaRmlDx9::IsReady() || !LunaRmlSkill::Fits(::getScreenWidth(),::getScreenHeight()))
            RmlRestore();
        else
        {
            RmlUpdate(mouse);
            return;
        }
    }
    CTDialog::Update(mouse);
}

void CSkillDLG::Hide()
{
    RmlRestore();
    CTDialog::Hide();
}
