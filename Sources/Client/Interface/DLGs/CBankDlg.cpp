#include "stdafx.h"
#include ".\cbankdlg.h"
#include "CBankWindowDlg.h"
#include "../RmlUi/LunaRmlStorage.h"
#include "../../CApplication.h"
#include "TCommand.h"
#include "../../Network/CNetwork.h"

#include "../../Object.h"
#include "../../System/CGame.h"
#include "../../GameCommon/Item.h"
#include "../../Misc/GameUtil.h"

#include "../IO_ImageRes.h"
#include "../it_mgr.h"
#include "../icon/ciconitem.h"


#include "../CDragItem.h"
#include "../command/ctcmdnumberinput.h"
#include "../command/uicommand.h"

#include "../Country.h"

#include "TRadioBox.h"
#include "TRadioButton.h"
#include "TButton.h"
#include <CDragNDropMgr.h>



CBankDlg::CBankDlg(int iType)
{
	SetDialogType(iType);

	m_dwPageHoverStartTime = 0;
	m_iPageHoverButton = BANK_HOVER_NONE;
	m_bPageHoverTriggered = false;

	POINT ptOffset;

	m_pDragItem = new CDragItem;

	CTCmdNumberInput* pNumberCmd =
		new CTCmdMoveItemBank2Inv;

	CTCmdOpenNumberInputDlg* pOpenCmd =
		new CTCmdOpenNumberInputDlg;

	pOpenCmd->SetCommand(pNumberCmd);

	m_pDragItem->AddTarget(
		DLG_TYPE_ITEM,
		pOpenCmd
	);

	CTCmdMoveItemBank2Bank* pBank2BankCmd =
		new CTCmdMoveItemBank2Bank;

	m_pDragItem->AddTarget(
		DLG_TYPE_BANK,
		pBank2BankCmd
	);


	// -------------------------------------------------
	// Account Storage
	// 8 pages x 40 slots
	// -------------------------------------------------
	for (int iPage = 0;
		iPage < g_iAccountPageCount;
		++iPage)
	{
		for (int iSlot = 0;
			iSlot < g_iSlotCountPerPage;
			++iSlot)
		{
			ptOffset.x =
				10 +
				(iSlot % 8) *
				(m_AccountSlots[iPage][iSlot].GetWidth() + 1);

			ptOffset.y =
				50 +
				(iSlot / 8) *
				m_AccountSlots[iPage][iSlot].GetHeight();

			m_AccountSlots[iPage][iSlot]
				.SetOffset(ptOffset);

			m_AccountSlots[iPage][iSlot]
				.SetParent(iType);

			m_AccountSlots[iPage][iSlot]
				.SetDragAvailable();

			m_AccountSlots[iPage][iSlot]
				.SetDragItem(m_pDragItem);
		}
	}


	// -------------------------------------------------
	// Premium Storage
	// 1 page x 40 slots
	// -------------------------------------------------
	for (int iSlot = 0;
		iSlot < g_iSlotCountPerPage;
		++iSlot)
	{
		ptOffset.x =
			10 +
			(iSlot % 8) *
			(m_PremiumSlots[iSlot].GetWidth() + 1);

		ptOffset.y =
			50 +
			(iSlot / 8) *
			m_PremiumSlots[iSlot].GetHeight();

		m_PremiumSlots[iSlot]
			.SetOffset(ptOffset);

		m_PremiumSlots[iSlot]
			.SetParent(iType);

		m_PremiumSlots[iSlot]
			.SetDragAvailable();

		m_PremiumSlots[iSlot]
			.SetDragItem(m_pDragItem);
	}


	m_iCurrentStorageType =
		BANK_STORAGE_ACCOUNT;

	m_iCurrAccountPage = 0;

	m_iDropBankIndex = -1;
}

