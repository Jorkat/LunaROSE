#include "stdafx.h"
#include "CSelectAvata.h"
#include "ExternalUILobby.h"

#include "../Command/ExUICommand.h"

#include "../../Network/CNetwork.h"

#include "../../Game.h"

#include "../../System/CGame.h"
#include "../../System/SystemProcScript.h"
#include "../../GameData/CGameDataCreateAvatar.h"

#include "../CJustModelAVT.h"
#include "../Country.h"

#include "TMsgBox.h"
#include "../RmlUi/LunaRmlCharacterSelect.h"
#include <TPane.h>


CSelectAvata::CSelectAvata()
	: m_pEUIManager(NULL),
	m_iCharacterPaneX(0),
	m_iCharacterPaneY(0),
	m_dwLastClickTime(0),
	m_uiLastClickID(0),
	m_bWaitServerReply(false)
{
	m_ptLastClick.x = 0;
	m_ptLastClick.y = 0;
}

CSelectAvata::~CSelectAvata()
{
}

void CSelectAvata::SetEUIObserver(CExternalUIManager* pObserver)
{
	m_pEUIManager = pObserver;
}

static bool IsManualDoubleClick(
	DWORD& dwLastClickTime,
	unsigned& uiLastClickID,
	POINT& ptLastClick,
	unsigned uiCurrentID,
	POINT ptCurrent
)
{
	const DWORD dwNow = GetTickCount();
	const DWORD dwDoubleClickTime = GetDoubleClickTime();

	const int iDeltaX =
		abs(ptCurrent.x - ptLastClick.x);

	const int iDeltaY =
		abs(ptCurrent.y - ptLastClick.y);

	const bool bDoubleClick =
		uiCurrentID == uiLastClickID &&
		dwNow - dwLastClickTime <= dwDoubleClickTime &&
		iDeltaX <= 6 &&
		iDeltaY <= 6;

	dwLastClickTime = dwNow;
	uiLastClickID = uiCurrentID;
	ptLastClick = ptCurrent;

	return bDoubleClick;
}

UINT CSelectAvata::Process(
	UINT uiMsg,
	WPARAM wParam,
	LPARAM lParam
)
{
    if (!IsVision() || m_bWaitServerReply)
        return 0;

    const bool rmlDrawing = LunaRmlCharacterSelect::IsDrawing();
    // Only the original 3D-view manual double-click handler should still
    // receive mouse-up when the new panel is visible; never click hidden XML
    // controls or dispatch the number keys twice.
    if (rmlDrawing && uiMsg != WM_LBUTTONUP)
        return 0;

    if (!rmlDrawing && uiMsg == WM_KEYDOWN)
    {
        if (wParam >= '1' && wParam <= '5')
        {
            CGameDataCreateAvatar::GetInstance().SelectAvatar(static_cast<int>(wParam - '1'));
            return uiMsg;
        }
        if (wParam >= VK_NUMPAD1 && wParam <= VK_NUMPAD5)
        {
            CGameDataCreateAvatar::GetInstance().SelectAvatar(static_cast<int>(wParam - VK_NUMPAD1));
            return uiMsg;
        }
        if (wParam == VK_RETURN)
        {
            if (!(lParam & (1L << 30)))
                SendSelectAvataReq();
            return uiMsg;
        }
    }

    unsigned iProcID = rmlDrawing ? 0 : CTDialog::Process(uiMsg, wParam, lParam);

	if (uiMsg == WM_LBUTTONUP)
	{
		POINT ptMouse =
		{
			(short)LOWORD(lParam),
			(short)HIWORD(lParam)
		};

		if (iProcID >= IID_BTN_CHARACTER_1 &&
			iProcID <= IID_BTN_CHARACTER_5)
		{
			const bool bDoubleClick =
				IsManualDoubleClick(
					m_dwLastClickTime,
					m_uiLastClickID,
					m_ptLastClick,
					iProcID,
					ptMouse
				);

			const int iSlotIndex =
				(int)iProcID -
				(int)IID_BTN_CHARACTER_1;

			if (iSlotIndex >= 0 &&
				iSlotIndex < (int)m_CharacterSlots.size())
			{
				CJustModelAVT* pAvatar =
					m_CharacterSlots[iSlotIndex];

				if (pAvatar)
				{
					CGameDataCreateAvatar::GetInstance().
						SelectAvatar(
							pAvatar->GetName().c_str()
						);

					if (bDoubleClick)
					{
						SendSelectAvataReq();

						m_dwLastClickTime = 0;
						m_uiLastClickID = 0;
					}
				}
			}

			return uiMsg;
		}

		const int iScreenWidth =
			g_pCApp->GetWIDTH();

		const int iScreenHeight =
			g_pCApp->GetHEIGHT();

		RECT rcAvatar;

		SetRect(
			&rcAvatar,
			iScreenWidth / 2 - 140,
			iScreenHeight / 2,
			iScreenWidth / 2 + 140,
			iScreenHeight - 80
		);

		if (PtInRect(&rcAvatar, ptMouse))
		{
			const unsigned UI_AVATAR_CLICK_AREA = 9999;

			const bool bDoubleClick =
				IsManualDoubleClick(
					m_dwLastClickTime,
					m_uiLastClickID,
					m_ptLastClick,
					UI_AVATAR_CLICK_AREA,
					ptMouse
				);

			if (bDoubleClick)
			{
				CJustModelAVT* pSelectedAvatar =
					CGameDataCreateAvatar::GetInstance().
					GetSelectedAvatar();

				if (pSelectedAvatar)
				{
					SendSelectAvataReq();

					m_dwLastClickTime = 0;
					m_uiLastClickID = 0;

					return uiMsg;
				}
			}

			return uiMsg;
		}

		if (iProcID)
		{
			OnLButtonUp(iProcID);
			return uiMsg;
		}
	}

	return 0;
}

