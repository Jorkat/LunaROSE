#include "StdAfx.h"
#include "ChattingDLG.h"
#include "../RmlUi/LunaRmlChat.h"
#include "TCaption.h"
#include "TStatusBar.h"
#include "CTargetMenu.h"
#include "ExchangeDlg.h"
#include "CPartyDlg.h"
#include "../it_mgr.h"
#include "../CToolTipMgr.h"
#include "../../GameData/CExchange.h"
#include "../../Network/CNetwork.h"
#include "../../GameCommon/CFilterWord.h"
#include "../../GameData/CParty.h"
#include "../../Util/Localizing.h"
#include "../../GameProc/CaptureChatList.h"
#include "../../../TGameCtrl/TComboBox.h"
#include "../CItemLink.h"
#include "../../GameCommon/Item.h"

#include "TEditBox.h"
#include "TListBox.h"
#include "TRadioBox.h"
#include "TScrollBar.h"
#include "ActionEvent.h"
#include "TControlMgr.h"

#include <algorithm>

namespace
{
    // Change the real native controls once, before messages are received.
    // RmlUi then follows their rectangles automatically.
    void LayoutChatControls(CChatDLG& chat)
    {
        constexpr int gap = 6;
        constexpr int rightInset = 4;
        const int listIds[] = {
            CChatDLG::IDD_LISTBOX_TOP, CChatDLG::IID_LISTBOX_ALL,
            CChatDLG::IID_LISTBOX_WHISPER, CChatDLG::IID_LISTBOX_TRADE,
            CChatDLG::IID_LISTBOX_PARTY, CChatDLG::IID_LISTBOX_CLAN,
            CChatDLG::IID_LISTBOX_ALLIED
        };
        const int scrollIds[] = {
            CChatDLG::IDD_SCROLLBAR_TOP, CChatDLG::IID_SCROLLBAR_ALL,
            CChatDLG::IID_SCROLLBAR_WHISPER, CChatDLG::IID_SCROLLBAR_TRADE,
            CChatDLG::IID_SCROLLBAR_PARTY, CChatDLG::IID_SCROLLBAR_CLAN,
            CChatDLG::IID_SCROLLBAR_ALLIED
        };
        const int tabIds[] = {
            CChatDLG::IID_BTN_ALL, CChatDLG::IID_BTN_WHISPER,
            CChatDLG::IID_BTN_TRADE, CChatDLG::IID_BTN_PARTY,
            CChatDLG::IID_BTN_CLAN, CChatDLG::IID_BTN_ALLIED
        };

        // All seven lists, including inactive tabs, get the same left inset.
        // Preserve the original right boundary so wrapped lines stay inside.
        CTListBox* lists[7] = {};
        int ends[7] = {};
        int textLeft = 0;
        int panelRight = 0;
        const auto includeRight = [&](CWinCtrl* control)
        {
            if (control)
                panelRight = (std::max)(panelRight,
                    int(control->GetOffset().x) + control->GetWidth());
        };

        for (int i = 0; i < 7; ++i)
        {
            auto* control = chat.Find(listIds[i]);
            auto* scrollbar = chat.Find(scrollIds[i]);
            if (!control || control->GetControlType() != CTRL_LISTBOX ||
                !scrollbar || scrollbar->GetControlType() != CTRL_SCROLLBAR)
                return;

            lists[i] = static_cast<CTListBox*>(control);
            const int x = int(control->GetOffset().x);
            const int sx = int(scrollbar->GetOffset().x);
            const int width = control->GetWidth();
            ends[i] = x + width;
            textLeft = (std::max)(textLeft, x + gap);

            // The chat XML uses left-side scrollbars. Also accommodate an
            // alternative right-side scrollbar without overlapping it.
            if (sx < x + width / 2)
                textLeft = (std::max)(textLeft, sx + scrollbar->GetWidth() + gap);
            else
                ends[i] = (std::min)(ends[i], sx - gap);

            includeRight(control);
            includeRight(scrollbar);
        }

        for (int i = 0; i < 7; ++i)
            if (ends[i] - textLeft < 64)
                return; // Do not resize an unexpected/very narrow XML layout.

        for (int id : tabIds)
        {
            auto* tab = chat.Find(id);
            if (!tab || tab->GetControlType() != CTRL_RADIOBUTTON)
                return;
            includeRight(tab);
        }

        auto* edit = chat.Find(CChatDLG::IID_EDITBOX);
        auto* filter = chat.Find(CChatDLG::IID_BTN_FILTER);
        if (!edit || edit->GetControlType() != CTRL_EDITBOX ||
            !filter || filter->GetControlType() != CTRL_BUTTON)
            return;

        includeRight(edit);
        includeRight(filter);
        auto* latest = chat.Find(CChatDLG::IDD_BTN_SCROLLDOWN);
        includeRight(latest);

        const POINT origin = chat.GetPosition();
        for (int i = 0; i < 7; ++i)
        {
            auto* list = lists[i];
            POINT offset = list->GetOffset();
            offset.x = textLeft;
            list->SetOffset(offset);
            list->SetWidth(ends[i] - textLeft);
            // Refresh the native wrapping limit after resizing. This is
            // done before any chat history exists, so nothing needs reflow.
            list->SetCharWidth(list->GetCharWidth());
            list->MoveWindow(origin);
        }

        // Align the input with the filter button, and fill the available
        // width. The RmlUi border is drawn one pixel outside this rectangle.
        const POINT filterOffset = filter->GetOffset();
        const POINT oldEdit = edit->GetOffset();
        const int left = int(filterOffset.x) + filter->GetWidth() + gap;
        const int y = (std::max)(0, int(filterOffset.y) +
            (filter->GetHeight() - edit->GetHeight()) / 2);
        int right = panelRight - rightInset;
        if (latest && latest->GetControlType() == CTRL_BUTTON)
        {
            const POINT pos = latest->GetOffset();
            if (pos.x > left && pos.y < y + edit->GetHeight() &&
                pos.y + latest->GetHeight() > y)
                right = (std::min)(right, int(pos.x) - gap);
        }

        if (filterOffset.x < oldEdit.x && right - left >= 64)
        {
            edit->SetOffset(left, y);
            edit->SetWidth(right - left);
            edit->MoveWindow(origin);
        }
    }
}

int CChatDLG::m_iCaptureCount = 0;