CBankDlg::~CBankDlg(void)
{
	SAFE_DELETE(m_pDragItem);
}
bool CBankDlg::Create(const char* szIDD)
{
	CTDialog::Create(szIDD);

	SetTabButtonText(
		IID_BTN_ACCOUNT,
		"Account"
	);

	SetTabButtonText(
		IID_BTN_PREMIUM,
		"Donate"
	);

	CTButton* pBtn = NULL;
	CWinCtrl* pCtrl = Find(IID_BTN_SAVE);

	if (pCtrl &&
		pCtrl->GetControlType() == CTRL_BUTTON)
	{
		pBtn = (CTButton*)pCtrl;
		pBtn->SetText(STR_SAVE);
	}

	pCtrl = Find(IID_BTN_WITHDRAW);

	if (pCtrl &&
		pCtrl->GetControlType() == CTRL_BUTTON)
	{
		pBtn = (CTButton*)pCtrl;
		pBtn->SetText(STR_WITHDRAW);
	}

	// Page navigation button text
	pCtrl = Find(IID_BTN_PAGE_LEFT);
	if (pCtrl && pCtrl->GetControlType() == CTRL_BUTTON)
		((CTButton*)pCtrl)->SetText("<");

	pCtrl = Find(IID_BTN_PAGE_MINUS);
	if (pCtrl && pCtrl->GetControlType() == CTRL_BUTTON)
		((CTButton*)pCtrl)->SetText("-");

	pCtrl = Find(IID_BTN_PAGE_PLUS);
	if (pCtrl && pCtrl->GetControlType() == CTRL_BUTTON)
		((CTButton*)pCtrl)->SetText("+");

	pCtrl = Find(IID_BTN_PAGE_RIGHT);
	if (pCtrl && pCtrl->GetControlType() == CTRL_BUTTON)
		((CTButton*)pCtrl)->SetText(">");

	return true;
}
void CBankDlg::Show()
{
    ResetRmlClicks();
    m_dwPageHoverStartTime=0;
    m_iPageHoverButton=BANK_HOVER_NONE;
    m_bPageHoverTriggered=false;
	CTDialog::Show();



	m_iCurrentStorageType =
		BANK_STORAGE_ACCOUNT;

	m_iCurrAccountPage = 0;

	m_iDropBankIndex = -1;

	CWinCtrl* pCtrl = Find(IID_RADIOBOX);
	if (pCtrl && pCtrl->GetControlType() == CTRL_RADIOBOX)
	{
		CTRadioBox* pRadioBox = (CTRadioBox*)pCtrl;
		pRadioBox->SetPressedButton(
			IID_BTN_ACCOUNT
		);
	}

	/*
		if(CCountry::GetSingleton().IsJapan())
		{
			if( !(CGame::GetInstance().GetPayType() & PLAY_FLAG_EXTRA_STOCK) )
			{
				g_itMGR.OpenMsgBox( STR_JP_BILL_CANT_USE_BANK_EXTRASPACE );

				CWinCtrl* pCtrl = Find( IID_BTN_TAB4 );
				if( pCtrl )
				{
					pCtrl->SetEnable(true);
				}
				return;
			}
		}
	*/

}
void CBankDlg::Hide()
{
    RestoreRml();
    ResetRmlClicks();
    m_iDropBankIndex=-1;
    m_dwPageHoverStartTime=0;
    m_iPageHoverButton=BANK_HOVER_NONE;
    m_bPageHoverTriggered=false;
    CTDialog::Hide();
}

void CBankDlg::MoveWindow(POINT pt)
{
	CTDialog::MoveWindow(pt);
	for (int iPage = 0;
		iPage < g_iAccountPageCount;
		++iPage)
	{
		for (int iSlot = 0;
			iSlot < g_iSlotCountPerPage;
			++iSlot)
		{
			m_AccountSlots[iPage][iSlot]
				.MoveWindow(m_sPosition);
		}
	}

	for (int iSlot = 0;
		iSlot < g_iSlotCountPerPage;
		++iSlot)
	{
		m_PremiumSlots[iSlot]
			.MoveWindow(m_sPosition);
	}

}
void CBankDlg::Draw()
{
	if (!IsVision()) return;
    const bool rml=DrawRml();
    if(!rml) CTDialog::Draw();

	if (m_iCurrentStorageType ==
		BANK_STORAGE_PREMIUM)
	{
		for (int iSlot = 0;
			iSlot < g_iSlotCountPerPage;
			++iSlot)
		{
			m_PremiumSlots[iSlot].Draw();
		}
	}
	else
	{
		for (int iSlot = 0;
			iSlot < g_iSlotCountPerPage;
			++iSlot)
		{
			m_AccountSlots
				[m_iCurrAccountPage]
				[iSlot]
				.Draw();
		}
	}


    if(rml) return;

	D3DXMATRIX mat;
	D3DXMatrixTranslation(&mat, (float)m_sPosition.x, (float)m_sPosition.y, 0.0f);
	::setTransformSprite(mat);

	::drawFontf(g_GameDATA.m_hFONT[FONT_NORMAL_BOLD], true, 35, 5, g_dwBLACK, F_STR_BANK_TITLE, g_GameDATA.m_Account.Get());

	if (m_iCurrentStorageType ==
		BANK_STORAGE_ACCOUNT)
	{
		char szPageText[32];

		sprintf(
			szPageText,
			"Page %d / %d",
			m_iCurrAccountPage + 1,
			g_iAccountPageCount
		);

		::drawFont(
			g_GameDATA.m_hFONT[FONT_OUTLINE_11_BOLD],
			true,
			240,
			6,
			g_dwWHITE,
			szPageText
		);
	}
	else
	{
		::drawFont(
			g_GameDATA.m_hFONT[FONT_OUTLINE_11_BOLD],
			true,
			250,
			6,
			g_dwWHITE,
			"Premium"
		);
	}


	const int money_buffer_size = 64;
	char money_buffer[money_buffer_size];
	CGameUtil::ConvertMoney2String(CBank::GetInstance().GetMoney(), money_buffer, money_buffer_size);

	::drawFont(g_GameDATA.m_hFONT[FONT_NORMAL], true, 40, 270, g_dwWHITE, money_buffer);
}