///
/// Send select Avatar request.
/// 캐릭터가 선택되고 서버에 알리기 전에 Msg Queue를 모두 지워서
/// 두번 보내어지는것을 막는다. 2004/6/20
///
void CSelectAvata::SendSelectAvataReq()
{
	CGameDataCreateAvatar& refData =
		CGameDataCreateAvatar::GetInstance();

	CJustModelAVT* pSelectedAvt = refData.GetSelectedAvatar();

	if (pSelectedAvt)
	{
		if (pSelectedAvt->IsPlatinum()
			&& CCountry::GetSingleton().IsJapan()
			&& !(CGame::GetInstance().GetPayType() & PLAY_FLAG_EXTRA_CHAR))
		{
			g_EUILobby.ShowMsgBox(
				STR_JP_BILL_CANT_SELECT_CHARACTER,
				CTMsgBox::BT_OK,
				true,
				GetDialogType()
			);

			return;
		}
		else if (pSelectedAvt->IsPlatinum()
			&& !CCountry::GetSingleton().IsJapan()
			&& !CCountry::GetSingleton().IsPhilipplines()
			&& CGame::GetInstance().GetPayType() != CGame::PAY_PLATINUM)
		{
			g_EUILobby.ShowMsgBox(
				STR_ONLY_PLATINUM_SELECT_CHAR,
				CTMsgBox::BT_OK,
				true,
				GetDialogType()
			);
		}
		else if (!m_bWaitServerReply)
		{
			if (pSelectedAvt->GetDeleteRemainSEC())
			{
				CTCommand* pCmd = new CTCmdReviveCharacter(
					refData.GetSelectedAvatarIndex(),
					refData.GetSelectedAvatarName()
				);

				g_EUILobby.ShowMsgBox(
					STR_QUERY_REVIVE_CHARACTER,
					CTMsgBox::BT_OK | CTMsgBox::BT_CANCEL,
					true,
					GetDialogType(),
					pCmd
				);
			}
			else
			{
				CGame::GetInstance().ClearWndMsgQ();
				g_EUILobby.ShowWaitMsgBox();

				g_pNet->Send_cli_SELECT_CHAR(
					refData.GetSelectedAvatarIndex(),
					(char*)refData.GetSelectedAvatarName()
				);

				LogString(LOG_NORMAL, "Send_cli_SELECT_CHAR\n");
				m_bWaitServerReply = true;
			}
		}
	}
	else
	{
		g_EUILobby.ShowMsgBox(
			STR_REQUEST_SELECT_CHARACTER,
			CTMsgBox::BT_OK | CTMsgBox::BT_CANCEL,
			true,
			GetDialogType()
		);
	}
}