CChatDLG::CChatDLG()
{

	m_bChatBlock = false;
	m_dwChatBlockStartTime = 0;
	m_dwChatBlockTime = 0;

	m_bCheckShoutRestrict = true;
	m_dwShoutRestrictTime = 20 * 1000;
	m_dwPrevUseShoutTime = 0;
	//m_dwChatRestrictTime	= 1  * 1000;
	//m_dwPrevSendChatTime	= 0;


	m_iSelectedTab = TAB_ALL;
	m_iNextItemLinkID = 1;

	m_PendingChatItemLink.Clear();
	m_nPendingChatItemInventoryIndex = -1;
	m_bHasPendingChatItemLink = false;

	ChatFilter filter;
	filter.Filters[0] = 1;///NORMAL
	filter.Filters[1] = 1;///SYSTEM
	filter.Filters[2] = 1;///TRADE
	filter.Filters[3] = 1;///PARTY
	filter.Filters[4] = 1;///CLAN
	filter.Filters[5] = 1;///ALLIED

	m_Filters.push_back(filter);///All

	filter.Filters[0] = 0;
	filter.Filters[1] = 1;
	filter.Filters[2] = 0;
	filter.Filters[3] = 0;
	filter.Filters[4] = 0;
	filter.Filters[5] = 0;
	m_Filters.push_back(filter);///Whisper


	filter.Filters[0] = 0;
	filter.Filters[1] = 1;
	filter.Filters[2] = 2;
	filter.Filters[3] = 0;
	filter.Filters[4] = 0;
	filter.Filters[5] = 0;
	m_Filters.push_back(filter);///Trade

	filter.Filters[0] = 0;
	filter.Filters[1] = 1;
	filter.Filters[2] = 0;
	filter.Filters[3] = 2;
	filter.Filters[4] = 0;
	filter.Filters[5] = 0;
	m_Filters.push_back(filter);///Party

	filter.Filters[0] = 0;
	filter.Filters[1] = 1;
	filter.Filters[2] = 0;
	filter.Filters[3] = 0;
	filter.Filters[4] = 2;
	filter.Filters[5] = 0;
	m_Filters.push_back(filter);///Clan


	filter.Filters[0] = 0;
	filter.Filters[1] = 1;
	filter.Filters[2] = 0;
	filter.Filters[3] = 0;
	filter.Filters[4] = 0;
	filter.Filters[5] = 2;
	m_Filters.push_back(filter);///Allied


	CFilterWord& Util = CFilterWord::GetInstance();
	std::wstring	wstrTemp;


	///ASCii
	Util.MulityByte2WideString("!", wstrTemp); m_ShoutCommands.push_back(wstrTemp);
	Util.MulityByte2WideString("$", wstrTemp); m_TradeCommands.push_back(wstrTemp);
	Util.MulityByte2WideString("@", wstrTemp); m_WhisperCommands.push_back(wstrTemp);
	Util.MulityByte2WideString("&", wstrTemp); m_ClanCommands.push_back(wstrTemp);
	Util.MulityByte2WideString("#", wstrTemp); m_PartyCommands.push_back(wstrTemp);
	Util.MulityByte2WideString("~", wstrTemp); m_AlliedCommands.push_back(wstrTemp);
	Util.MulityByte2WideString(CStr::Printf("/%s", STR_HELP), wstrTemp); m_HelpCommands.push_back(wstrTemp);
	Util.MulityByte2WideString(" ", wstrTemp); m_Spaces.push_back(wstrTemp);


	/// 2바이트 특문/ 일본어 전각시에도 처리가능하도록 추가한다.
	wchar_t wchar[2] = { 0, 0 };
	wchar[0] = 0xFF01; m_ShoutCommands.push_back(wchar);
	wchar[0] = 0xFF04; m_TradeCommands.push_back(wchar);
	wchar[0] = 0xFF20; m_WhisperCommands.push_back(wchar);
	wchar[0] = 0xFF06; m_ClanCommands.push_back(wchar);
	wchar[0] = 0xFF03; m_PartyCommands.push_back(wchar);
	wchar[0] = 0xFF5E; m_AlliedCommands.push_back(wchar);
	wchar[0] = 0x3000; m_Spaces.push_back(wchar);

	wchar[0] = 0xFF0F;
	std::wstring wstrHelp = wchar;
	Util.MulityByte2WideString(STR_HELP, wstrTemp);
	wstrHelp.append(wstrTemp);
	m_HelpCommands.push_back(wstrHelp);



	/// 5초안에 3번만 보낼수 있다
	m_iCheckChatCount = 3;///3
	m_dwCheckChatTime = 5 * 1000;///

}

CChatDLG::~CChatDLG()
{
}


void CChatDLG::Draw()
{
    if (!IsVision())
        return;

    // Let RmlUi paint the chrome. Keep native text, item link hitboxes,
    // IME/caret, scrolling and all click/keyboard processing unchanged.
    if (!LunaRmlChat::Draw(*this, GetActiveListBox(),
        GetActiveScrollBar(), m_iSelectedTab))
    {
        CTDialog::Draw();
        return;
    }

    // Preserve caption controls and any custom non-skinned children.
    if (m_pCaption)
        m_pCaption->Draw();
    if (m_pStatusBar)
        m_pStatusBar->Draw();

    for (auto* control : m_listChild)
    {
        if (!LunaRmlChat::IsSkinned(control))
            control->Draw();
    }
    for (auto* control : m_OwnerDrawChildren)
    {
        if (!LunaRmlChat::IsSkinned(control))
            control->OwnerDraw();
    }
}


void CChatDLG::Update(POINT ptMouse)
{
	CTDialog::Update(ptMouse);

	/// 이하 툴팁 표시
	CTDialog* pDlg = CTDialog::GetProcessMouseOverDialog();

	if (pDlg && pDlg != this)
		return;

	/*
	Controleer zowel de altijd zichtbare system-list
	als de actieve gewone chat-list.
*/
	int iListBoxIDs[2];

	iListBoxIDs[0] = IDD_LISTBOX_TOP;
	iListBoxIDs[1] = GetActiveListBox();

	for (int i = 0; i < 2; ++i)
	{
		const int iListBoxID = iListBoxIDs[i];

		if (iListBoxID <= 0)
			continue;

		// Vermijd dubbel controleren als IDs ooit gelijk zouden zijn.
		if (i > 0 &&
			iListBoxID == iListBoxIDs[0])
		{
			continue;
		}

		CWinCtrl* pListCtrl =
			Find(iListBoxID);

		if (pListCtrl == NULL ||
			pListCtrl->GetControlType() != CTRL_LISTBOX)
		{
			continue;
		}

		CTListBox* pListBox =
			(CTListBox*)pListCtrl;

		// Alleen een zichtbare listbox mag hover afhandelen.
		if (!pListBox->IsVision())
			continue;

		const int iLinkID =
			pListBox->GetItemLinkAt(ptMouse);

		if (iLinkID <= 0)
			continue;

		std::map<int, tagITEM>::iterator itemIter =
			m_ItemLinkItems.find(iLinkID);

		if (itemIter == m_ItemLinkItems.end())
			continue;

		CInfo itemInfo;

		CItem linkedItem(
			&itemIter->second
		);

		linkedItem.GetToolTip(
			itemInfo,
			DLG_TYPE_CHAT,
			INFO_STATUS_DETAIL
		);

		POINT ptToolTip =
		{
			ptMouse.x + 20,
			ptMouse.y
		};

		itemInfo.SetPosition(
			ptToolTip
		);

		CToolTipMgr::GetInstance().RegistInfo(
			itemInfo
		);

		return;
	}

	WINCTRL_LIST_ITOR iter;
	CWinCtrl* pCtrl;

	for (iter = m_listChild.begin(); iter != m_listChild.end(); ++iter)
	{
		pCtrl = *iter;

		if (pCtrl->GetControlType() == CTRL_IMAGE)
			continue;

		if (pCtrl->IsInside(ptMouse.x, ptMouse.y))
		{
			CToolTipMgr::GetInstance().RegUIInfo(
				ptMouse.x,
				ptMouse.y,
				GetDialogType(),
				pCtrl->GetControlID()
			);
			break;
		}
	}
}