/**
* 은행원( 은행을 열수 있는 NPC )와 일정거리 이상이 되엇을경우 창을 닫는다.
*/
void CBankDlg::Update(POINT ptMouse)
{
	if (!IsVision())
		return;

    if(m_rmlActive&&(!LunaRmlDx9::IsReady()||!LunaRmlStorage::Fits(false,::getScreenWidth(),::getScreenHeight())))
        RestoreRml();
    if(m_rmlActive) UpdateRml(ptMouse);
    else CTDialog::Update(ptMouse);
    if(!IsVision()) return;

	// -------------------------------------------------
	// Which exact bank slot is currently under mouse?
	// -------------------------------------------------
	m_iDropBankIndex = -1;

	if (m_iCurrentStorageType ==
		BANK_STORAGE_PREMIUM)
	{
		for (int iSlot = 0;
			iSlot < g_iSlotCountPerPage;
			++iSlot)
		{
			m_PremiumSlots[iSlot]
				.Update(ptMouse);

			if (m_PremiumSlots[iSlot].IsInside(
				ptMouse.x,
				ptMouse.y))
			{
				m_iDropBankIndex =
					g_iPremiumStartIndex +
					iSlot;
			}
		}
	}
	else
	{
		for (int iSlot = 0;
			iSlot < g_iSlotCountPerPage;
			++iSlot)
		{
			m_AccountSlots
				[m_iCurrAccountPage]
				[iSlot]
				.Update(ptMouse);

			if (m_AccountSlots
				[m_iCurrAccountPage]
				[iSlot]
				.IsInside(
					ptMouse.x,
					ptMouse.y))
			{
				m_iDropBankIndex =
					(m_iCurrAccountPage *
						g_iSlotCountPerPage) +
					iSlot;
			}
		}
	}

	// -------------------------------------------------
	// Drag hover page switching
	//
	// While an item is being dragged, hovering the mouse
	// over - or + for 1 second changes one Account page.
	// Keeping the mouse on the same button will NOT keep
	// changing pages. Move off the button and hover again
	// to trigger another page change.
	// -------------------------------------------------
	const bool bDragging =
		CDragNDropMgr::GetInstance().IsDraging();
    if(m_rmlActive&&!m_rmlMouseOver) m_iDropBankIndex=-1;

	if (!bDragging ||
		IsPremiumStorage())
	{
		m_dwPageHoverStartTime = 0;
		m_iPageHoverButton = BANK_HOVER_NONE;
		m_bPageHoverTriggered = false;
	}
	else
	{
        int iHoverButton=BANK_HOVER_NONE;
        if(m_rmlActive)
        {
            // The very same hitboxes used for the rendered arrows.
            if(m_rmlMouseOver&&m_rmlHover==LunaRmlStorage::Prev&&m_iCurrAccountPage>0)
                iHoverButton=BANK_HOVER_MINUS;
            else if(m_rmlMouseOver&&m_rmlHover==LunaRmlStorage::Next&&m_iCurrAccountPage<g_iAccountPageCount-1)
                iHoverButton=BANK_HOVER_PLUS;
        }
        else
        {
            CWinCtrl* pMinus=Find(IID_BTN_PAGE_MINUS);
            CWinCtrl* pPlus=Find(IID_BTN_PAGE_PLUS);
            if(pMinus&&pMinus->IsInside(ptMouse.x,ptMouse.y)) iHoverButton=BANK_HOVER_MINUS;
            else if(pPlus&&pPlus->IsInside(ptMouse.x,ptMouse.y)) iHoverButton=BANK_HOVER_PLUS;
        }

		// Mouse is no longer hovering a page button.
		if (iHoverButton ==
			BANK_HOVER_NONE)
		{
			m_dwPageHoverStartTime = 0;
			m_iPageHoverButton = BANK_HOVER_NONE;
			m_bPageHoverTriggered = false;
		}

		// Mouse just entered - or +, or moved from one
		// page button directly to the other.
		else if (m_iPageHoverButton !=
			iHoverButton)
		{
			m_iPageHoverButton =
				iHoverButton;

			m_dwPageHoverStartTime =
				::GetTickCount();

			m_bPageHoverTriggered =
				false;
		}

		// Mouse is still hovering the same button.
		else if (!m_bPageHoverTriggered)
		{
			const DWORD dwElapsed =
				::GetTickCount() -
				m_dwPageHoverStartTime;

			if (dwElapsed >= 1000)
			{
				if (iHoverButton ==
					BANK_HOVER_MINUS)
				{
					PrevAccountPage();
				}
				else if (iHoverButton ==
					BANK_HOVER_PLUS)
				{
					NextAccountPage();
				}

				// One page change per hover.
				m_bPageHoverTriggered =
					true;
			}
		}
	}

	// -------------------------------------------------
	// Original NPC-distance handling must still run even
	// when no item is being dragged.
	// -------------------------------------------------
	CObjCHAR* pObjChar =
		g_pObjMGR->Get_CharOBJ(
			CBank::GetInstance().GetNpcClientIndex(),
			false
		);

	if (pObjChar == NULL || !g_pAVATAR)
		Hide();
	else if (g_pAVATAR->Get_DISTANCE(
		pObjChar) >= 1000)
		Hide();
}

