
#include "StdAfx.h"
#include "QuickToolBAR.h"
#include "../it_mgr.h"
#include "../CDragItem.h"
#include "../CTDrawImpl.h"
#include "../IO_ImageRes.h"
#include "../../GameCommon/Skill.h"	

#include "../../OBJECT.h"
#include "../../Network/CNetwork.h"
#include "../../Common/IO_STB.h"


#include "../../System/CGame.h"
#include "../../JCommandState.h"	
#include "../../GameCommon/CSkillCommand.h"
#include "../../gamecommon/item.h"
#include "../Icon/CIconQuick.h"
#include "../Icon/CIconItem.h"
#include "../command/dragcommand.h"

#include "../../GameData/Event/CTEventItem.h"
#include "../../Country.h"

#include "TPane.h"
#include "TEditBox.h"
#include "TImage.h"
#include "ResourceMgr.h"
#include "TControlMgr.h"

//#define TYPE1_BODY_SIZE		4	//몸통
//#define TYPE1_TAIL_SIZE		33	//슬롯박스 크기 
//#define TYPE2_BODY_SIZE		30
//#define TYPE2_TAIL_SIZE		33

#ifdef _NEWUI

CQuickBAR::CQuickBAR( int iType )
{
	SetDialogType( iType );
	m_nCurrentPage	= 0;
	m_nType			= TYPE_HORIZONTAL;
	m_nCurrentPage	= 0;	

	m_pDragItem = new CDragItem;
	CTCommand* pCmd = new CTCmdDragItemFromQuickBar;
	m_pDragItem->AddTarget( CDragItem::TARGET_ALL, pCmd );
	pCmd = new CTCmdMoveIconInQuickBar;
	m_pDragItem->AddTarget( DLG_TYPE_QUICKBAR , pCmd );

	m_pCmdDragItemFromQuickBar = new CTCmdDragItemFromQuickBar;

	for( int i = 0 ; i < HOT_ICONS_PER_PAGE; ++i )
	{
		m_QuickSlot[i].SetParent( iType );
		m_QuickSlot[i].SetDragAvailable();
		m_QuickSlot[i].SetDragItem( m_pDragItem );		
		m_QuickSlot[i].SetControlID( IID_SLOT + i );
		this->Add( &m_QuickSlot[i] );		
	}
}

CQuickBAR::~CQuickBAR()
{	
	if( m_pDragItem )
	{
		delete m_pDragItem;
		m_pDragItem = NULL;
	}
}

void CQuickBAR::Show()
{
	CTDialog::Show();
	ChangeType( m_nType );
}

void CQuickBAR::Draw()
{
	if( !IsVision() ) return;

	CTDialog::Draw();

	/// 게이지 진행상태를 보여주기 위해서..
	::endSprite();
	::beginSprite( D3DXSPRITE_ALPHABLEND ); 

	/// quick slot rendering
	DrawQuickSlot();
}


//----------------------------------------------------------------------------------------------------
/// @param
/// @brief 각 CSlot 들의 MoveWindow 호출..
//----------------------------------------------------------------------------------------------------

void CQuickBAR::MoveWindow( POINT pt )
{
	/// offset 먼저 설정..
	UpdateCSlotPosition();

	CTDialog::MoveWindow( pt );
}


/// quick slot rendering
void CQuickBAR::DrawQuickSlot()
{
}

//----------------------------------------------------------------------------------------------------
/// @param PINT ptMouse
/// @brief	매프레임 호출..
//----------------------------------------------------------------------------------------------------

void CQuickBAR::Update( POINT ptMouse )
{
	if( !IsVision() ) return;

	CTDialog::Update( ptMouse );
}


//----------------------------------------------------------------------------------------------------
/// @param
/// @brief 유져 이벤트( 마우스, 키보드.. ) 처리..
//----------------------------------------------------------------------------------------------------