unsigned int CChatDLG::Process(UINT uiMsg, WPARAM wParam, LPARAM lParam)
{
	//if( wParam == VK_RETURN && uiMsg == WM_KEYDOWN )
	//{
	//	CWinCtrl* pCtrl = Find( IID_EDITBOX );
	//	if( pCtrl == NULL )
	//		return 0;

	//	if( pCtrl->GetControlType() != CTRL_EDITBOX )
	//		return 0;

	//	CTEditBox* pEditBox = (CTEditBox*)pCtrl;
	//	if( pEditBox->IsFocus() )
	//	{
	//		SendChatMsg(pEditBox->get_text());


	//		switch( m_iSelectedTab )
	//		{
	//		case TAB_PARTY:
	//			if( CWinCtrl* pCtrl = Find( IID_EDITBOX ) )
	//			{
	//				CTEditBox* pBox = (CTEditBox*)pCtrl;

	//				if( pBox->get_text() == NULL )
	//					pBox->AppendText("#");
	//				else if( strlen(pBox->get_text()) < 1 )
	//					pBox->AppendText("#");
	//			}
	//			break;
	//		case TAB_CLAN:
	//			if( CWinCtrl* pCtrl = Find( IID_EDITBOX ) )
	//			{
	//				CTEditBox* pBox = (CTEditBox*)pCtrl;
	//				if( pBox->get_text() == NULL )
	//					pBox->AppendText("&");
	//				else if( strlen(pBox->get_text()) < 1 )
	//					pBox->AppendText("&");
	//			}
	//			break;
	//		case TAB_ALLIED:
	//			{
	//				if( CWinCtrl* pCtrl = Find( IID_EDITBOX ) )
	//				{
	//					CTEditBox* pBox = (CTEditBox*)pCtrl;
	//					if( pBox->get_text() == NULL )
	//						pBox->AppendText("~");
	//					else if( strlen(pBox->get_text()) < 1 )
	//						pBox->AppendText("~");
	//				}
	//			}
	//			break;
	//		default:
	//			break;
	//		}
	//		/////내가 채팅 메세지를 보내면 항상 리스트는 맨밑으로 이동
	//		//if( int iActiveListBox = GetActiveListBox() )
	//		//{
	//		//	CWinCtrl* pCtrl = Find( iActiveListBox );
	//		//	if( pCtrl )
	//		//	{
	//		//		CTListBox* pListBox = (CTListBox*)pCtrl;
	//		//		if( int iActiveScrollBar = GetActiveScrollBar() )
	//		//		{
	//		//			pCtrl = Find( iActiveScrollBar );
	//		//			if( pCtrl && pCtrl->GetControlType() == CTRL_SCROLLBAR )
	//		//			{
	//		//				CTScrollBar* pScrollBar = (CTScrollBar*)pCtrl;
	//		//				pScrollBar->SetValue( pListBox->GetMaximum() );
	//		//			}
	//		//		}
	//		//	}
	//		//}
	//	}
	//	else
	//	{
	//		pEditBox->SetFocus(true);
	//	}
	//	return uiMsg;
	//}

	unsigned iProcID = 0;
	if (iProcID = CTDialog::Process(uiMsg, wParam, lParam))
	{
		switch (uiMsg)
		{
		case WM_MOUSEWHEEL:
			return uiMsg;
			break;

		case WM_LBUTTONUP:
		{
			if (On_LButtonUP(iProcID))
				return uiMsg;
		}
		break;
		case WM_LBUTTONDOWN:
		{
			OnLButtonDown(iProcID, wParam, lParam);
			if (iProcID == 1)///Dialog를 Click했다면  이동가능하도록
				return 0;
		}
		}
		return uiMsg;

	}

	switch (uiMsg)
	{
	case WM_KEYDOWN:

		switch (wParam)
		{
		case VK_SPACE:
		{
			//20050902 홍근 2인승 카트 : 스페이스바로 내가 보조석에 탔을 때 내리기.
			if (CTControlMgr::GetInstance()->GetKeyboardInputType() == CTControlMgr::INPUTTYPE_NORMAL
				&& NULL == CTEditBox::s_pFocusEdit
				&& g_pAVATAR->IsRideUser())
			{
				g_pNet->Send_cli_TOGGLE(TOGGLE_REQ_DISMOUNT);
			}
		}
		break;
		}
	}

	return 0;
}


bool CChatDLG::On_LButtonUP(unsigned iProcID)
{
	switch (iProcID)
	{
	case IID_BTN_CAPTURE:
	{
		//CCaptureChatList captureChatList;
		//captureChatList.DoCaptureChatList();
		//g_itMGR.AppendChatMsg( STR_SAVED_CHAT, IT_MGR::CHAT_TYPE_SYSTEM );
	}
	break;
	case IID_BTN_FILTER:
		g_itMGR.OpenDialog(DLG_TYPE_CHATFILTER);
		break;
	case IDD_BTN_SCROLLDOWN:
		//g_itMGR.CloseDialog( DLG_TYPE_CHAT );
		ActiveListBoxMoveEnd();
		break;
	default:
		break;
	}

	return true;
}

void CChatDLG::Show()
{
	CTDialog::Show();

	if (it_GetKeyboardInputType() == CTControlMgr::INPUTTYPE_AUTOENTER)
	{
		CWinCtrl* pCtrl = Find(IID_EDITBOX);
		if (pCtrl && pCtrl->GetControlType() == CTRL_EDITBOX)
			pCtrl->SetFocus(true);
	}
	TabSelected(TAB_ALL);
}


bool CChatDLG::AppendItemLinkMessage(
	const char* pszPrefix,
	const tagITEM& item,
	const char* pszSuffix,
	DWORD dwTextColor
)
{
	int iListBoxID = GetActiveListBox();

	if (iListBoxID == 0)
		iListBoxID = IID_LISTBOX_ALL;

	return AppendItemLinkMessageToListBox(
		iListBoxID,
		pszPrefix,
		item,
		pszSuffix,
		dwTextColor
	);
}

bool CChatDLG::AppendSystemItemLinkMessage(
	const char* pszPrefix,
	const tagITEM& item,
	const char* pszSuffix,
	DWORD dwTextColor
)
{
	const bool bResult =
		AppendItemLinkMessageToListBox(
			IDD_LISTBOX_TOP,
			pszPrefix,
			item,
			pszSuffix,
			dwTextColor
		);

	if (!bResult)
		return false;

	CWinCtrl* pCtrl =
		Find(IDD_LISTBOX_TOP);

	if (pCtrl &&
		pCtrl->GetControlType() == CTRL_LISTBOX)
	{
		CTListBox* pListBox =
			(CTListBox*)pCtrl;

		pListBox->SetValue(
			pListBox->GetMaximum()
		);

		pCtrl =
			Find(IDD_SCROLLBAR_TOP);

		if (pCtrl &&
			pCtrl->GetControlType() == CTRL_SCROLLBAR)
		{
			CTScrollBar* pScrollBar =
				(CTScrollBar*)pCtrl;

			pScrollBar->SetValue(
				pListBox->GetMaximum()
			);
		}
	}

	return true;
}

bool CChatDLG::AppendItemLinkMessageByChatType(
	BYTE btChatType,
	const char* pszPrefix,
	const tagITEM& item,
	const char* pszSuffix,
	DWORD dwTextColor
)
{
	bool bResult = false;

	switch (btChatType)
	{
	case ITEM_LINK_CHAT_NORMAL:
	case ITEM_LINK_CHAT_SHOUT:
	{
		bResult =
			AppendItemLinkMessageToListBox(
				IID_LISTBOX_ALL,
				pszPrefix,
				item,
				pszSuffix,
				dwTextColor
			);

		break;
	}

	case ITEM_LINK_CHAT_PARTY:
	{
		bool bAllResult =
			AppendItemLinkMessageToListBox(
				IID_LISTBOX_ALL,
				pszPrefix,
				item,
				pszSuffix,
				dwTextColor
			);

		bool bPartyResult =
			AppendItemLinkMessageToListBox(
				IID_LISTBOX_PARTY,
				pszPrefix,
				item,
				pszSuffix,
				dwTextColor
			);

		bResult =
			bAllResult || bPartyResult;

		break;
	}

	case ITEM_LINK_CHAT_CLAN:
	{
		bool bAllResult =
			AppendItemLinkMessageToListBox(
				IID_LISTBOX_ALL,
				pszPrefix,
				item,
				pszSuffix,
				dwTextColor
			);

		bool bClanResult =
			AppendItemLinkMessageToListBox(
				IID_LISTBOX_CLAN,
				pszPrefix,
				item,
				pszSuffix,
				dwTextColor
			);

		bResult =
			bAllResult || bClanResult;

		break;
	}

	default:
		break;
	}

	return bResult;
}