unsigned int CBankDlg::Process(UINT uiMsg, WPARAM wParam, LPARAM lParam)
{
	if (!IsVision()) return 0;

	if (uiMsg == WM_KEYDOWN &&
		m_iCurrentStorageType ==
		BANK_STORAGE_ACCOUNT)
	{
		switch (wParam)
		{
		case VK_LEFT:
			PrevAccountPage();
			return uiMsg;

		case VK_RIGHT:
			NextAccountPage();
			return uiMsg;

		default:
			break;
		}
	}

    if(m_rmlActive)
    {
        if(LunaRmlDx9::IsReady()&&LunaRmlStorage::Fits(false,::getScreenWidth(),::getScreenHeight()))
            return ProcessRml(uiMsg,wParam,lParam);
        RestoreRml();
    }


	unsigned iProcID = 0;
	if (iProcID = CTDialog::Process(uiMsg, wParam, lParam))
	{
		if (m_iCurrentStorageType ==
			BANK_STORAGE_PREMIUM)
		{
			for (int iSlot = 0;
				iSlot < g_iSlotCountPerPage;
				++iSlot)
			{
				if (m_PremiumSlots[iSlot].Process(
					uiMsg,
					wParam,
					lParam))
				{
					return uiMsg;
				}
			}
		}
		else
		{
			for (int iSlot = 0;
				iSlot < g_iSlotCountPerPage;
				++iSlot)
			{
				if (m_AccountSlots
					[m_iCurrAccountPage]
					[iSlot]
					.Process(
						uiMsg,
						wParam,
						lParam))
				{
					return uiMsg;
				}
			}
		}
		switch (uiMsg)
		{
		case WM_LBUTTONUP:
			OnLButtonUp(iProcID, wParam, lParam);
			break;
		case WM_LBUTTONDOWN:
			OnLButtonDown(iProcID, wParam, lParam);
			break;
		default:
			break;
		}
		return uiMsg;
	}
	return 0;
}

