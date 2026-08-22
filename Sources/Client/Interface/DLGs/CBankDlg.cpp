#include "stdafx.h"
#include ".\cbankdlg.h"
#include "CBankWindowDlg.h"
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
	CTDialog::Draw();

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

	CTDialog::Update(ptMouse);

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
	// over - or + for 2 seconds changes one Account page.
	// Keeping the mouse on the same button will NOT keep
	// changing pages. Move off the button and hover again
	// to trigger another page change.
	// -------------------------------------------------
	const bool bDragging =
		CDragNDropMgr::GetInstance().IsDraging();

	if (!bDragging ||
		IsPremiumStorage())
	{
		m_dwPageHoverStartTime = 0;
		m_iPageHoverButton = BANK_HOVER_NONE;
		m_bPageHoverTriggered = false;
	}
	else
	{
		CWinCtrl* pMinus =
			Find(IID_BTN_PAGE_MINUS);

		CWinCtrl* pPlus =
			Find(IID_BTN_PAGE_PLUS);

		int iHoverButton =
			BANK_HOVER_NONE;

		if (pMinus &&
			pMinus->IsInside(
				ptMouse.x,
				ptMouse.y))
		{
			iHoverButton =
				BANK_HOVER_MINUS;
		}
		else if (pPlus &&
			pPlus->IsInside(
				ptMouse.x,
				ptMouse.y))
		{
			iHoverButton =
				BANK_HOVER_PLUS;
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

	if (pObjChar == NULL)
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
		++m_iCurrAccountPage;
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
		--m_iCurrAccountPage;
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