bool CChatDLG::AppendItemLinkMessageToListBox(
	int iListBoxID,
	const char* pszPrefix,
	const tagITEM& item,
	const char* pszSuffix,
	DWORD dwTextColor
)
{
	CItemLink itemLink(item);

	if (!itemLink.IsValid())
		return false;

	CWinCtrl* pListCtrl =
		Find(iListBoxID);

	if (pListCtrl == NULL ||
		pListCtrl->GetControlType() != CTRL_LISTBOX)
	{
		return false;
	}

	CTListBox* pListBox =
		(CTListBox*)pListCtrl;

	t_list_segment segments[3];

	ZeroMemory(
		segments,
		sizeof(segments)
	);

	int iSegmentCount = 0;

	if (pszPrefix != NULL &&
		pszPrefix[0] != '\0')
	{
		strncpy(
			segments[iSegmentCount].m_szTxt,
			pszPrefix,
			MAX_PATH - 1
		);

		segments[iSegmentCount]
			.m_szTxt[MAX_PATH - 1] = '\0';

		segments[iSegmentCount].m_dwColor =
			dwTextColor;

		segments[iSegmentCount].m_btType =
			LIST_SEGMENT_TEXT;

		++iSegmentCount;
	}

	int iLinkID =
		m_iNextItemLinkID++;

	if (m_iNextItemLinkID <= 0)
		m_iNextItemLinkID = 1;

	m_ItemLinkItems[iLinkID] =
		item;

	strncpy(
		segments[iSegmentCount].m_szTxt,
		itemLink.m_strDisplayName.c_str(),
		MAX_PATH - 1
	);

	segments[iSegmentCount]
		.m_szTxt[MAX_PATH - 1] = '\0';

	segments[iSegmentCount].m_dwColor =
		itemLink.m_dwNameColor;

	segments[iSegmentCount].m_btType =
		LIST_SEGMENT_ITEM_LINK;

	segments[iSegmentCount].m_iLinkID =
		iLinkID;

	segments[iSegmentCount].m_bBold =
		true;

	++iSegmentCount;

	if (pszSuffix != NULL &&
		pszSuffix[0] != '\0')
	{
		strncpy(
			segments[iSegmentCount].m_szTxt,
			pszSuffix,
			MAX_PATH - 1
		);

		segments[iSegmentCount]
			.m_szTxt[MAX_PATH - 1] = '\0';

		segments[iSegmentCount].m_dwColor =
			dwTextColor;

		segments[iSegmentCount].m_btType =
			LIST_SEGMENT_TEXT;

		++iSegmentCount;
	}

	pListBox->AppendTextSegments(
		segments,
		iSegmentCount,
		true
	);

	return true;
}

bool CChatDLG::InsertItemLinkIntoChat(
	const tagITEM& item,
	short nInventoryIndex
)
{
	if (nInventoryIndex < MAX_EQUIP_IDX ||
		nInventoryIndex >= INVENTORY_TOTAL_SIZE)
	{
		return false;
	}

	tagITEM itemCopy = item;

	if (itemCopy.IsEmpty())
		return false;

	CItemLink itemLink(itemCopy);

	if (!itemLink.IsValid())
		return false;

	CWinCtrl* pCtrl = Find(IID_EDITBOX);

	if (pCtrl == NULL ||
		pCtrl->GetControlType() != CTRL_EDITBOX)
	{
		return false;
	}

	CTEditBox* pEditBox =
		(CTEditBox*)pCtrl;

	const char* pszCurrentText =
		pEditBox->get_text();

	if (pszCurrentText != NULL &&
		strlen(pszCurrentText) > 0)
	{
		pEditBox->AppendText(" ");
	}

	pEditBox->AppendText(
		itemLink.m_strDisplayName.c_str()
	);

	m_PendingChatItemLink = item;
	m_nPendingChatItemInventoryIndex = nInventoryIndex;
	m_bHasPendingChatItemLink = true;

	pEditBox->SetFocus(true);

	return true;
}