void CBankDlg::OnLButtonDown(
	unsigned iProcID,
	WPARAM wParam,
	LPARAM lParam)
{
	switch (iProcID)
	{
	case IID_BTN_ACCOUNT:
		m_iCurrentStorageType =
			BANK_STORAGE_ACCOUNT;
		break;

	case IID_BTN_PREMIUM:
		m_iCurrentStorageType =
			BANK_STORAGE_PREMIUM;
		break;

	default:
		break;
	}
}

void CBankDlg::OnLButtonUp(
	unsigned iProcID,
	WPARAM wParam,
	LPARAM lParam)
{
	switch (iProcID)
	{
	case IID_BTN_PAGE_LEFT:
		SetAccountPage(0);
		break;

	case IID_BTN_PAGE_MINUS:
		PrevAccountPage();
		break;

	case IID_BTN_PAGE_PLUS:
		NextAccountPage();
		break;

	case IID_BTN_PAGE_RIGHT:
		SetAccountPage(
			g_iAccountPageCount - 1
		);
		break;

	case IID_BTN_SAVE:
		g_itMGR.PostMsg2Dlg(
			DLG_TYPE_BANKWINDOW,
			CBankWindowDlg::MSG_SETYPE,
			CBankWindowDlg::TYPE_SAVE,
			0
		);

		g_itMGR.OpenDialog(
			DLG_TYPE_BANKWINDOW
		);
		break;

	case IID_BTN_WITHDRAW:
		g_itMGR.PostMsg2Dlg(
			DLG_TYPE_BANKWINDOW,
			CBankWindowDlg::MSG_SETYPE,
			CBankWindowDlg::TYPE_WITHDRAW,
			0
		);

		g_itMGR.OpenDialog(
			DLG_TYPE_BANKWINDOW
		);
		break;

	case IID_BTN_CLOSE:
		Hide();
		break;

	default:
		break;
	}
}

void CBankDlg::SetTabButtonText(int iID, char* szText)
{
	CWinCtrl* pCtrl = Find(iID);
	if (pCtrl && pCtrl->GetControlType() == CTRL_RADIOBUTTON)
	{
		CTRadioButton* pBtn = (CTRadioButton*)pCtrl;
		pBtn->SetText(szText);
	}
}

void CBankDlg::Update(
	CObservable* pObservable,
	CTObject* pObj)
{
	assert(pObservable);

	if (pObj == NULL)
	{
		assert(
			pObj &&
			"pObj is NULL @CBankDlg::update"
		);

		return;
	}


	CItem* pItem =
		(CItem*)pObj;

	tagITEM& Item =
		pItem->GetItem();

	CIcon* pIcon = NULL;

	const int iBankIndex =
		pItem->GetIndex();


	// -------------------------------------------------
	// ACCOUNT STORAGE
	// Absolute indices 0 - 319
	// -------------------------------------------------
	if (iBankIndex >= 0 &&
		iBankIndex < g_iAccountSlotCount)
	{
		const int iPage =
			iBankIndex /
			g_iSlotCountPerPage;

		const int iSlot =
			iBankIndex %
			g_iSlotCountPerPage;


		if (Item.IsEmpty())
		{
			if (m_AccountSlots[iPage][iSlot]
				.GetIcon() == NULL)
			{
				assert(
					0 &&
					"Empty Account Bank slot is being cleared again"
				);
			}
			else
			{
				m_AccountSlots[iPage][iSlot]
					.DetachIcon();
			}
		}
		else
		{
			if (m_AccountSlots[iPage][iSlot]
				.GetIcon())
			{
				assert(
					0 &&
					"Trying to place item into occupied Account Bank slot"
				);
			}
			else
			{
				pIcon =
					pItem->CreateItemIcon();

				m_AccountSlots[iPage][iSlot]
					.AttachIcon(pIcon);
			}
		}

		return;
	}


	// -------------------------------------------------
	// PREMIUM STORAGE
	// Absolute indices 320 - 359
	// -------------------------------------------------
	if (iBankIndex >= g_iPremiumStartIndex &&
		iBankIndex < g_iTotalBankSlotCount)
	{
		const int iSlot =
			iBankIndex -
			g_iPremiumStartIndex;


		if (Item.IsEmpty())
		{
			if (m_PremiumSlots[iSlot]
				.GetIcon() == NULL)
			{
				assert(
					0 &&
					"Empty Premium Bank slot is being cleared again"
				);
			}
			else
			{
				m_PremiumSlots[iSlot]
					.DetachIcon();
			}
		}
		else
		{
			if (m_PremiumSlots[iSlot]
				.GetIcon())
			{
				assert(
					0 &&
					"Trying to place item into occupied Premium Bank slot"
				);
			}
			else
			{
				pIcon =
					pItem->CreateItemIcon();

				m_PremiumSlots[iSlot]
					.AttachIcon(pIcon);
			}
		}

		return;
	}


	assert(
		0 &&
		"Invalid absolute bank index @CBankDlg::Update"
	);
}
int CBankDlg::GetCurrentTab()
{
	// Temporary compatibility for old bank command code.
	//
	// Old code only really cares whether this returns 3
	// to detect Premium Storage.
	if (m_iCurrentStorageType ==
		BANK_STORAGE_PREMIUM)
	{
		return 3;
	}

	return 0;
}