unsigned int CQuickBAR::Process( UINT uiMsg, WPARAM wParam, LPARAM lParam )
{
	switch( uiMsg )
	{
	case WM_SYSKEYDOWN :
		switch( wParam )
		{
		case '1':
			m_nCurrentPage = 0;
			UpdateHotIconSlot();
			return uiMsg;
			break;
		case '2':
		case VK_F10:
			m_nCurrentPage = 1;
			UpdateHotIconSlot();
			return uiMsg;
		case '3':
			m_nCurrentPage = 2;
			UpdateHotIconSlot();
			return uiMsg;
		case '4':
			m_nCurrentPage = 3;
			UpdateHotIconSlot();
			return uiMsg;

		default:
			break;
		}
		break;
	case WM_KEYUP:
		{
			switch ( wParam ) 
			{
			case '1':
			case '2':
			case '3':
			case '4':
				{
					if( CCountry::GetSingleton().IsApplyNewVersion() && CTControlMgr::GetInstance()->GetKeyboardInputType() == CTControlMgr::INPUTTYPE_NORMAL && NULL == CTEditBox::s_pFocusEdit )
					{
						m_nCurrentPage = wParam - '1';
						UpdateHotIconSlot();
						return uiMsg;
					}
				}
				break;
			case VK_F1:
			case VK_F2:
			case VK_F3:
			case VK_F4:
			case VK_F5:
			case VK_F6:
			case VK_F7:
			case VK_F8:
				{
					CIcon* pIcon = m_QuickSlot[ wParam - VK_F1 ].GetIcon();			
					if( pIcon )
						pIcon->ExecuteCommand();
					return uiMsg;
				}
			case VK_F9:
				m_nCurrentPage = 0;
				UpdateHotIconSlot();
				return uiMsg;
			case VK_F11:
				m_nCurrentPage = 2;
				UpdateHotIconSlot();
				return uiMsg;
			case VK_F12:
				m_nCurrentPage = 3;
				UpdateHotIconSlot();
				return uiMsg;

			default:
				break;
			}
			break;
		}
	default:
		break;
	}


	
	if(!IsVision()) return 0;

	unsigned iProcID = 0;
	if( iProcID = CTDialog::Process(uiMsg,wParam,lParam) )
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


//----------------------------------------------------------------------------------------------------
/// @param
/// @brief update cslot of hoticon
//----------------------------------------------------------------------------------------------------
void CQuickBAR::UpdateHotIconSlot()
{
	for( int i = 0 ; i < HOT_ICONS_PER_PAGE; i++ )
	{
		m_QuickSlot[ i ].DetachIcon();

		CHotIconSlot* pHotIconSlot	= g_pAVATAR->GetHotIconSlot();
		CIcon* pIcon				= pHotIconSlot->GetHotIcon( m_nCurrentPage * HOT_ICONS_PER_PAGE + i );

		m_QuickSlot[ i ].AttachIcon( pIcon );
	}
	
	UpdateCSlotPosition();
	

	
}


//----------------------------------------------------------------------------------------------------
/// @param
/// @brief 현재의 상태에 따라 각 Slot 객체들의 위치를 갱신한다.
//----------------------------------------------------------------------------------------------------

void CQuickBAR::UpdateCSlotPosition()
{
	POINT pt = { 0, 0 };

	if( m_nType == TYPE_HORIZONTAL )
	{
		pt.y = 2; 
		for( int i = 0 ; i < HOT_ICONS_PER_PAGE ; ++i )
		{			
			pt.x = 21 + i * 42;
			m_QuickSlot[i].SetOffset( pt );
		}
	}
	else
	{
		pt.x = 2;
		for( int i = 0; i < HOT_ICONS_PER_PAGE; ++i )
		{			
            pt.y = 21 + i * 42;
			m_QuickSlot[i].SetOffset( pt );
		}
	}

	CWinCtrl * pCtrl = NULL;

	if( m_nType == TYPE_HORIZONTAL )
	{
		pCtrl = Find( "HORIZONTAL" );
	}
	else
	{
		pCtrl = Find( "VERTICAL" );
	}

	if( pCtrl == NULL )	return;

	///현재 페이지번호를 바꾸어 준다.
	CWinCtrl* pCtrl1	= pCtrl->Find( "1" );
	CWinCtrl* pCtrl2	= pCtrl->Find( "2" );
	CWinCtrl* pCtrl3	= pCtrl->Find( "3" );
	CWinCtrl* pCtrl4	= pCtrl->Find( "4" );	

	if( pCtrl1 && pCtrl2 && pCtrl3 && pCtrl4 )
	{
		pCtrl1->Hide();	pCtrl2->Hide();	pCtrl3->Hide();	pCtrl4->Hide();

		switch( m_nCurrentPage )
		{
		case 0:
			pCtrl1->Show();
			break;
		case 1:
			pCtrl2->Show();
			break;
		case 2:
			pCtrl3->Show();
			break;
		case 3:
			pCtrl4->Show();
			break;
		}
	}
}


//----------------------------------------------------------------------------------------------------
/// @param
/// @brief 현재 선택된 퀵 슬롯을 얻는다. 절대위치 슬롯번호이다.
//----------------------------------------------------------------------------------------------------

short CQuickBAR::GetMouseClickSlot( POINT& ptMouse )
{
	/// 현재 페이지에 등록된 슬롯들을 돌며 체크
	for( int i = 0 ; i < HOT_ICONS_PER_PAGE; i++ )
	{
		if( m_QuickSlot[ i ].IsInside( ptMouse.x, ptMouse.y ) == true )
		{
			return m_nCurrentPage * HOT_ICONS_PER_PAGE + i;
		}
	}

	return -1;
}
//----------------------------------------------------------------------------------------------------
/// @param
/// @brief process each child control..
//----------------------------------------------------------------------------------------------------

bool CQuickBAR::On_LButtonUP( unsigned iProcID, WPARAM wParam, LPARAM lParam )
{	
	switch( iProcID )
	{
	case IID_BTN_HORIZONTAL_PREV:
	case IID_BTN_VERTICAL_PREV:
		{
			--m_nCurrentPage;
			if( m_nCurrentPage < 0 )
				m_nCurrentPage = MAX_ICONS_PAGES -1;

			UpdateHotIconSlot();
			break;
		}
	case IID_BTN_HORIZONTAL_NEXT:
	case IID_BTN_VERTICAL_NEXT:
		{
			m_nCurrentPage++;

			if( m_nCurrentPage >= MAX_ICONS_PAGES ) 
				m_nCurrentPage = 0;

			UpdateHotIconSlot();
		}
		return true;
	case IID_BTN_ROTATE:
		{
			if( m_nType == TYPE_HORIZONTAL )
				ChangeType( TYPE_VERTICAL );
			else
				ChangeType( TYPE_HORIZONTAL );

			UpdateCSlotPosition();	

			break;
		}
	default:
		break;
	}

	

	return false;
}

//----------------------------------------------------------------------------------------------------
/// @param
/// @brief Change quick bar type ( vertical <-> horizontal 
/// @todo  Number Image Offset, Rotate Button Offset Change
//----------------------------------------------------------------------------------------------------

void CQuickBAR::ChangeType( int iType , bool bInit )
{
	RECT rc = {0,0,0,0};
	CWinCtrl * ctrl = NULL;

	if( iType == TYPE_HORIZONTAL )
	{
		ShowChild( "HORIZONTAL" );
		HideChild( "VERTICAL");
		ctrl = Find( "HORIZONTAL" );			
	}
	else
	{
		HideChild( "HORIZONTAL" );
		ShowChild( "VERTICAL");
		ctrl = Find( "VERTICAL" );		
	}

	if( ctrl )
	{
		//dlg size.
		SetHeight( ctrl->GetHeight() );
		SetWidth( ctrl->GetWidth() );

		//dlg caption.
		SetRect( &rc, 0, 0, ctrl->GetWidth(), ctrl->GetHeight() );
		ChangeCaptionRect( rc );		
	}

	POINT pt = GetPosition();
	if( pt.x < 0 ) pt.x = 1;
	if( pt.y < 0 ) pt.y = 1;
	if( pt.x + GetWidth()  > g_pCApp->GetWIDTH() )
		pt.x = g_pCApp->GetWIDTH() - GetWidth();

	if( pt.y + GetHeight()  > g_pCApp->GetHEIGHT() )
		pt.y = g_pCApp->GetHEIGHT() - GetHeight();

	m_nType = iType;
	MoveWindow( pt );

}

//----------------------------------------------------------------------------------------------------
/// @param
/// @brief CItemSlot이 변경되어질때마다 호출되는 Method : 추후 CSkillSlot에서도 호출되어질수 있다( Skill이 없어지는 경우가 생긴다면 )
//----------------------------------------------------------------------------------------------------
void CQuickBAR::Update( CObservable* pObservable, CTObject* pObj )
{
	////등록된 아이콘중 아이템이고 위와 같은것일경우 지운다.
	assert( pObservable );

	if( pObj && strcmp( pObj->toString(), "CTEventItem" ) == 0 )
	{
		CTEventItem* pEvent = (CTEventItem*)pObj;

		if( pEvent->GetID() == CTEventItem::EID_DEL_ITEM )///지워지는것만 처리하면된다.
		{
			CIcon* pIcon			= NULL;
			CIconItem* pItemIcon	= NULL;
			CIconQuick* pQuickIcon	= NULL;	

			int iIndex = pEvent->GetIndex();

			for( int i = 0 ; i < HOT_ICONS_PER_PAGE; ++i )
			{
				if( g_pAVATAR->m_HotICONS.m_IconPAGE[ m_nCurrentPage ][ i ].m_cType == 1 )
				{
					if( pIcon = m_QuickSlot[i].GetIcon() )
					{
						pQuickIcon = (CIconQuick*)pIcon;
						pItemIcon  = (CIconItem*)pQuickIcon->GetIcon();
						///인벤토리 인덱스가 같고 지워지는 아이템일경우
						///같은 아이템이 2군데 등록되어 있을수 있다.
						if( pItemIcon->GetIndex() == iIndex  )
						{
							/// Detach시에 pQuickIcon은 파괴된다.( Detach전에 Command실행할것 )
							m_pCmdDragItemFromQuickBar->Exec( pQuickIcon );					
							m_QuickSlot[i].DetachIcon();
						}
					}
				}
			}
		}
	}
	else
	{
		assert( 0 && "CTEvent is NULL or Invalid Type@CQuickBAR::Update" );
	}
}

//*-----------------------------------------------------------------------------------------------------/
/// 서버에 패킷 보내지 않고 클라이언트에서만 Data를 삭제할 경우
/// 게임내에서 캐릭터 선택창으로 이동시 
//*-----------------------------------------------------------------------------------------------------/
void CQuickBAR::Clear()
{
	for( int i = 0; i < HOT_ICONS_PER_PAGE; ++i )
		m_QuickSlot[ i ].DetachIcon();
}

void CQuickBAR::SetInterfacePos_After()
{	
	for( int i = 0 ; i < HOT_ICONS_PER_PAGE; ++i )
	{
		MoveCtrl2ListEnd( m_QuickSlot[i].GetControlID() );		
	}	
}

void CQuickBAR::SetQuickBarType( short nType )
{
	m_nType = nType;
}




#else       // LunaROSE RmlUi skillbar (the active non-_NEWUI client)

#include "../RmlUi/LunaRmlSkillbar.h"
#include "../RmlUi/LunaRmlSkillbarLayout.h"
#include "TButton.h"
#include "TCaption.h"

using namespace LunaSkillbarLayout;

static_assert(HOT_ICONS_PER_PAGE == kSlots, "Skillbar slot count mismatch");
static_assert(MAX_ICONS_PAGES == kPages, "Skillbar page count mismatch");
static_assert(MAX_HOT_ICONS == 48 && sizeof(CHotICONS) == 96,
    "Client and game server must agree on CHotICONS layout");

CQuickBAR::CQuickBAR(int iType)
{
    SetDialogType(iType);
    m_nCurrentPage = 0;
    m_nType = TYPE_HORIZONTAL;

    m_pDragItem = new CDragItem;
    m_pDragItem->AddTarget(CDragItem::TARGET_ALL, new CTCmdDragItemFromQuickBar);
    m_pDragItem->AddTarget(DLG_TYPE_QUICKBAR, new CTCmdMoveIconInQuickBar);
    m_pCmdDragItemFromQuickBar = new CTCmdDragItemFromQuickBar;

    for (int i = 0; i < HOT_ICONS_PER_PAGE; ++i)
    {
        m_QuickSlot[i].SetParent(iType);
        m_QuickSlot[i].SetDragAvailable();
        m_QuickSlot[i].SetDragItem(m_pDragItem);
    }
}

CQuickBAR::~CQuickBAR()
{
    for (auto*& b : m_rmlButtons)
    {
        if (b)
        {
            Remove(b->GetControlID());
            delete b;
            b = nullptr;
        }
    }
    delete m_pCmdDragItemFromQuickBar;
    delete m_pDragItem;
}

// An Rml document owns the visuals; create only the native input controls.
// The old XML path remains accepted by IT_MGR, but its eight-slot layout
// is no longer needed for this dialog.
bool CQuickBAR::Create(const char* /*IDD*/)
{
    const auto layout = Make(false);
    if (!CTDialog::Create(0, 0, layout.width, layout.height))
        return false;
    SetControlID(1);
    SetDefaultPosX(CTDialog::TDXP_CENTER);
    SetDefaultPosY(CTDialog::TDYP_BOTTOM);
    SetDefaultAdjustPosX(0);
    SetDefaultAdjustPosY(-6);
    SetDefaultVisible(true);

    auto* caption = new CTCaption;
    caption->Create(layout.caption.x, layout.caption.y,
        layout.caption.w, layout.caption.h);
    SetCaption(caption);

    for (int i = 0; i < kButtons; ++i)
    {
        const auto r = layout.buttons[i];
        auto* button = new CTButton;
        button->Create(r.x, r.y, r.w, r.h, 0, 0, 0, IMAGE_RES_UI);
        button->SetNoImage();
        button->SetControlID(IID_RML_PAGE1 + i);
        m_rmlButtons[i] = button;
        Add(button);
    }
    ChangeType(TYPE_HORIZONTAL, true);
    return true;
}

void CQuickBAR::Show()
{
    CTDialog::Show();
    ChangeType(m_nType, true);
}

void CQuickBAR::DrawFallback()
{
    // Even if the document is missing, all 48 shortcuts and page buttons
    // are usable. The engine still draws the actual icons/cooldowns.
    const auto layout = Make(m_nType == TYPE_VERTICAL);
    D3DXMATRIX mat;
    D3DXMatrixIdentity(&mat);
    ::setTransformSprite(mat);
    const POINT pos = GetPosition();
    const D3DCOLOR gold = D3DCOLOR_XRGB(240, 212, 131);
    const D3DCOLOR light = D3DCOLOR_XRGB(205, 217, 231);
    ::drawFontf(g_GameDATA.m_hFONT[FONT_NORMAL_BOLD], true,
        pos.x + 6, pos.y + 5, gold, "Skillbar");
    for (int i = 0; i < kPages; ++i)
        ::drawFontf(g_GameDATA.m_hFONT[FONT_NORMAL_BOLD], true,
            pos.x + layout.buttons[i].x + 4,
            pos.y + layout.buttons[i].y + 3,
            i == m_nCurrentPage ? gold : light, "%d", i + 1);
    ::drawFontf(g_GameDATA.m_hFONT[FONT_NORMAL_BOLD], true,
        pos.x + layout.buttons[4].x + 5,
        pos.y + layout.buttons[4].y + 3, gold, "R");
    for (int i = 0; i < kSlots; ++i)
        ::drawFontf(g_GameDATA.m_hFONT[FONT_NORMAL_BOLD], true,
            pos.x + layout.slots[i].x + 9,
            pos.y + layout.slots[i].y - 14, light, "F%d", i + 1);
}

void CQuickBAR::Draw()
{
    if (!IsVision()) return;
    if (!LunaRmlSkillbar::Draw(*this, m_nType == TYPE_VERTICAL,
        m_nCurrentPage, m_rmlButtons))
        DrawFallback();

    // Preserve the original separate sprite batch for cooldown gauges.
    ::endSprite();
    ::beginSprite(D3DXSPRITE_ALPHABLEND);
    DrawQuickSlot();
}

void CQuickBAR::MoveWindow(POINT pt)
{
    // CTDialog's position is parent position + its own offset.
    const POINT offset = GetOffset();
    const int sw = ::getScreenWidth(), sh = ::getScreenHeight();
    if (sw > 0) pt.x = Clamp(int(pt.x + offset.x), GetWidth(), sw) - offset.x;
    if (sh > 0) pt.y = Clamp(int(pt.y + offset.y), GetHeight(), sh) - offset.y;
    CTDialog::MoveWindow(pt);
    UpdateCSlotPosition();
    const POINT pos = GetPosition();
    for (auto& slot : m_QuickSlot)
        slot.MoveWindow(pos);
}

void CQuickBAR::SetInterfacePos_After()
{
    if (m_nType == TYPE_HORIZONTAL && ::getScreenWidth() > 0 &&
        ::getScreenWidth() < Make(false).width)
    {
        ChangeType(TYPE_VERTICAL, true);
        return;
    }
    const POINT pos = GetPosition();
    const POINT offset = GetOffset();
    POINT parent = {pos.x - offset.x, pos.y - offset.y};
    MoveWindow(parent);
}

void CQuickBAR::DrawQuickSlot()
{
    for (auto& slot : m_QuickSlot)
        slot.Draw();
}

void CQuickBAR::Update(POINT ptMouse)
{
    if (!IsVision()) return;
    CTDialog::Update(ptMouse);
    for (auto& slot : m_QuickSlot)
        slot.Update(ptMouse);
}

void CQuickBAR::SelectPage(int page)
{
    if (page < 0 || page >= MAX_ICONS_PAGES || page == m_nCurrentPage)
        return;
    m_nCurrentPage = static_cast<short>(page);
    UpdateHotIconSlot();
}

unsigned int CQuickBAR::Process(UINT uiMsg, WPARAM wParam, LPARAM lParam)
{
    // F10 can arrive as WM_SYSKEYDOWN (there is no SYSKEYUP in AppMsgQ).
    // Execute all F-keys on the initial press, never the auto-repeat.
    // The context bit distinguishes bare F10 from Alt+F10.
    const bool sysF10 = uiMsg == WM_SYSKEYDOWN && wParam == VK_F10 &&
        (lParam & (1L << 29)) == 0;
    if (g_pAVATAR && (uiMsg == WM_KEYDOWN || sysF10) &&
        wParam >= VK_F1 && wParam <= VK_F12)
    {
        if ((lParam & (1L << 30)) == 0)
            if (CIcon* icon = m_QuickSlot[wParam - VK_F1].GetIcon())
                icon->ExecuteCommand();
        return uiMsg;
    }

    // Top-row digits and NumPad 1-4. Keep text entry intact.
    int page = -1;
    if (wParam >= '1' && wParam <= '4')
        page = int(wParam - '1');
    else if (wParam >= VK_NUMPAD1 && wParam <= VK_NUMPAD4)
        page = int(wParam - VK_NUMPAD1);

    if (g_pAVATAR && page >= 0)
    {
        // Keep the older Alt+1..4 shortcut for AutoEnter chat mode.
        const bool altPage = uiMsg == WM_SYSKEYDOWN &&
            wParam >= '1' && wParam <= '4' && (lParam & (1L << 29)) != 0;
        const bool plainPage = uiMsg == WM_KEYUP &&
            CTControlMgr::GetInstance()->GetKeyboardInputType() == CTControlMgr::INPUTTYPE_NORMAL &&
            CTEditBox::s_pFocusEdit == nullptr &&
            !(GetAsyncKeyState(VK_CONTROL) & 0x8000) &&
            !(GetAsyncKeyState(VK_SHIFT) & 0x8000);
        if (altPage || plainPage)
        {
            SelectPage(page);
            return uiMsg;
        }
    }

    // Reset any held slots even when released outside the bar.
    if (uiMsg == WM_LBUTTONUP)
        for (auto& slot : m_QuickSlot)
            slot.ResetClicked();
    if (!IsVision()) return 0;

    // Native CTButton owns the page/rotate clicks; CSlot handles the
    // existing double click, drag/drop, item/skill command behavior.
    const unsigned id = CTDialog::Process(uiMsg, wParam, lParam);
    if (id)
    {
        if (id >= IID_RML_PAGE1 && id <= IID_RML_ROTATE)
        {
            if (uiMsg == WM_LBUTTONUP)
                On_LButtonUP(id, wParam, lParam);
            return uiMsg;
        }
        for (auto& slot : m_QuickSlot)
            if (slot.Process(uiMsg, wParam, lParam))
                return uiMsg;
        return uiMsg;
    }
    return 0;
}

void CQuickBAR::UpdateHotIconSlot()
{
    if (!g_pAVATAR) return;
    CHotIconSlot* icons = g_pAVATAR->GetHotIconSlot();
    for (int i = 0; i < HOT_ICONS_PER_PAGE; ++i)
    {
        m_QuickSlot[i].ResetClicked();
        m_QuickSlot[i].DetachIcon();
        const int index = HotIconStorageIndex(m_nCurrentPage, i);
        if (index >= 0)
            m_QuickSlot[i].AttachIcon(icons->GetHotIcon(index));
    }
}

void CQuickBAR::UpdateCSlotPosition()
{
    const auto layout = Make(m_nType == TYPE_VERTICAL);
    for (int i = 0; i < HOT_ICONS_PER_PAGE; ++i)
    {
        const auto r = layout.slots[i];
        m_QuickSlot[i].SetOffset(r.x, r.y);
        m_QuickSlot[i].SetWidth(r.w);
        m_QuickSlot[i].SetHeight(r.h);
    }
}

short CQuickBAR::GetMouseClickSlot(POINT& ptMouse)
{
    if (!IsVision()) return -1;
    for (int i = 0; i < HOT_ICONS_PER_PAGE; ++i)
        if (m_QuickSlot[i].IsInside(ptMouse.x, ptMouse.y))
            return static_cast<short>(HotIconStorageIndex(m_nCurrentPage, i));
    return -1;
}

bool CQuickBAR::On_LButtonUP(unsigned id, WPARAM, LPARAM)
{
    if (id >= IID_RML_PAGE1 && id < IID_RML_ROTATE)
    {
        SelectPage(int(id - IID_RML_PAGE1));
        return true;
    }
    if (id == IID_RML_ROTATE)
    {
        ChangeType(m_nType == TYPE_HORIZONTAL ? TYPE_VERTICAL : TYPE_HORIZONTAL);
        return true;
    }
    return false;
}

void CQuickBAR::ChangeType(int type, bool initial)
{
    type = type == TYPE_VERTICAL ? TYPE_VERTICAL : TYPE_HORIZONTAL;
    // Keep the layout usable on a particularly narrow client.
    const int sw = ::getScreenWidth();
    if (type == TYPE_HORIZONTAL && sw > 0 && sw < Make(false).width)
        type = TYPE_VERTICAL;

    const auto layout = Make(type == TYPE_VERTICAL);
    POINT pos = GetPosition();
    if (!initial && type != m_nType)
    {
        pos.x += (GetWidth() - layout.width) / 2;
        pos.y += (GetHeight() - layout.height) / 2;
    }
    m_nType = static_cast<short>(type);
    SetWidth(layout.width);
    SetHeight(layout.height);

    for (int i = 0; i < kButtons; ++i)
    {
        if (!m_rmlButtons[i]) continue;
        const auto r = layout.buttons[i];
        m_rmlButtons[i]->SetOffset(r.x, r.y);
        m_rmlButtons[i]->SetWidth(r.w);
        m_rmlButtons[i]->SetHeight(r.h);
        m_rmlButtons[i]->SetButtonState(CTButton::BS_NORMAL);
    }
    const auto c = layout.caption;
    RECT captionRect = {c.x, c.y, c.x + c.w, c.y + c.h};
    ChangeCaptionRect(captionRect);

    const POINT offset = GetOffset();
    POINT parent = {pos.x - offset.x, pos.y - offset.y};
    MoveWindow(parent);
}

void CQuickBAR::Update( CObservable* pObservable, CTObject* pObj )
{
	////등록된 아이콘중 아이템이고 위와 같은것일경우 지운다.
	assert( pObservable );

	if( pObj && strcmp( pObj->toString(), "CTEventItem" ) == 0 )
	{
		CTEventItem* pEvent = (CTEventItem*)pObj;

		if( pEvent->GetID() == CTEventItem::EID_DEL_ITEM )///지워지는것만 처리하면된다.
		{
			CIcon* pIcon			= NULL;
			CIconItem* pItemIcon	= NULL;
			CIconQuick* pQuickIcon	= NULL;	

			int iIndex = pEvent->GetIndex();

			for( int i = 0 ; i < HOT_ICONS_PER_PAGE; ++i )
			{
				if( g_pAVATAR->m_HotICONS.m_IconLIST[ HotIconStorageIndex(m_nCurrentPage, i) ].m_cType == 1 )
				{
					if( pIcon = m_QuickSlot[i].GetIcon() )
					{
						pQuickIcon = (CIconQuick*)pIcon;
						pItemIcon  = (CIconItem*)pQuickIcon->GetIcon();
						///인벤토리 인덱스가 같고 지워지는 아이템일경우
						///같은 아이템이 2군데 등록되어 있을수 있다.
						if( pItemIcon->GetIndex() == iIndex  )
						{
							/// Detach시에 pQuickIcon은 파괴된다.( Detach전에 Command실행할것 )
							m_pCmdDragItemFromQuickBar->Exec( pQuickIcon );					
							m_QuickSlot[i].DetachIcon();
						}
					}
				}
			}
		}
	}
	else
	{
		assert( 0 && "CTEvent is NULL or Invalid Type@CQuickBAR::Update" );
	}
}

//*-----------------------------------------------------------------------------------------------------/
/// 서버에 패킷 보내지 않고 클라이언트에서만 Data를 삭제할 경우
/// 게임내에서 캐릭터 선택창으로 이동시 
//*-----------------------------------------------------------------------------------------------------/
void CQuickBAR::Clear()
{
	for( int i = 0; i < HOT_ICONS_PER_PAGE; ++i )
		m_QuickSlot[ i ].DetachIcon();
	m_nCurrentPage = 0;
}


#endif