void CChatDLG::SendChatMsg(char* szMsg)
{
	if (szMsg == NULL)
		return;

	if (strlen(szMsg) < 1)
		return;

	m_strLastSendMsg = szMsg;

	ActiveListBoxMoveEnd();

	if (IsChatBlock())
	{
		g_itMGR.AppendChatMsg(
			STR_STATE_BLOCK_CHAT,
			IT_MGR::CHAT_TYPE_SYSTEM
		);

		return;
	}

	std::string stMsg = szMsg;
	std::string stTargetID;
	std::string stRealMsg;

	int iChatType =
		ChatParser(
			stMsg,
			stRealMsg,
			stTargetID
		);

	/*
		Let op: szMsg kan ongeldig worden nadat
		de editbox wordt leeggemaakt.
	*/
	CWinCtrl* pCtrl = Find(IID_EDITBOX);

	if (pCtrl == NULL)
		return;

	if (pCtrl->GetControlType() != CTRL_EDITBOX)
		return;

	CTEditBox* pEditBox =
		(CTEditBox*)pCtrl;

	pEditBox->clear_text();

	if (!CFilterWord::GetInstance().CheckString(
		(char*)stRealMsg.c_str()
	))
	{
		g_itMGR.AppendChatMsg(
			STR_FILTER_BADWORD,
			IT_MGR::CHAT_TYPE_SYSTEM
		);
	}

	stRealMsg =
		CFilterWord::GetInstance()
		.GetChangedString();

	DWORD dwCurrentTime =
		g_GameDATA.GetTime();

	if (m_bCheckShoutRestrict)
	{
		if (m_PrevSendMessageTimes.size() >=
			(unsigned int)m_iCheckChatCount)
		{
			DWORD dwPreviousTime =
				m_PrevSendMessageTimes.front();

			if (dwCurrentTime - dwPreviousTime <
				m_dwCheckChatTime)
			{
				g_itMGR.AppendChatMsg(
					STR_CHAT_RESTRICT,
					IT_MGR::CHAT_TYPE_SYSTEM
				);

#ifndef _DEBUG
				return;
#endif
			}

			m_PrevSendMessageTimes.pop();
		}

		m_PrevSendMessageTimes.push(
			dwCurrentTime
		);
	}

	switch (iChatType)
	{
	case CHAT_ALLIED:
	{
		if (g_pAVATAR &&
			g_pAVATAR->Get_TeamNO() != 2)
		{
			g_pNet->Send_cli_ALLIED_SHOUT(
				(char*)stRealMsg.c_str()
			);
		}

		break;
	}

	case CHAT_OPEN_HELP:
	{
		g_itMGR.OpenDialog(
			DLG_TYPE_HELP
		);

		break;
	}

	case CHAT_CLAN:
	{
		bool bSentItemLink = false;

		if (m_bHasPendingChatItemLink &&
			!m_PendingChatItemLink.IsEmpty() &&
			m_nPendingChatItemInventoryIndex >=
			MAX_EQUIP_IDX &&
			m_nPendingChatItemInventoryIndex <
			INVENTORY_TOTAL_SIZE)
		{
			bSentItemLink =
				g_pNet->Send_cli_CHAT_ITEM_LINK(
					stRealMsg.c_str(),
					m_PendingChatItemLink,
					m_nPendingChatItemInventoryIndex,
					ITEM_LINK_CHAT_CLAN
				);
		}

		if (!bSentItemLink)
		{
			g_pNet->Send_cli_CLAN_CHAT(
				(char*)stRealMsg.c_str()
			);
		}
		else
		{
			m_PendingChatItemLink.Clear();
			m_nPendingChatItemInventoryIndex = -1;
			m_bHasPendingChatItemLink = false;
		}

		std::string stTemp = "&";
		stTemp.append(stTargetID);

		pEditBox->AppendText(
			(char*)stTemp.c_str()
		);

		pEditBox->AppendText(" ");

		break;
	}

	case CHAT_PARTY:
	{
		bool bSentItemLink = false;

		if (m_bHasPendingChatItemLink &&
			!m_PendingChatItemLink.IsEmpty() &&
			m_nPendingChatItemInventoryIndex >=
			MAX_EQUIP_IDX &&
			m_nPendingChatItemInventoryIndex <
			INVENTORY_TOTAL_SIZE)
		{
			bSentItemLink =
				g_pNet->Send_cli_CHAT_ITEM_LINK(
					stRealMsg.c_str(),
					m_PendingChatItemLink,
					m_nPendingChatItemInventoryIndex,
					ITEM_LINK_CHAT_PARTY
				);
		}

		if (!bSentItemLink)
		{
			g_pNet->Send_cli_PARTY_CHAT(
				(char*)stRealMsg.c_str()
			);
		}
		else
		{
			m_PendingChatItemLink.Clear();
			m_nPendingChatItemInventoryIndex = -1;
			m_bHasPendingChatItemLink = false;
		}

		std::string stTemp = "#";
		stTemp.append(stTargetID);

		pEditBox->AppendText(
			(char*)stTemp.c_str()
		);

		pEditBox->AppendText(" ");

		break;
	}

	case CHAT_NORMAL:
	{
		bool bSentItemLink = false;

		if (m_bHasPendingChatItemLink &&
			!m_PendingChatItemLink.IsEmpty() &&
			m_nPendingChatItemInventoryIndex >=
			MAX_EQUIP_IDX &&
			m_nPendingChatItemInventoryIndex <
			INVENTORY_TOTAL_SIZE)
		{
			bSentItemLink =
				g_pNet->Send_cli_CHAT_ITEM_LINK(
					stRealMsg.c_str(),
					m_PendingChatItemLink,
					m_nPendingChatItemInventoryIndex,
					ITEM_LINK_CHAT_NORMAL
				);
		}

		if (!bSentItemLink)
		{
			g_pNet->Send_cli_CHAT(
				(char*)stRealMsg.c_str()
			);
		}
		else
		{
			m_PendingChatItemLink.Clear();
			m_nPendingChatItemInventoryIndex = -1;
			m_bHasPendingChatItemLink = false;
		}

		break;
	}

	case CHAT_SHOUT:
	{
		if (m_bCheckShoutRestrict &&
			(dwCurrentTime -
				m_dwPrevUseShoutTime) <
			m_dwShoutRestrictTime)
		{
			g_itMGR.AppendChatMsg(
				CStr::Printf(
					F_STR_RESTRICT_SHOUT,
					m_dwShoutRestrictTime / 1000
				),
				IT_MGR::CHAT_TYPE_SYSTEM
			);

			break;
		}

		bool bSentItemLink = false;

		if (m_bHasPendingChatItemLink &&
			!m_PendingChatItemLink.IsEmpty() &&
			m_nPendingChatItemInventoryIndex >=
			MAX_EQUIP_IDX &&
			m_nPendingChatItemInventoryIndex <
			INVENTORY_TOTAL_SIZE)
		{
			bSentItemLink =
				g_pNet->Send_cli_CHAT_ITEM_LINK(
					stRealMsg.c_str(),
					m_PendingChatItemLink,
					m_nPendingChatItemInventoryIndex,
					ITEM_LINK_CHAT_SHOUT
				);
		}

		if (!bSentItemLink)
		{
			g_pNet->Send_cli_SHOUT(
				(char*)stRealMsg.c_str()
			);
		}
		else
		{
			m_PendingChatItemLink.Clear();
			m_nPendingChatItemInventoryIndex = -1;
			m_bHasPendingChatItemLink = false;
		}

		m_dwPrevUseShoutTime =
			g_GameDATA.GetTime();

		break;
	}

	case CHAT_WHISPER:
	{
		/*
			Whisper-itemlinks voegen we later apart toe,
			omdat ook de ontvangernaam moet worden verstuurd.
		*/
		g_pNet->Send_cli_WHISPER(
			(char*)stTargetID.c_str(),
			(char*)stRealMsg.c_str()
		);

		std::string stTempMessage =
			g_pAVATAR->Get_NAME();

		stTempMessage.append(">");
		stTempMessage.append(stMsg);

		g_itMGR.AppendChatMsg(
			stTempMessage.c_str(),
			IT_MGR::CHAT_TYPE_WHISPER
		);

		std::string stTemp = "@";
		stTemp.append(stTargetID);

		pEditBox->AppendText(
			(char*)stTemp.c_str()
		);

		pEditBox->AppendText(" ");

		break;
	}

	case CHAT_EXCHANGE:
	{
		CObjCHAR* pObjChar =
			g_pObjMGR
			->Get_ClientCharOBJByName(
				stTargetID.c_str()
			);

		if (pObjChar)
		{
			if (CExchange::GetInstance()
				.SendCliTradeReq(
					g_pObjMGR
					->Get_ServerObjectIndex(
						pObjChar->Get_INDEX()
					)
				))
			{
				std::string stTemp =
					stTargetID;

				stTemp.append(
					STR_REQ_TRADE
				);

				g_itMGR.AppendChatMsg(
					stTemp.c_str(),
					IT_MGR::CHAT_TYPE_SYSTEM
				);
			}
		}

		break;
	}

	default:
	{
		g_pNet->Send_cli_CHAT(
			(char*)stRealMsg.c_str()
		);

		break;
	}
	}
}

int	 CChatDLG::ChatParser(std::string stMsg, std::string& stRealMsg, std::string& stTargetID)
{
	const char* pszMsg = stMsg.c_str();

	CFilterWord& Util = CFilterWord::GetInstance();
	std::wstring wstrMsg;
	Util.MulityByte2WideString(pszMsg, wstrMsg);


	std::vector< std::wstring >::iterator iter;
	std::wstring::size_type index;


	for (iter = m_HelpCommands.begin(); iter != m_HelpCommands.end(); ++iter)
	{
		index = wstrMsg.find(*iter);
		if (index == 0)
			return CHAT_OPEN_HELP;
	}

	if (wstrMsg.length() < 2)
	{
		stRealMsg = stMsg;
		return CHAT_NORMAL;
	}


	for (iter = m_ShoutCommands.begin(); iter != m_ShoutCommands.end(); ++iter)
	{
		index = wstrMsg.find(*iter);
		if (index == 0)
		{
			std::wstring wstrRealMsg = wstrMsg.substr(1, wstrMsg.size() - 1);
			Util.Wide2MultyByteString(wstrRealMsg, stRealMsg);
			return CHAT_SHOUT;
		}
	}

	for (iter = m_AlliedCommands.begin(); iter != m_AlliedCommands.end(); ++iter)
	{
		index = wstrMsg.find(*iter);
		if (index == 0)
		{
			std::wstring wstrRealMsg = wstrMsg.substr(1, wstrMsg.size() - 1);
			Util.Wide2MultyByteString(wstrRealMsg, stRealMsg);
			return CHAT_ALLIED;
		}
	}

	//for( iter = m_TradeCommands.begin(); iter != m_TradeCommands.end(); ++iter )
	//{
	//	index = wstrMsg.find( *iter );
	//	if( index == 0 )
	//	{
	//		std::wstring wstrRealMsg = wstrMsg.substr( 1, wstrMsg.size() - 1 );
	//		Util.Wide2MultyByteString( wstrRealMsg, stRealMsg );
	//		return CHAT_TRADE;
	//	}
	//}


	for (iter = m_ClanCommands.begin(); iter != m_ClanCommands.end(); ++iter)
	{
		index = wstrMsg.find(*iter);
		if (index == 0)
		{
			std::wstring wstrRealMsg = wstrMsg.substr(1, wstrMsg.size() - 1);
			Util.Wide2MultyByteString(wstrRealMsg, stRealMsg);
			return CHAT_CLAN;
		}
	}



	if (CParty::GetInstance().HasParty())
	{
		for (iter = m_PartyCommands.begin(); iter != m_PartyCommands.end(); ++iter)
		{
			index = wstrMsg.find(*iter);
			if (index == 0)
			{
				std::wstring wstrRealMsg = wstrMsg.substr(1, wstrMsg.size() - 1);
				Util.Wide2MultyByteString(wstrRealMsg, stRealMsg);
				return CHAT_PARTY;
			}
		}
	}


	for (iter = m_WhisperCommands.begin(); iter != m_WhisperCommands.end(); ++iter)
	{
		index = wstrMsg.find(*iter);
		if (index == 0)
		{


			for (iter = m_Spaces.begin(); iter != m_Spaces.end(); ++iter)
			{
				index = wstrMsg.find(*iter);
				if (index != std::wstring::npos)
				{
					if (index >= 2 && index < wstrMsg.length())
					{
						std::wstring wstrTargetID = wstrMsg.substr(1, index - 1);
						Util.Wide2MultyByteString(wstrTargetID, stTargetID);

						std::wstring wstrRealMsg = wstrMsg.substr(index, wstrMsg.length() - index);
						Util.Wide2MultyByteString(wstrRealMsg, stRealMsg);
						return CHAT_WHISPER;
					}
					else
					{
						break;
					}
				}
			}
			break;
		}
	}

	stRealMsg = stMsg;
	return CHAT_NORMAL;
}