bool CBankDlg::IsPremiumStorage() const
{
	return
		m_iCurrentStorageType ==
		BANK_STORAGE_PREMIUM;
}

int CBankDlg::GetCurrentAccountPage() const
{
	return m_iCurrAccountPage;
}

void CBankDlg::SetAccountPage(int iPage)
{
	if (iPage < 0)
		iPage = 0;

	if (iPage >= g_iAccountPageCount)
		iPage = g_iAccountPageCount - 1;

    if(m_iCurrAccountPage!=iPage||IsPremiumStorage())
    {
        m_iDropBankIndex=-1;
        if(m_rmlActive) ResetRmlClicks();
    }
	m_iCurrentStorageType =
		BANK_STORAGE_ACCOUNT;

	m_iCurrAccountPage =
		iPage;
}

void CBankDlg::NextAccountPage()
{
	if (m_iCurrentStorageType !=
		BANK_STORAGE_ACCOUNT)
	{
		return;
	}

	if (m_iCurrAccountPage <
		g_iAccountPageCount - 1)
	{
		SetAccountPage(m_iCurrAccountPage+1);
	}
}

void CBankDlg::PrevAccountPage()
{
	if (m_iCurrentStorageType !=
		BANK_STORAGE_ACCOUNT)
	{
		return;
	}

	if (m_iCurrAccountPage > 0)
	{
		SetAccountPage(m_iCurrAccountPage-1);
	}
}

bool CBankDlg::IsFullFirstTab()
{
	for (int i = 0;
		i < g_iSlotCountPerPage;
		++i)
	{
		if (NULL ==
			m_AccountSlots[0][i].GetIcon())
		{
			return false;
		}
	}

	return true;
}

int CBankDlg::GetDropBankIndex() const
{
	return m_iDropBankIndex;
}

// Phase 30 - Storage. The native CBank, item observer and command ownership
// are authoritative. Only the shell and its hitboxes are new.
CSlot& CBankDlg::VisibleSlot(int slot)
{
    return IsPremiumStorage()?m_PremiumSlots[slot]:m_AccountSlots[m_iCurrAccountPage][slot];
}

int CBankDlg::RmlDropIndex(POINT mouse)
{
    for(int i=0;i<g_iSlotCountPerPage;++i)
        if(VisibleSlot(i).IsInside(mouse.x,mouse.y))
            return LunaRmlStorage::Index(IsPremiumStorage(),m_iCurrAccountPage,i);
    return -1;
}

void CBankDlg::ResetRmlClicks()
{
    for(auto& page:m_AccountSlots)
        for(auto& slot:page) slot.ResetClicked();
    for(auto& slot:m_PremiumSlots) slot.ResetClicked();
}

void CBankDlg::ApplyRml()
{
    using namespace LunaRmlStorage;
    if(m_rmlActive) return;
    ResetRmlClicks();
    m_rmlOldWidth=GetWidth();m_rmlOldHeight=GetHeight();
    m_rmlPressed=m_rmlHover=None;m_rmlMouseOver=false;m_iDropBankIndex=-1;
    for(int i=0;i<Slots;++i)
    {
        const auto p=SlotPoint(i);
        for(int page=0;page<Pages;++page)
        {
            m_rmlOldAccount[page][i]=m_AccountSlots[page][i].GetOffset();
            m_AccountSlots[page][i].SetOffset(p.x,p.y);
        }
        m_rmlOldDonate[i]=m_PremiumSlots[i].GetOffset();
        m_PremiumSlots[i].SetOffset(p.x,p.y);
    }
    m_rmlActive=true;
    SetWidth(Width);SetHeight(Height);
    const POINT pos=GetPosition(),offset=GetOffset();
    // Move even when the origin is unchanged, so all native icons move too.
    POINT parent={Clamp(pos.x,0,::getScreenWidth()-Width)-offset.x,
        Clamp(pos.y,0,::getScreenHeight()-Height)-offset.y};
    MoveWindow(parent);
}