void CSelectAvata::RecvAvataList(t_PACKET* recvPacket)
{
	short nI = 0;
	char* pszCharName = NULL;
	tagCHARINFO* pCharINFO = NULL;
	tagPartITEM* pnPartItemIDX = NULL;
	CJustModelAVT* pAvt = NULL;

	CGameDataCreateAvatar& refData =
		CGameDataCreateAvatar::GetInstance();

	refData.Clear();

	short nOffset = sizeof(wsv_CHAR_LIST);

	for (nI = 0;
		nI < recvPacket->m_wsv_CHAR_LIST.m_btCharCNT;
		++nI)
	{
		pszCharName =
			Packet_GetStringPtr(recvPacket, nOffset);

		pCharINFO =
			(tagCHARINFO*)Packet_GetDataPtr(
				recvPacket,
				nOffset,
				sizeof(tagCHARINFO)
			);


		pnPartItemIDX =
			(tagPartITEM*)Packet_GetDataPtr(
				recvPacket,
				nOffset,
				sizeof(tagPartITEM) * MAX_BODY_PART
			);

		pAvt = new CJustModelAVT();

		pAvt->Init(
			pszCharName,
			pnPartItemIDX[BODY_PART_FACE].m_nItemNo,
			pnPartItemIDX[BODY_PART_HAIR].m_nItemNo,
			pnPartItemIDX[BODY_PART_HELMET].m_nItemNo,
			pnPartItemIDX[BODY_PART_ARMOR].m_nItemNo,
			pnPartItemIDX[BODY_PART_GAUNTLET].m_nItemNo,
			pnPartItemIDX[BODY_PART_BOOTS].m_nItemNo,
			pnPartItemIDX[BODY_PART_FACE_ITEM].m_nItemNo,
			pnPartItemIDX[BODY_PART_KNAPSACK].m_nItemNo,
			pnPartItemIDX[BODY_PART_WEAPON_R].m_nItemNo,
			pnPartItemIDX[BODY_PART_WEAPON_L].m_nItemNo
		);

		pAvt->SetLevel(pCharINFO->m_nLEVEL);
		pAvt->SetJob(pCharINFO->m_nJOB);
		pAvt->SetZoneNO(pCharINFO->m_nZoneNO);
		pAvt->SetDeleteRemainSEC(pCharINFO->m_dwRemainSEC);
		pAvt->SetPlatinum(
			pCharINFO->m_btIsPlatinumCHAR != 0
		);
		pAvt->SetRace(pCharINFO->m_btCharRACE);

		pAvt->UpdateModel();
		pAvt->LoadModelVisible();
		pAvt->InsertToScene();

		refData.AddCreateAvatar(pAvt);

		HNODE hModel = pAvt->GetModelNode();

		if (hModel)
		{
			setScale(hModel, 1.5f, 1.5f, 1.5f);
			setModelDirection(hModel, 180.0f, false);
		}

		if (pCharINFO->m_dwRemainSEC)
			pAvt->SetMotion(6);
	}

	std::vector<CJustModelAVT*> avatarList;

	refData.GetAvatarList(avatarList);

	if (!avatarList.empty() && avatarList[0])
	{
		refData.SelectAvatar(
			avatarList[0]->GetName().c_str()
		);
	}

	RefreshCharacterSlots();
}

void CSelectAvata::RmlAction(unsigned int controlID)
{
    if (!IsVision() || m_bWaitServerReply)
        return;

    switch (controlID)
    {
    case IID_BTN_CREATE:
    case IID_BTN_DELETE:
    case IID_BTN_OK:
    case IID_BTN_CANCEL:
        OnLButtonUp(controlID);
        break;
    default:
        break;
    }
}

void CSelectAvata::OnLButtonUp(unsigned iProcID)
{
	switch (iProcID)
	{
	case IID_BTN_CREATE:
		CGame::GetInstance().ChangeState(CGame::GS_CREATEAVATAR);
		break;

	case IID_BTN_DELETE:
	{
		CGameDataCreateAvatar& refData =
			CGameDataCreateAvatar::GetInstance();

		CJustModelAVT* pSelectedAvt =
			refData.GetSelectedAvatar();

		if (pSelectedAvt)
		{
			if (pSelectedAvt->GetDeleteRemainSEC())
			{
				CTCommand* pCmd = new CTCmdReviveCharacter(
					refData.GetSelectedAvatarIndex(),
					refData.GetSelectedAvatarName()
				);

				g_EUILobby.ShowMsgBox(
					STR_QUERY_REVIVE_CHARACTER,
					CTMsgBox::BT_OK | CTMsgBox::BT_CANCEL,
					true,
					GetDialogType(),
					pCmd
				);
			}
			else
			{
				CTCommand* pCmd = new CTCmdDeleteCharacter(
					refData.GetSelectedAvatarIndex(),
					refData.GetSelectedAvatarName()
				);

				g_EUILobby.ShowMsgBox(
					CStr::Printf(
						"%s%s",
						refData.GetSelectedAvatarName(),
						STR_QUERY_DELETE_CHARACTER
					),
					CTMsgBox::BT_OK | CTMsgBox::BT_CANCEL,
					true,
					GetDialogType(),
					pCmd
				);
			}
		}
		else
		{
			g_EUILobby.ShowMsgBox(
				STR_REQUEST_SELECT_CHARACTER,
				CTMsgBox::BT_OK | CTMsgBox::BT_CANCEL,
				true,
				GetDialogType()
			);
		}
	}
	break;

	case IID_BTN_OK:
		SendSelectAvataReq();
		break;

	case IID_BTN_CANCEL:
		CGame::GetInstance().ChangeState(CGame::GS_LOGINVIRTUAL);
		break;

	case IID_BTN_CHARACTER_1:
	case IID_BTN_CHARACTER_2:
	case IID_BTN_CHARACTER_3:
	case IID_BTN_CHARACTER_4:
	case IID_BTN_CHARACTER_5:
	{
		int iSlotIndex =
			(int)iProcID -
			(int)IID_BTN_CHARACTER_1;

		if (iSlotIndex >= 0 &&
			iSlotIndex < (int)m_CharacterSlots.size())
		{
			CJustModelAVT* pAvatar =
				m_CharacterSlots[iSlotIndex];

			if (pAvatar)
			{
				CGameDataCreateAvatar::GetInstance().SelectAvatar(
					pAvatar->GetName().c_str()
				);
			}
		}
	}
	break;

	default:
		break;
	}
}