void CChatDLG::SetChatBlock(DWORD BlockTime)
{
	m_bChatBlock = true;
	m_dwChatBlockStartTime = g_GameDATA.GetGameTime();
	m_dwChatBlockTime = BlockTime;
}

void CChatDLG::SetChatUnBlock()
{
	m_bChatBlock = false;
	m_dwChatBlockStartTime = 0;
	m_dwChatBlockTime = 0;

}

bool CChatDLG::IsChatBlock()
{
	if (m_bChatBlock && timeGetTime() - m_dwChatBlockStartTime >= m_dwChatBlockTime)
		SetChatUnBlock();

	return m_bChatBlock;
}

/// 상황에 따라 List와 ScrollBar의 Scroll을 구분한다.
void CChatDLG::AppendMsg(const char* pszMsg, DWORD color, int iType)
{
	AppendMsg2All(pszMsg, color, iType);
	AppendMsg2Whisper(pszMsg, color, iType);
	AppendMsg2Trade(pszMsg, color, iType);
	AppendMsg2Party(pszMsg, color, iType);
	AppendMsg2Clan(pszMsg, color, iType);
	AppendMsg2Allied(pszMsg, color, iType);

}

void CChatDLG::AppendMsg2(const char* pszMsg, DWORD color, int iType)
{
	AppendMsg2sys(pszMsg, color, iType);
}

void CChatDLG::AppendSystemMessage(
	const char* pszMsg,
	DWORD dwColor
)
{
	if (pszMsg == NULL || pszMsg[0] == '\0')
		return;

	AppendMsg2ListBox(
		IDD_LISTBOX_TOP,
		IDD_SCROLLBAR_TOP,
		pszMsg,
		dwColor
	);
}

void CChatDLG::SetEnableShoutRestrict()
{
	m_bCheckShoutRestrict = true;
}

void CChatDLG::SetDisableShoutRestrict()
{
	m_bCheckShoutRestrict = false;
}

void CChatDLG::SendChatMsgRepeat()
{
	if (!m_strLastSendMsg.empty())
		SendChatMsg((char*)m_strLastSendMsg.c_str());
}

void CChatDLG::TabSelected(int iTab)
{
	m_iSelectedTab = iTab;
	switch (iTab)
	{
	case TAB_ALL:
	{
		ShowChild(IID_LISTBOX_ALL);
		ShowChild(IID_SCROLLBAR_ALL);
		HideChild(IID_LISTBOX_WHISPER);
		HideChild(IID_SCROLLBAR_WHISPER);
		HideChild(IID_LISTBOX_TRADE);
		HideChild(IID_SCROLLBAR_TRADE);
		HideChild(IID_LISTBOX_PARTY);
		HideChild(IID_SCROLLBAR_PARTY);
		HideChild(IID_LISTBOX_CLAN);
		HideChild(IID_SCROLLBAR_CLAN);
		HideChild(IID_LISTBOX_ALLIED);
		HideChild(IID_SCROLLBAR_ALLIED);
		CWinCtrl* pCtrl = NULL;
		if (pCtrl = Find(IID_LISTBOX_ALL))
		{
			CTListBox* pListBox = (CTListBox*)pCtrl;
			pListBox->SetValue(pListBox->GetMaximum());
		}
	}
	break;
	case TAB_WHISPER:
	{
		ShowChild(IID_LISTBOX_WHISPER);
		ShowChild(IID_SCROLLBAR_WHISPER);
		HideChild(IID_LISTBOX_ALL);
		HideChild(IID_SCROLLBAR_ALL);
		HideChild(IID_LISTBOX_TRADE);
		HideChild(IID_SCROLLBAR_TRADE);
		HideChild(IID_LISTBOX_PARTY);
		HideChild(IID_SCROLLBAR_PARTY);
		HideChild(IID_LISTBOX_CLAN);
		HideChild(IID_SCROLLBAR_CLAN);
		HideChild(IID_LISTBOX_ALLIED);
		HideChild(IID_SCROLLBAR_ALLIED);
		CWinCtrl* pCtrl = NULL;
		if (pCtrl = Find(IID_LISTBOX_WHISPER))
		{
			CTListBox* pListBox = (CTListBox*)pCtrl;
			pListBox->SetValue(pListBox->GetMaximum());
		}
	}
	break;
	case TAB_TRADE:
	{
		ShowChild(IID_LISTBOX_TRADE);
		ShowChild(IID_SCROLLBAR_TRADE);
		HideChild(IID_LISTBOX_ALL);
		HideChild(IID_SCROLLBAR_ALL);
		HideChild(IID_LISTBOX_WHISPER);
		HideChild(IID_SCROLLBAR_WHISPER);
		HideChild(IID_LISTBOX_PARTY);
		HideChild(IID_SCROLLBAR_PARTY);
		HideChild(IID_LISTBOX_CLAN);
		HideChild(IID_SCROLLBAR_CLAN);
		HideChild(IID_LISTBOX_ALLIED);
		HideChild(IID_SCROLLBAR_ALLIED);
		CWinCtrl* pCtrl = NULL;
		if (pCtrl = Find(IID_LISTBOX_TRADE))
		{
			CTListBox* pListBox = (CTListBox*)pCtrl;
			pListBox->SetValue(pListBox->GetMaximum());
		}
	}
	break;
	case TAB_PARTY:
	{
		ShowChild(IID_LISTBOX_PARTY);
		ShowChild(IID_SCROLLBAR_PARTY);
		HideChild(IID_LISTBOX_ALL);
		HideChild(IID_SCROLLBAR_ALL);
		HideChild(IID_LISTBOX_WHISPER);
		HideChild(IID_SCROLLBAR_WHISPER);
		HideChild(IID_LISTBOX_TRADE);
		HideChild(IID_SCROLLBAR_TRADE);
		HideChild(IID_LISTBOX_CLAN);
		HideChild(IID_SCROLLBAR_CLAN);
		HideChild(IID_LISTBOX_ALLIED);
		HideChild(IID_SCROLLBAR_ALLIED);
		CWinCtrl* pCtrl = NULL;
		if (pCtrl = Find(IID_LISTBOX_PARTY))
		{
			CTListBox* pListBox = (CTListBox*)pCtrl;
			pListBox->SetValue(pListBox->GetMaximum());
		}
	}
	break;
	case TAB_CLAN:
	{
		ShowChild(IID_LISTBOX_CLAN);
		ShowChild(IID_SCROLLBAR_CLAN);

		HideChild(IID_LISTBOX_ALL);
		HideChild(IID_SCROLLBAR_ALL);
		HideChild(IID_LISTBOX_WHISPER);
		HideChild(IID_SCROLLBAR_WHISPER);
		HideChild(IID_LISTBOX_TRADE);
		HideChild(IID_SCROLLBAR_TRADE);
		HideChild(IID_LISTBOX_PARTY);
		HideChild(IID_SCROLLBAR_PARTY);
		HideChild(IID_LISTBOX_ALLIED);
		HideChild(IID_SCROLLBAR_ALLIED);
		CWinCtrl* pCtrl = NULL;
		if (pCtrl = Find(IID_LISTBOX_CLAN))
		{
			CTListBox* pListBox = (CTListBox*)pCtrl;
			pListBox->SetValue(pListBox->GetMaximum());
		}
	}
	break;
	case TAB_ALLIED:
	{
		HideChild(IID_LISTBOX_CLAN);
		HideChild(IID_SCROLLBAR_CLAN);
		HideChild(IID_LISTBOX_ALL);
		HideChild(IID_SCROLLBAR_ALL);
		HideChild(IID_LISTBOX_WHISPER);
		HideChild(IID_SCROLLBAR_WHISPER);
		HideChild(IID_LISTBOX_TRADE);
		HideChild(IID_SCROLLBAR_TRADE);
		HideChild(IID_LISTBOX_PARTY);
		HideChild(IID_SCROLLBAR_PARTY);
		ShowChild(IID_LISTBOX_ALLIED);
		ShowChild(IID_SCROLLBAR_ALLIED);
		CWinCtrl* pCtrl = NULL;
		if (pCtrl = Find(IID_LISTBOX_ALLIED))
		{
			CTListBox* pListBox = (CTListBox*)pCtrl;
			pListBox->SetValue(pListBox->GetMaximum());
		}
	}
	break;
	default:
		break;
	}
}