void CBankDlg::RestoreRml()
{
    if(!m_rmlActive) return;
    ResetRmlClicks();
    m_rmlActive=false;m_rmlMouseOver=false;
    m_rmlPressed=m_rmlHover=LunaRmlStorage::None;m_iDropBankIndex=-1;
    m_dwPageHoverStartTime=0;m_iPageHoverButton=BANK_HOVER_NONE;m_bPageHoverTriggered=false;
    SetWidth(m_rmlOldWidth);SetHeight(m_rmlOldHeight);
    for(int i=0;i<g_iSlotCountPerPage;++i)
    {
        for(int page=0;page<g_iAccountPageCount;++page)
            m_AccountSlots[page][i].SetOffset(m_rmlOldAccount[page][i]);
        m_PremiumSlots[i].SetOffset(m_rmlOldDonate[i]);
    }
    const POINT pos=GetPosition(),offset=GetOffset();
    POINT parent={LunaRmlStorage::Clamp(pos.x,0,::getScreenWidth()-GetWidth())-offset.x,
        LunaRmlStorage::Clamp(pos.y,0,::getScreenHeight()-GetHeight())-offset.y};
    MoveWindow(parent);
}

void CBankDlg::MoveRml(int x,int y)
{
    using namespace LunaRmlStorage;
    x=Clamp(x,0,::getScreenWidth()-Width);y=Clamp(y,0,::getScreenHeight()-Height);
    const POINT pos=GetPosition(),offset=GetOffset();
    if(pos.x==x&&pos.y==y) return;
    POINT parent={x-offset.x,y-offset.y};
    MoveWindow(parent);
}

bool CBankDlg::DrawRml()
{
    using namespace LunaRmlStorage;
    static_assert(g_iAccountPageCount==Pages,"Update storage page mapping");
    static_assert(g_iSlotCountPerPage==Slots,"Update storage slot mapping");
    static_assert(g_iPremiumStartIndex==Pages*Slots,"Update Donate slot mapping");
    const int sw=::getScreenWidth(),sh=::getScreenHeight();
    View view;
    if(!g_pAVATAR||!Ensure(false,sw,sh,view))
    {
        RestoreRml();
        return false;
    }
    ApplyRml();
    POINT pos=GetPosition();
    MoveRml(pos.x,pos.y);pos=GetPosition();
    Position(view,pos.x,pos.y);
    Text(view.Get("owner"),Escape(g_GameDATA.m_Account.Get()));
    Button(view.Get("close"),CloseBox,Close,m_rmlHover,m_rmlPressed);

    int used=0;
    for(int i=0;i<Slots;++i)
    {
        auto& slot=VisibleSlot(i);
        const POINT p=slot.GetPosition();
        const bool filled=slot.GetIcon()!=nullptr;
        if(filled) ++used;
        Slot(view.Get(Id("slot_",i)),p.x-pos.x,p.y-pos.y,filled,
            m_rmlMouseOver&&slot.IsInside(m_rmlMouse.x,m_rmlMouse.y));
    }
    PagesStyle(view,IsPremiumStorage(),m_iCurrAccountPage,used,m_rmlHover,m_rmlPressed);

    // Keep the original one-second, one-page-per-hover drag navigation.
    bool progress=!IsPremiumStorage()&&m_rmlMouseOver&&
        m_iPageHoverButton!=BANK_HOVER_NONE&&!m_bPageHoverTriggered&&
        CDragNDropMgr::GetInstance().IsDraging();
    LunaRmlStorage::Show(view.Get("hover_fill"),progress);
    if(progress)
    {
        const Box box=m_iPageHoverButton==BANK_HOVER_MINUS?PrevBox:NextBox;
        const DWORD elapsed=::GetTickCount()-m_dwPageHoverStartTime;
        const int fraction=elapsed>=HoverDelay?HoverDelay:static_cast<int>(elapsed);
        Place(view.Get("hover_fill"),{box.x+2,box.y+box.h-4,(box.w-4)*fraction/HoverDelay,3});
    }

    char balance[64]={};
    CGameUtil::ConvertMoney2String(CBank::GetInstance().GetMoney(),balance,sizeof(balance));
    Text(view.Get("balance_value"),Escape(balance));
    Px(view.Get("balance_value"),"font-size",strlen(balance)>20?10:13);
    Button(view.Get("deposit"),DepositBox,Deposit,m_rmlHover,m_rmlPressed);
    Button(view.Get("withdraw"),WithdrawBox,Withdraw,m_rmlHover,m_rmlPressed);

    if(!::flushSprite()||!LunaRmlDx9::RenderContext(view.context,sw,sh))
    {
        RestoreRml();
        return false;
    }
    return true; // Draw() immediately paints the original item icons.
}

