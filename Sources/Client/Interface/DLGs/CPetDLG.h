#ifndef _CPETDLG_
#define _CPETDLG_

#include "tdialog.h"
#include "subclass/CSlot.h"

class CDragItem;
class CIconItem;

class CPetDLG : public CTDialog
{
public:
	enum
	{
		PET_SLOT_MAIN = 0,

		PET_SLOT_ACCESSORY_1,
		PET_SLOT_ACCESSORY_2,
		PET_SLOT_ACCESSORY_3,

		PET_SLOT_COUNT
	};

public:
	CPetDLG(int iType);
	virtual ~CPetDLG();

	virtual void Draw();
	virtual void Update(POINT ptMouse);
	virtual void MoveWindow(POINT pt);

	virtual unsigned Process(
		unsigned uiMsg,
		WPARAM wParam,
		LPARAM lParam
	);

	virtual void Show();

	int GetPetSlotFromPoint(POINT pt);
	bool SetItem(
		int iPetSlot,
		CIconItem* pItemIcon
	);

	bool MoveItemToInventory(
		CIconItem* pItemIcon,
		CSlot* pTargetSlot
	);

	void ClearSlot(int iPetSlot);

private:
	bool ProcessSlots(
		unsigned uiMsg,
		WPARAM wParam,
		LPARAM lParam
	);

private:
	enum
	{
		IID_BTN_CLOSE = 10
	};

private:
	CSlot m_PetSlots[PET_SLOT_COUNT];

	CDragItem* m_pPetDragItem;

	int m_iSelectedInventoryIndex[PET_SLOT_COUNT];
};

#endif