int CChatDLG::GetActiveListBox()
{
	switch (m_iSelectedTab)
	{
	case TAB_ALL:
		return IID_LISTBOX_ALL;
	case TAB_WHISPER:
		return IID_LISTBOX_WHISPER;
	case TAB_TRADE:
		return IID_LISTBOX_TRADE;
	case TAB_PARTY:
		return IID_LISTBOX_PARTY;
	case TAB_CLAN:
		return IID_LISTBOX_CLAN;
	case TAB_ALLIED:
		return IID_LISTBOX_ALLIED;
	default:
		break;
	}
	return 0;
}

int CChatDLG::GetActiveScrollBar()
{
	switch (m_iSelectedTab)
	{
	case TAB_ALL:
		return IID_SCROLLBAR_ALL;
	case TAB_WHISPER:
		return IID_SCROLLBAR_WHISPER;
	case TAB_TRADE:
		return IID_SCROLLBAR_TRADE;
	case TAB_PARTY:
		return IID_SCROLLBAR_PARTY;
	case TAB_CLAN:
		return IID_SCROLLBAR_CLAN;
	case TAB_ALLIED:
		return IID_SCROLLBAR_ALLIED;
	default:
		break;
	}
	return 0;
}

void CChatDLG::AppendMsg2sys(const char* pszMsg, DWORD dwColor, int iFilterType)
{
	AppendMsg2ListBox(IDD_LISTBOX_TOP, IDD_SCROLLBAR_TOP, pszMsg, dwColor);
}

void CChatDLG::AppendMsg2All(const char* pszMsg, DWORD dwColor, int iFilterType)
{
	if (iFilterType == FILTER_WHISPER)///무조건 넣는다.
	{
		AppendMsg2ListBox(IID_LISTBOX_ALL, IID_SCROLLBAR_ALL, pszMsg, dwColor);
	}
	else///필터 타입에 따라 넣거나안넣는다.
	{
		if (m_Filters[0].Filters[iFilterType] > 0)
			AppendMsg2ListBox(IID_LISTBOX_ALL, IID_SCROLLBAR_ALL, pszMsg, dwColor);
	}
}

void CChatDLG::AppendMsg2Whisper(const char* pszMsg, DWORD dwColor, int iFilterType)
{
	if (iFilterType == FILTER_WHISPER)///무조건 넣는다.
	{
		AppendMsg2ListBox(IID_LISTBOX_WHISPER, IID_SCROLLBAR_WHISPER, pszMsg, dwColor);
	}
	else///필터 타입에 따라 넣거나안넣는다.
	{
		if (m_Filters[1].Filters[iFilterType] > 0)
			AppendMsg2ListBox(IID_LISTBOX_WHISPER, IID_SCROLLBAR_WHISPER, pszMsg, dwColor);
	}
}

void CChatDLG::AppendMsg2Trade(const char* pszMsg, DWORD dwColor, int iFilterType)
{
	if (iFilterType == FILTER_WHISPER)///무조건 넣는다.
	{
		AppendMsg2ListBox(IID_LISTBOX_TRADE, IID_SCROLLBAR_TRADE, pszMsg, dwColor);
	}
	else///필터 타입에 따라 넣거나안넣는다.
	{
		if (m_Filters[2].Filters[iFilterType] > 0)
			AppendMsg2ListBox(IID_LISTBOX_TRADE, IID_SCROLLBAR_TRADE, pszMsg, dwColor);
	}
}

void CChatDLG::AppendMsg2Party(const char* pszMsg, DWORD dwColor, int iFilterType)
{
	if (iFilterType == FILTER_WHISPER)///무조건 넣는다.
	{
		AppendMsg2ListBox(IID_LISTBOX_PARTY, IID_SCROLLBAR_PARTY, pszMsg, dwColor);
	}
	else///필터 타입에 따라 넣거나안넣는다.
	{
		if (m_Filters[3].Filters[iFilterType] > 0)
			AppendMsg2ListBox(IID_LISTBOX_PARTY, IID_SCROLLBAR_PARTY, pszMsg, dwColor);
	}
}

void CChatDLG::AppendMsg2Clan(const char* pszMsg, DWORD dwColor, int iFilterType)
{
	if (iFilterType == FILTER_WHISPER)///무조건 넣는다.
	{
		AppendMsg2ListBox(IID_LISTBOX_CLAN, IID_SCROLLBAR_CLAN, pszMsg, dwColor);
	}
	else///필터 타입에 따라 넣거나안넣는다.
	{
		if (m_Filters[4].Filters[iFilterType] > 0)
			AppendMsg2ListBox(IID_LISTBOX_CLAN, IID_SCROLLBAR_CLAN, pszMsg, dwColor);
	}
}

void CChatDLG::AppendMsg2Allied(const char* pszMsg, DWORD dwColor, int iFilterType)
{
	if (iFilterType == FILTER_WHISPER)///무조건 넣는다.
	{
		AppendMsg2ListBox(IID_LISTBOX_ALLIED, IID_SCROLLBAR_ALLIED, pszMsg, dwColor);
	}
	else///필터 타입에 따라 넣거나안넣는다.
	{
		if (m_Filters[5].Filters[iFilterType] > 0)
			AppendMsg2ListBox(IID_LISTBOX_ALLIED, IID_SCROLLBAR_ALLIED, pszMsg, dwColor);
	}
}

void CChatDLG::AppendMsg2ListBox(int iListBoxID, int iScrollBarID, const char* pszMsg, DWORD dwColor)
{
	CWinCtrl* pCtrl = Find(iListBoxID);
	assert(pCtrl);
	if (pCtrl && pCtrl->GetControlType() == CTRL_LISTBOX)
	{
		CTListBox* pListBox = (CTListBox*)pCtrl;

		if (pListBox->GetValue() >= pListBox->GetMaximum() - pListBox->GetExtent())
		{
			pListBox->AppendText(pszMsg, dwColor, true);
			pListBox->SetValue(pListBox->GetMaximum());

			pCtrl = Find(iScrollBarID);
			assert(pCtrl);
			if (pCtrl && pCtrl->GetControlType() == CTRL_SCROLLBAR)
			{
				CTScrollBar* pScrollBar = (CTScrollBar*)pCtrl;
				pScrollBar->SetValue(pListBox->GetMaximum());
			}
		}
		else
		{
			pListBox->AppendText(pszMsg, dwColor, false);
		}
	}
}

