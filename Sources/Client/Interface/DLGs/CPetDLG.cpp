#include "stdafx.h"
#include "CPetDLG.h"

#include "../it_mgr.h"
#include "../CDragItem.h"
#include "../Command/DragCommand.h"
#include "../Icon/CIconItem.h"
#include "../../Common/IO_STB.h"

#include "../../GameCommon/Item.h"

const POINT c_ptPetSlotOffsets[] =
{
	{ 98, 266 },	// Groot pet-slot

	{ 44, 312 },	// Accessory 1
	{ 98, 312 },	// Accessory 2
	{ 152, 312 }	// Accessory 3
};

CPetDLG::CPetDLG(int iType)
{
	SetDialogType(iType);

	m_pPetDragItem = new CDragItem;

	CTCommand* pCmd =
		new CTCmdDragItemFromPetDlg;

	m_pPetDragItem->AddTarget(
		DLG_TYPE_ITEM,
		pCmd
	);

	m_pPetDragItem->AddTarget(
		CDragItem::TARGET_ALL,
		NULL
	);

	for (int i = 0; i < PET_SLOT_COUNT; ++i)
	{
		m_iSelectedInventoryIndex[i] = 0;

		m_PetSlots[i].SetParent(iType);
		m_PetSlots[i].SetOffset(c_ptPetSlotOffsets[i]);

		m_PetSlots[i].SetDragAvailable();
		m_PetSlots[i].SetDragItem(m_pPetDragItem);
	}
}

CPetDLG::~CPetDLG()
{
	SAFE_DELETE(m_pPetDragItem);
}

unsigned CPetDLG::Process(
	unsigned uiMsg,
	WPARAM wParam,
	LPARAM lParam
)
{
	if (!IsVision())
		return 0;

	// Eerst de handmatig aangemaakte petslots verwerken.
	if (ProcessSlots(uiMsg, wParam, lParam))
		return uiMsg;

	unsigned iProcID =
		CTDialog::Process(
			uiMsg,
			wParam,
			lParam
		);

	if (!iProcID)
		return 0;

	switch (uiMsg)
	{
	case WM_LBUTTONUP:
	{
		switch (iProcID)
		{
		case IID_BTN_CLOSE:
			Hide();
			break;

		default:
			break;
		}

		break;
	}

	default:
		break;
	}

	return uiMsg;
}

void CPetDLG::Show()
{
	CTDialog::Show();
}

void CPetDLG::Draw()
{
	if (!IsVision())
		return;

	CTDialog::Draw();

	for (int i = 0; i < PET_SLOT_COUNT; ++i)
		m_PetSlots[i].Draw();
}

void CPetDLG::MoveWindow(POINT pt)
{
	CTDialog::MoveWindow(pt);

	for (int i = 0; i < PET_SLOT_COUNT; ++i)
		m_PetSlots[i].MoveWindow(m_sPosition);
}

bool CPetDLG::ProcessSlots(
	unsigned uiMsg,
	WPARAM wParam,
	LPARAM lParam
)
{
	for (int i = 0; i < PET_SLOT_COUNT; ++i)
	{
		if (m_PetSlots[i].Process(uiMsg, wParam, lParam))
			return true;
	}

	return false;
}

int CPetDLG::GetPetSlotFromPoint(POINT pt)
{
	for (int i = 0; i < PET_SLOT_COUNT; ++i)
	{
		if (m_PetSlots[i].IsInside(pt.x, pt.y))
			return i;
	}

	return -1;
}