/// 현재 게임 해상도에 따른 버튼 위치 재조정.
/// XML에 있는 x/y 좌표는 무시된다.
void CSelectAvata::Show()
{
	CTDialog::Show();
	m_bWaitServerReply = false;

	POINT pt;
	CWinCtrl* pComponent = NULL;

	pComponent = Find(IID_BTN_CANCEL);

	if (pComponent)
	{
		pt.x =
			g_pCApp->GetWIDTH() / 5 -
			pComponent->GetWidth() / 2;

		pt.y =
			g_pCApp->GetHEIGHT() -
			24 -
			pComponent->GetHeight();

		pComponent->MoveWindow(pt);
	}

	pComponent = Find(IID_BTN_CREATE);

	if (pComponent)
	{
		pt.x =
			g_pCApp->GetWIDTH() * 2 / 5 -
			pComponent->GetWidth() / 2;

		pt.y =
			g_pCApp->GetHEIGHT() -
			24 -
			pComponent->GetHeight();

		pComponent->MoveWindow(pt);
	}

	pComponent = Find(IID_BTN_DELETE);

	if (pComponent)
	{
		pt.x =
			g_pCApp->GetWIDTH() * 3 / 5 -
			pComponent->GetWidth() / 2;

		pt.y =
			g_pCApp->GetHEIGHT() -
			24 -
			pComponent->GetHeight();

		pComponent->MoveWindow(pt);
	}

	pComponent = Find(IID_BTN_OK);

	if (pComponent)
	{
		pt.x =
			g_pCApp->GetWIDTH() * 4 / 5 -
			pComponent->GetWidth() / 2;

		pt.y =
			g_pCApp->GetHEIGHT() -
			24 -
			pComponent->GetHeight();

		pComponent->MoveWindow(pt);
	}

	pComponent = Find(IID_PANE_CHARACTER_LIST);

	if (pComponent)
	{
		pt.x =
			g_pCApp->GetWIDTH() -
			pComponent->GetWidth() -
			40;

		pt.y =
			g_pCApp->GetHEIGHT() / 2 -
			pComponent->GetHeight() / 2;

		m_iCharacterPaneX = pt.x;
		m_iCharacterPaneY = pt.y;

		pComponent->MoveWindow(pt);
	}
	RefreshCharacterSlots();

	POINT ptOutsideDialog = { -10000, -10000 };
	CTDialog::Update(ptOutsideDialog);

	SetWidth(g_pCApp->GetWIDTH());
	SetHeight(g_pCApp->GetHEIGHT());
}

CWinCtrl* CSelectAvata::FindChildInPane(unsigned uiPaneID, unsigned uiChildID)
{
	CWinCtrl* pCtrl = Find(uiPaneID);
	if (pCtrl && pCtrl->GetControlType() == CTRL_PANE)
	{
		CTPane* pPane = (CTPane*)pCtrl;
		return pPane->FindChild(uiChildID);
	}
	return NULL;
}