void CChatDLG::OnLButtonDown(unsigned uiProcID, WPARAM wParam, LPARAM lParam)
{
	switch (uiProcID)
	{
	case IID_BTN_ALL:
		TabSelected(TAB_ALL);
		if (CWinCtrl* pCtrl = Find(IID_EDITBOX))
		{
			CTEditBox* pBox = (CTEditBox*)pCtrl;
			pBox->clear_text();
		}
		ActiveListBoxMoveEnd();
		break;
	case IID_BTN_WHISPER:
		TabSelected(TAB_WHISPER);
		if (CWinCtrl* pCtrl = Find(IID_EDITBOX))
		{
			CTEditBox* pBox = (CTEditBox*)pCtrl;
			pBox->clear_text();
			pBox->AppendText("@");
		}
		ActiveListBoxMoveEnd();
		break;
	case IID_BTN_TRADE:
		TabSelected(TAB_TRADE);
		if (CWinCtrl* pCtrl = Find(IID_EDITBOX))
		{
			CTEditBox* pBox = (CTEditBox*)pCtrl;
			pBox->clear_text();
			pBox->AppendText("$");
		}
		ActiveListBoxMoveEnd();
		break;
	case IID_BTN_PARTY:
		TabSelected(TAB_PARTY);
		if (CWinCtrl* pCtrl = Find(IID_EDITBOX))
		{
			CTEditBox* pBox = (CTEditBox*)pCtrl;
			pBox->clear_text();
			pBox->AppendText("#");
		}
		ActiveListBoxMoveEnd();
		break;
	case IID_BTN_CLAN:
		TabSelected(TAB_CLAN);
		if (CWinCtrl* pCtrl = Find(IID_EDITBOX))
		{
			CTEditBox* pBox = (CTEditBox*)pCtrl;
			pBox->clear_text();
			pBox->AppendText("&");
		}
		ActiveListBoxMoveEnd();
		break;
	case IID_BTN_ALLIED:
	{
		TabSelected(TAB_ALLIED);
		if (CWinCtrl* pCtrl = Find(IID_EDITBOX))
		{
			CTEditBox* pBox = (CTEditBox*)pCtrl;
			pBox->clear_text();
			pBox->AppendText("~");
		}
	}
	ActiveListBoxMoveEnd();
	break;
	default:
		break;
	}

	if (uiProcID != IID_BTN_FILTER)
		g_itMGR.CloseDialog(DLG_TYPE_CHATFILTER);
}


bool CChatDLG::Create(const char* IDD)
{
	if (CTDialog::Create(IDD))
	{
		// The old chat capture action is unused. Detach it from the
		// dialog before deleting it so it cannot receive clicks or reappear.
		if (CWinCtrl* pCapture = Find(IID_BTN_CAPTURE))
		{
			if (pCapture->GetControlType() == CTRL_BUTTON && Remove(IID_BTN_CAPTURE))
				delete pCapture;
		}

		LayoutChatControls(*this);

		CWinCtrl* pCtrl = Find(IID_RADIOBOX);
		if (pCtrl && pCtrl->GetControlType() == CTRL_RADIOBOX)
		{
			CTRadioBox* pBox = (CTRadioBox*)pCtrl;
			pBox->SetPressedButton(IID_BTN_ALL);
		}

		pCtrl = Find(IID_EDITBOX);
		assert(pCtrl);

		if (pCtrl)
			pCtrl->AddActionListener(this);

		return true;
	}

	return false;
}

ChatFilter& CChatDLG::GetCurrentTabFilter()
{
	return m_Filters[m_iSelectedTab - 1];
}

void CChatDLG::SetCurrentTabFilter(ChatFilter& filter)
{
	m_Filters[m_iSelectedTab - 1] = filter;
}


unsigned CChatDLG::ActionPerformed(CActionEvent* e)
{
	assert(e);
	if (e == NULL) return 0;

	switch (e->GetID())
	{
	case WM_KEYDOWN:
	{
		if (e->GetWParam() == VK_RETURN)
		{
			CWinCtrl* pCtrl = e->GetSource();
			assert(pCtrl);
			if (pCtrl && pCtrl->GetControlType() == CTRL_EDITBOX)
			{
				CTEditBox* pEditBox = (CTEditBox*)pCtrl;
				if (CTEditBox::s_pFocusEdit && CTEditBox::s_pFocusEdit == pEditBox && pEditBox->get_text())
				{
					SendChatMsg(pEditBox->get_text());

					switch (m_iSelectedTab)
					{
					case TAB_WHISPER:
						if (pEditBox->get_text() == NULL)
							pEditBox->AppendText("@");
						else if (strlen(pEditBox->get_text()) < 1)
							pEditBox->AppendText("@");
						break;
					case TAB_TRADE:
						if (pEditBox->get_text() == NULL)
							pEditBox->AppendText("$");
						else if (strlen(pEditBox->get_text()) < 1)
							pEditBox->AppendText("$");
						break;
					case TAB_PARTY:
						if (pEditBox->get_text() == NULL)
							pEditBox->AppendText("#");
						else if (strlen(pEditBox->get_text()) < 1)
							pEditBox->AppendText("#");
						break;
					case TAB_CLAN:
						if (pEditBox->get_text() == NULL)
							pEditBox->AppendText("&");
						else if (strlen(pEditBox->get_text()) < 1)
							pEditBox->AppendText("&");
						break;
					case TAB_ALLIED:
						if (pEditBox->get_text() == NULL)
							pEditBox->AppendText("~");
						else if (strlen(pEditBox->get_text()) < 1)
							pEditBox->AppendText("~");
						break;
					default:
						break;
					}
				}
				//else
				//{
				//	pEditBox->SetFocus( true );
				//}
				return pEditBox->GetControlID();
			}
		}
	}
	break;
	default:
		break;
	}
	return 0;
}

//*-------------------------------------------------------------------------------------*/
/// @brief 현재 활성화된(선택된탭) 리스트박스의 item count를 리턴한다.
//*-------------------------------------------------------------------------------------*/
int CChatDLG::GetLineCount()
{
	int listbox_id = GetActiveListBox();
	if (CWinCtrl* pCtrl = Find(listbox_id))
	{
		CTListBox* pListBox = (CTListBox*)pCtrl;
		return pListBox->GetMaximum();
	}
	return 0;
}

//*-------------------------------------------------------------------------------------*/
/// @param index : 0-based
/// @brief 현재 활성화된(선택된탭) 리스트박스의 index의 string을 리턴한다.
//*-------------------------------------------------------------------------------------*/
const char* CChatDLG::GetLineString(int index)
{
	int listbox_id = GetActiveListBox();
	if (CWinCtrl* pCtrl = Find(listbox_id))
	{
		CTListBox* pListBox = (CTListBox*)pCtrl;
		return pListBox->GetText(index);
	}
	return NULL;
}
//*-------------------------------------------------------------------------------------*/
/// @brief 현재 활성화된(선택된탭) 리스트박스를 맨밑으로 이동시킨다
//*-------------------------------------------------------------------------------------*/
void CChatDLG::ActiveListBoxMoveEnd()
{
	int listbox_id = GetActiveListBox();
	int scrollbox_id = GetActiveScrollBar();

	CWinCtrl* pCtrl = Find(listbox_id);
	if (pCtrl && pCtrl->GetControlType() == CTRL_LISTBOX)
	{
		CTListBox* pListBox = (CTListBox*)pCtrl;
		pListBox->SetValue(pListBox->GetMaximum());

		pCtrl = Find(scrollbox_id);
		if (pCtrl && pCtrl->GetControlType() == CTRL_SCROLLBAR)
		{
			CTScrollBar* pScrollBar = (CTScrollBar*)pCtrl;
			pScrollBar->SetValue(pListBox->GetMaximum());
		}
	}
}