bool CPetDLG::SetItem(
	int iPetSlot,
	CIconItem* pItemIcon
)
{
	if (iPetSlot < 0 || iPetSlot >= PET_SLOT_COUNT)
		return false;

	if (pItemIcon == NULL)
		return false;

	CSlot* pSourceSlot = pItemIcon->GetSlot();

	if (pSourceSlot == NULL)
		return false;

	CItem* pItem = pItemIcon->GetCItem();

	if (pItem == NULL)
		return false;

	tagITEM& Item = pItemIcon->GetItem();

	if (Item.GetTYPE() != ITEM_TYPE_JEWEL)
	{
		g_itMGR.AppendChatMsg(
			"Only pet items can be placed in the pet slot.",
			IT_MGR::CHAT_TYPE_SYSTEM
		);

		return false;
	}

	const int iJewelID = Item.GetItemNO();

	if (iJewelID <= 0 ||
		iJewelID >= g_TblJEWELITEM.m_nDataCnt)
	{
		g_itMGR.AppendChatMsg(
			"Invalid jewel item.",
			IT_MGR::CHAT_TYPE_SYSTEM
		);

		return false;
	}

	if (g_TblJEWELITEM.m_nColCnt <= 34)
	{
		g_itMGR.AppendChatMsg(
			"LIST_JEWEL.STB does not contain the PetID column.",
			IT_MGR::CHAT_TYPE_SYSTEM
		);

		return false;
	}

	//const int iPetID = JEWEL_PET_ID(iJewelID);
	//
	//if (iPetID <= 0)
	//{
	//	g_itMGR.AppendChatMsg(
	//		"This jewel is not a pet item.",
	//		IT_MGR::CHAT_TYPE_SYSTEM
	//	);
	//
	//	return false;
	//}

	//g_itMGR.AppendChatMsg(
	//	CStr::Printf(
	//		"Pet item detected! JewelID: %d, PetID: %d",
	//		iJewelID,
	//		iPetID
	//	),
	//	IT_MGR::CHAT_TYPE_SYSTEM
	//);

	// Als er al iets in dit petslot zit, voorlopig niet vervangen.
	if (m_PetSlots[iPetSlot].GetIcon() != NULL)
		return false;

	int iInventoryIndex = pItemIcon->GetIndex();

	if (iInventoryIndex < INVENTORY_ITEM_INDEX_0 ||
		iInventoryIndex > INVENTORY_ITEM_INDEX_LAST)
	{
		return false;
	}

	m_iSelectedInventoryIndex[iPetSlot] = iInventoryIndex;

	// Eerst uit de inventory halen.
	pSourceSlot->DetachIcon();

	// Daarna hetzelfde item visueel in het petslot plaatsen.
	m_PetSlots[iPetSlot].AttachIcon(
		pItem->CreateItemIcon()
	);

	return true;
}

void CPetDLG::ClearSlot(int iPetSlot)
{
	if (iPetSlot < 0 || iPetSlot >= PET_SLOT_COUNT)
		return;

	m_PetSlots[iPetSlot].DetachIcon();
	m_iSelectedInventoryIndex[iPetSlot] = 0;
}

void CPetDLG::Update(POINT ptMouse)
{
	if (!IsVision())
		return;

	CTDialog::Update(ptMouse);

	for (int i = 0; i < PET_SLOT_COUNT; ++i)
		m_PetSlots[i].Update(ptMouse);
}

bool CPetDLG::MoveItemToInventory(
	CIconItem* pItemIcon,
	CSlot* pTargetSlot
)
{
	if (pItemIcon == NULL)
		return false;

	if (pTargetSlot == NULL)
		return false;

	// Voorlopig alleen naar een leeg inventoryslot.
	if (pTargetSlot->GetIcon() != NULL)
		return false;

	CSlot* pSourceSlot =
		pItemIcon->GetSlot();

	if (pSourceSlot == NULL)
		return false;

	CItem* pItem =
		pItemIcon->GetCItem();

	if (pItem == NULL)
		return false;

	int iPetSlot = -1;

	for (int i = 0; i < PET_SLOT_COUNT; ++i)
	{
		if (&m_PetSlots[i] == pSourceSlot)
		{
			iPetSlot = i;
			break;
		}
	}

	if (iPetSlot < 0)
		return false;

	// Eerst het icoon uit het petslot verwijderen.
	pSourceSlot->DetachIcon();

	// Daarna opnieuw tonen in het gekozen inventoryslot.
	pTargetSlot->AttachIcon(
		pItem->CreateItemIcon()
	);

	m_iSelectedInventoryIndex[iPetSlot] = 0;

	return true;
}