void CSelectAvata::RefreshCharacterSlots()
{
	m_CharacterSlots.clear();

	CGameDataCreateAvatar::GetInstance().GetAvatarList(
		m_CharacterSlots
	);

	const unsigned characterButtonIDs[5] =
	{
		IID_BTN_CHARACTER_1,
		IID_BTN_CHARACTER_2,
		IID_BTN_CHARACTER_3,
		IID_BTN_CHARACTER_4,
		IID_BTN_CHARACTER_5
	};

	for (int i = 0; i < 5; ++i)
	{
		CWinCtrl* pCtrl = FindChildInPane(
			IID_PANE_CHARACTER_LIST,
			characterButtonIDs[i]
		);

		if (pCtrl == NULL)
			continue;

		if (pCtrl->GetControlType() != CTRL_BUTTON)
			continue;

		CTButton* pButton = (CTButton*)pCtrl;

		if (i < (int)m_CharacterSlots.size() &&
			m_CharacterSlots[i] != NULL)
		{
			pButton->SetText("");
			pButton->Show();

			POINT ptOutsideButton = { -10000, -10000 };
			pButton->Update(ptOutsideButton);
		}
		else
		{
			pButton->SetText("");
			pButton->Hide();
		}
	}
}

void CSelectAvata::Draw()
{
	if (!IsVision() || LunaRmlCharacterSelect::IsDrawing())
		return;

	CTDialog::Draw();

	DrawCharacterSlotText();
}

void CSelectAvata::DrawCharacterSlotText()
{
	if (m_CharacterSlots.empty())
		return;

	D3DXMATRIX mat;

	D3DXMatrixTranslation(
		&mat,
		(float)m_iCharacterPaneX,
		(float)m_iCharacterPaneY,
		0.0f
	);

	::setTransformSprite(mat);

	const int slotOffsetY[5] =
	{
		15,
		67,
		119,
		171,
		223
	};

	CJustModelAVT* pSelectedAvatar =
		CGameDataCreateAvatar::GetInstance().GetSelectedAvatar();

	for (int i = 0; i < 5; ++i)
	{
		if (i >= (int)m_CharacterSlots.size())
			break;

		CJustModelAVT* pAvatar = m_CharacterSlots[i];

		if (pAvatar == NULL)
			continue;

		DWORD dwNameColor = g_dwYELLOW;

		if (pSelectedAvatar &&
			pSelectedAvatar->GetName() == pAvatar->GetName())
		{
			dwNameColor = 0xFF00FF00;
		}
		else if (pAvatar->GetDeleteRemainSEC())
		{
			dwNameColor = g_dwRED;
		}

		RECT rcDraw;

		SetRect(
			&rcDraw,
			22,
			slotOffsetY[i] + 3,
			214,
			slotOffsetY[i] + 18
		);

		drawFont(
			g_GameDATA.m_hFONT[FONT_NORMAL_BOLD],
			true,
			&rcDraw,
			dwNameColor,
			DT_LEFT,
			pAvatar->GetName().c_str()
		);

		SetRect(
			&rcDraw,
			22,
			slotOffsetY[i] + 18,
			214,
			slotOffsetY[i] + 33
		);

		drawFont(
			g_GameDATA.m_hFONT[FONT_NORMAL],
			true,
			&rcDraw,
			g_dwWHITE,
			DT_LEFT,
			CStr::Printf(
				"Level %d %s",
				pAvatar->GetLevel(),
				CStringManager::GetSingleton().GetJobName(
					pAvatar->GetJob()
				)
			)
		);

		SetRect(
			&rcDraw,
			22,
			slotOffsetY[i] + 33,
			214,
			slotOffsetY[i] + 48
		);

		const DWORD dwDeleteRemainSEC =
			pAvatar->GetDeleteRemainSEC();

		if (dwDeleteRemainSEC > 0)
		{
			const DWORD dwHours =
				dwDeleteRemainSEC / 3600;

			const DWORD dwMinutes =
				(dwDeleteRemainSEC % 3600) / 60;

			const DWORD dwSeconds =
				dwDeleteRemainSEC % 60;

			char szDeleteTime[128] = { 0 };

			sprintf(
				szDeleteTime,
				"Delete in %dh %dm %ds",
				(int)dwHours,
				(int)dwMinutes,
				(int)dwSeconds
			);

			drawFont(
				g_GameDATA.m_hFONT[FONT_NORMAL],
				true,
				&rcDraw,
				g_dwRED,
				DT_LEFT,
				szDeleteTime
			);
		}
		else
		{
			const short nZoneNO =
				pAvatar->GetZoneNO();

			if (nZoneNO > 0)
			{
				stItemTypeTable* pZoneData =
					CStringManager::GetSingleton().
					GetZoneStringData(nZoneNO);

				if (pZoneData)
				{
					drawFont(
						g_GameDATA.m_hFONT[FONT_NORMAL],
						true,
						&rcDraw,
						g_dwWHITE,
						DT_LEFT,
						pZoneData->strName.c_str()
					);
				}
			}
		}
	}
}