void CBankDlg::ProcessRmlSlots(UINT uiMsg,WPARAM wParam,LPARAM lParam)
{
    for(int i=0;i<g_iSlotCountPerPage;++i)
        if(VisibleSlot(i).Process(uiMsg,wParam,lParam)) return;
}

void CBankDlg::SelectRmlStorage(bool premium)
{
    if(premium==IsPremiumStorage()) return;
    ResetRmlClicks();m_iDropBankIndex=-1;
    m_dwPageHoverStartTime=0;m_iPageHoverButton=BANK_HOVER_NONE;m_bPageHoverTriggered=false;
    const unsigned id=premium?IID_BTN_PREMIUM:IID_BTN_ACCOUNT;
    OnLButtonDown(id,0,0);
    CWinCtrl* pCtrl=Find(IID_RADIOBOX);
    if(pCtrl&&pCtrl->GetControlType()==CTRL_RADIOBOX)
        static_cast<CTRadioBox*>(pCtrl)->SetPressedButton(id);
}

unsigned CBankDlg::ProcessRml(UINT uiMsg,WPARAM wParam,LPARAM lParam)
{
    using namespace LunaRmlStorage;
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
    const int action=inside?Action(mouse.x-pos.x,mouse.y-pos.y,IsPremiumStorage()):None;
    // CITStateNormal calls DragEnd after this Process() returns. Capture the
    // exact current slot here as well as in Update(), not the prior frame.
    m_iDropBankIndex=inside?RmlDropIndex(mouse):-1;
    if(uiMsg==WM_MOUSEMOVE&&m_rmlPressed==Drag)
    {
        if(wParam&MK_LBUTTON) MoveRml(mouse.x-m_rmlDragOffset.x,mouse.y-m_rmlDragOffset.y);
        else m_rmlPressed=None;
        m_iDropBankIndex=-1;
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
        if(inside&&pressed==action&&!CDragNDropMgr::GetInstance().IsDraging()&&
            Enabled(action,IsPremiumStorage(),m_iCurrAccountPage))
        {
            if(action==Close) Hide();
            else if(action==Account||action==Donate) SelectRmlStorage(action==Donate);
            else if(action==Prev) PrevAccountPage();
            else if(action==Next) NextAccountPage();
            else if(action>=PageFirst&&action<PageFirst+Pages) SetAccountPage(action-PageFirst);
            else if(action==Deposit) OnLButtonUp(IID_BTN_SAVE,wParam,lParam);
            else if(action==Withdraw) OnLButtonUp(IID_BTN_WITHDRAW,wParam,lParam);
        }
        return inside||pressed!=None?uiMsg:0;
    }
    if(inside&&action==None&&uiMsg!=WM_MOUSEWHEEL) ProcessRmlSlots(uiMsg,wParam,lParam);
    return inside?uiMsg:0;
}

void CBankDlg::UpdateRml(POINT mouse)
{
    using namespace LunaRmlStorage;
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
        m_rmlHover=Action(mouse.x-pos.x,mouse.y-pos.y,IsPremiumStorage());
    }

    // Same command queue as CTDialog::Update. Original slot handling and
    // banker distance checks follow in Update(POINT).
    if(CTCommand* command=GetTCommand())
    {
        if(command->Exec(this)) delete command;
        else if(command->IsWaitExecSucceed()) Push_Front_Cmd(command);
        else Push_Back_Cmd(command);
    }
}
