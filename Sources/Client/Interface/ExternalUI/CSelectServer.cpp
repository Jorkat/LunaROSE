#include "stdafx.h"
#include "CSelectServer.h"
#include "ExternalUILobby.h"

#include "../../Network/CNetwork.h"
#include "Net_Prototype.h"
#include "../../GameData/Event/CTEventServerList.h"
#include "../../GameData/ServerList.h"

#include "../../Game.h"
#include "../../System/CGame.h"

#include "../Command/CTCmdHotExec.h"
#include "../../Debug.h"
#include "TListBox.h"
#include "TMsgBox.h"
#include "../RmlUi/LunaRmlServerSelect.h"

CSelectServer::CSelectServer()
{
	m_ServerInfoList.clear();;
	m_Channels.clear();;
	m_bWaitServerReply = false;
	m_rmlWorldID = 0;
	m_rmlChannelNo = 0;
}

CSelectServer::~CSelectServer()
{
}

///
/// set observer class
///
void CSelectServer::SetEUIObserver( CExternalUIManager* pObserver )
{
	m_pEUIManager = pObserver;
}

///
/// Message procedure
///
UINT CSelectServer::Process( UINT uiMsg,WPARAM wParam,LPARAM lParam )
{
	UINT Ret = 0;
	if( !IsVision() || m_bWaitServerReply || LunaRmlServerSelect::IsDrawing() )
		return Ret;

	if( uiMsg == WM_KEYDOWN )
	{
		switch( wParam )
		{
		case VK_RETURN:
			{
				SendSelectChannel();
				return uiMsg;
				break;
			}
		default:
				break;
		}
	}


	unsigned iProcID;
	if( iProcID = CTDialog::Process( uiMsg, wParam,lParam ) )
	{
		Ret = uiMsg;
		switch( uiMsg )
		{
		case WM_LBUTTONUP:
			{
				OnLButtonUp( iProcID );
				break;
			}
		case WM_LBUTTONDBLCLK:
			{
				OnLButtonDblClk( iProcID );
				break;
			}
		case WM_LBUTTONDOWN:
			{
				OnLButtonDown( iProcID );
				break;
			}
		default:
			break;
		}
	}
	return Ret;
}



void CSelectServer::SendSelectServerReq( )
{
	CWinCtrl* pCtrl = Find( IID_LISTBOX_SERVER );

	if( pCtrl && pCtrl->GetControlType() == CTRL_LISTBOX )
	{
		CTListBox* pListBox = (CTListBox*)pCtrl;

		if( FindSvrId(pListBox->GetSelectedItemID()) )
		{
			unsigned int uiSelectedServerID = FindSvrId(pListBox->GetSelectedItemID());
			if (m_rmlWorldID != uiSelectedServerID)
			{
				m_rmlWorldID = uiSelectedServerID;
				m_rmlChannelNo = 0;
			}
			g_pNet->Send_cli_CHANNEL_LIST_REQ( uiSelectedServerID );


			int iSelectItmeIndex = pListBox->GetSelectedItemID();

			if(m_ServerInfoList.size() > 0 && m_ServerInfoList.size() > iSelectItmeIndex )
			{
				CGame::GetInstance().SetServerInfo( m_ServerInfoList[iSelectItmeIndex] );
			}
			
			if( pListBox->GetSelectedItem() )
				g_GameDATA.m_strJoinServerName = pListBox->GetSelectedItem();
		}
	}
}
void CSelectServer::SendReqFirestServerChannelList()
{
	if( CServerList::GetInstance().IsShowChannel() )
	{
		CWinCtrl* pCtrl = Find( IID_LISTBOX_SERVER );

		if( pCtrl && pCtrl->GetControlType() == CTRL_LISTBOX )
		{
			CTListBox* pListBox = (CTListBox*)pCtrl;
			if( pListBox->GetMaximum() > 0 )
				g_pNet->Send_cli_CHANNEL_LIST_REQ( FindSvrId(0) );

			if(m_ServerInfoList.size()>0)
			{
				CGame::GetInstance().SetServerInfo( m_ServerInfoList[0] );
			}			
		}
	}
	else
	{
		std::vector< ServerInfo >::reverse_iterator riter;
		for( riter = m_ServerInfoList.rbegin(); riter != m_ServerInfoList.rend() ; ++riter )
		{
			g_pNet->Send_cli_CHANNEL_LIST_REQ( riter->iServerID );
		}
	}
}
void CSelectServer::RecvSelectServer( t_PACKET* recvPacket )
{
	if ( recvPacket->m_lsv_SELECT_SERVER.m_btResult != RESULT_SELECT_SERVER_OK	) 
	{
		switch( recvPacket->m_lsv_SELECT_SERVER.m_btResult )
		{
		case RESULT_SELECT_SERVER_FAILED:
			g_EUILobby.ShowMsgBox( STR_RESULT_SELECT_SERVER_FAILED,CTMsgBox::BT_OK ,true ,GetDialogType()  );
			break;
		case RESULT_SELECT_SERVER_FULL:
			g_EUILobby.ShowMsgBox( STR_RESULT_SELECT_SERVER_FULL,CTMsgBox::BT_OK ,true ,GetDialogType()  );
			break;
		case RESULT_SELECT_SERVER_INVALID_CHANNEL:
			g_EUILobby.ShowMsgBox(STR_RESULT_SELECT_SERVER_INVALID_CHANNEL,CTMsgBox::BT_OK ,true ,GetDialogType()  );
			break;
		case RESULT_SELECT_SERVER_CHANNEL_NOT_ACTIVE: ///점검중
			g_EUILobby.ShowMsgBox(STR_RESULT_SELECT_SERVER_CHANNEL_NOT_ACTIVE,CTMsgBox::BT_OK ,true ,GetDialogType()  );
			break;
		case RESUTL_SELECT_SERVER_INVALID_AGE://		0x05	// 연령이 맞지 않는다..
			g_EUILobby.ShowMsgBox(STR_RESUTL_SELECT_SERVER_INVALID_AGE,CTMsgBox::BT_OK ,true ,GetDialogType()  );
			break;
		case RESULT_SELECT_SERVER_NEED_CHARGE:
			g_EUILobby.ShowMsgBox( STR_RESULT_SELECT_SERVER_NEED_CHARGE, CTMsgBox::BT_OK ,true ,GetDialogType());
			break;
		default:
			break;
		}
		m_bWaitServerReply = false;
    }
}

void CSelectServer::OnLButtonUp( unsigned iProcID )
{
	switch( iProcID )
	{
	case IID_BTN_OK:
		SendSelectChannel();
		break;
	case IID_BTN_CANCEL:
		g_pCApp->SetExitGame();
		break;
	default:
		break;
	}
}

void CSelectServer::OnLButtonDblClk( unsigned iProcID )
{
	switch( iProcID )
	{
	case IID_LISTBOX_SERVER:
		{
			SendSelectServerReq();
			break;
		}
	case IID_LISTBOX_CHANNEL:
		{
			SendSelectChannel();
			break;
		}
	default:
		break;
	}
}

unsigned int CSelectServer::FindSvrId( short ItemID )
{
	if( ItemID >= (short)m_ServerInfoList.size() || ItemID < 0 )
		return 0;

	return m_ServerInfoList[ ItemID ].iServerID;
}

ServerInfo* CSelectServer::GetServerInfo( int iIndex )
{ 
	if( iIndex >= (int)m_ServerInfoList.size() )
		return NULL;

	return &m_ServerInfoList[ iIndex ]; 
}

void CSelectServer::Show()
{

	POINT pt = { g_pCApp->GetWIDTH() - GetWidth() - 30,
		100 };

	MoveWindow( pt );

	CTDialog::Show();
	CWinCtrl* pCtrl = Find( IID_LISTBOX_SERVER );
	if( pCtrl && pCtrl->GetControlType() == CTRL_LISTBOX )
	{
		CTListBox* pListBox = (CTListBox*)pCtrl;
		pListBox->SetSelectedItem( 0 );
	}

	pCtrl = Find( IID_LISTBOX_CHANNEL );
	if( pCtrl && pCtrl->GetControlType() == CTRL_LISTBOX )
	{
		CTListBox* pListBox = (CTListBox*)pCtrl;
		pListBox->SetValue(0);
		pListBox->SetSelectedItem( 0 );
	}
	m_bWaitServerReply = false;
	m_rmlWorldID = m_ServerInfoList.empty() ? 0 : m_ServerInfoList.front().iServerID;
	m_rmlChannelNo = 0;
}

void CSelectServer::MsgBoxProc(  unsigned int iMsgType, short int iButton )
{
	switch(iMsgType )
	{
	case MSG_TYPE_EXIT:
		g_pCApp->SetExitGame();
		break;
	case MSG_TYPE_NORMAL:
		g_EUILobby.HideMsgBox();
		break;
	default:
		break;
	}
}

int  CSelectServer::FindChannelNo( int iIndex )
{
	if( iIndex >= (short)m_Channels.size() || iIndex < 0 )
		return 0;

	return m_Channels[ iIndex ].m_btChannelNO;

}


void CSelectServer::SendSelectChannelRequest(DWORD serverID, int channelNo, const char* channelName)
{
    if (!serverID || channelNo <= 0 || m_bWaitServerReply)
        return;

    CTCommand* pCmd = new CTCmdExit;
    g_EUILobby.ShowMsgBox(STR_RECEIVE_CHARACTER_LIST, CTMsgBox::BT_CANCEL,
        true, GetDialogType(), NULL, pCmd);
    g_pNet->Send_cli_SELECT_SERVER(serverID, channelNo);
    CGame::GetInstance().SetJoinChannelNo(channelNo);
    CGame::GetInstance().SetSelectedServerID(serverID);
    CGame::GetInstance().ClearWndMsgQ();
    m_bWaitServerReply = true;
    if (channelName)
        g_GameDATA.m_strJoinChannelName = channelName;
}

void CSelectServer::SendSelectChannel()
{
    auto* server = Find(IID_LISTBOX_SERVER);
    if (!server || server->GetControlType() != CTRL_LISTBOX)
        return;

    const DWORD serverID = FindSvrId(
        static_cast<CTListBox*>(server)->GetSelectedItemID());

    auto* channel = Find(IID_LISTBOX_CHANNEL);
    if (channel && channel->GetControlType() == CTRL_LISTBOX)
    {
        auto* list = static_cast<CTListBox*>(channel);
        const int channelNo = FindChannelNo(list->GetSelectedItemID());
        SendSelectChannelRequest(serverID, channelNo, list->GetSelectedItem());
    }
    else if (!m_Channels.empty())
    {
        SendSelectChannelRequest(serverID, m_Channels.front().m_btChannelNO,
            "NOT-CHANNEL");
    }
}

void CSelectServer::Draw()
{
    // Do not hide/destroy the old dialog: its server observer and callbacks
    // remain in use. Only suppress drawing when RmlUi drew this frame.
    if (!LunaRmlServerSelect::IsDrawing())
        CTDialog::Draw();
}

bool CSelectServer::RmlSelectWorld(unsigned int serverID)
{
    if (!IsVision() || m_bWaitServerReply || !serverID ||
        !CServerList::GetInstance().IsShowChannel())
        return false;

    for (size_t i = 0; i < m_ServerInfoList.size(); ++i)
    {
        auto& world = m_ServerInfoList[i];
        if (world.iServerID != serverID)
            continue;

        // Synchronise the legacy selection for fallback. The RmlUi lists
        // themselves use IDs from CServerList, even with multiple worlds.
        auto* control = Find(IID_LISTBOX_SERVER);
        if (control && control->GetControlType() == CTRL_LISTBOX)
            static_cast<CTListBox*>(control)->SetSelectedItem(static_cast<short>(i));

        const bool changed = m_rmlWorldID != serverID;
        m_rmlWorldID = serverID;
        CGame::GetInstance().SetServerInfo(world);
        g_GameDATA.m_strJoinServerName = world.strServerName;
        auto& servers = CServerList::GetInstance();
        if (changed || servers.GetChannelServerList(serverID).empty())
        {
            // Clear stale results before requesting a fresh list. Responses
            // for other worlds cannot be selected in the RmlUi document.
            m_rmlChannelNo = 0;
            servers.ClearChannelServerList(serverID);
            g_pNet->Send_cli_CHANNEL_LIST_REQ(serverID);
        }
        return true;
    }
    return false;
}

bool CSelectServer::RmlSelectChannel(int channelNo)
{
    if (!IsVision() || m_bWaitServerReply || !m_rmlWorldID || channelNo <= 0)
        return false;

    const auto& channels = CServerList::GetInstance().GetChannelServerList(m_rmlWorldID);
    for (const auto& channel : channels)
    {
        if (channel.m_channel_id != channelNo)
            continue;
        m_rmlChannelNo = channelNo;
        // Update the legacy channel selection where that list still
        // corresponds to this selected world's reply.
        auto* control = Find(IID_LISTBOX_CHANNEL);
        if (control && control->GetControlType() == CTRL_LISTBOX)
        {
            for (size_t i = 0; i < m_Channels.size(); ++i)
                if (m_Channels[i].m_btChannelNO == channelNo)
                {
                    static_cast<CTListBox*>(control)->SetSelectedItem(static_cast<short>(i));
                    break;
                }
        }
        return true;
    }
    return false;
}

bool CSelectServer::RmlJoin()
{
    if (!IsVision() || m_bWaitServerReply || !m_rmlWorldID || !m_rmlChannelNo)
        return false;

    // Revalidate both IDs against the current network-fed model at the
    // instant of submission; do not send stale channel indices.
    for (auto& world : m_ServerInfoList)
    {
        if (world.iServerID != m_rmlWorldID)
            continue;
        const auto& channels = CServerList::GetInstance().GetChannelServerList(world.iServerID);
        for (const auto& channel : channels)
        {
            if (channel.m_channel_id != m_rmlChannelNo)
                continue;
            CGame::GetInstance().SetServerInfo(world);
            g_GameDATA.m_strJoinServerName = world.strServerName;
            std::string label = channel.m_channel_name;
            if (channel.m_user_percent <= 20) label += STR_SERVERSTATE_SMOOTH;
            else if (channel.m_user_percent <= 60) label += STR_SERVERSTATE_NORMAL;
            else if (channel.m_user_percent <= 99) label += STR_SERVERSTATE_CONFUSION;
            else label += STR_SERVERSTATE_EXCESS;
            SendSelectChannelRequest(world.iServerID, channel.m_channel_id, label.c_str());
            return m_bWaitServerReply;
        }
    }
    return false;
}

void CSelectServer::OnLButtonDown( unsigned iProcID )
{
	switch( iProcID )
	{
	case IID_LISTBOX_SERVER:
		{
			SendSelectServerReq();
			break;
		}
	default:
		break;
	}
}

void CSelectServer::Hide()
{
	CTDialog::Hide();
	m_bWaitServerReply = false;
}


void CSelectServer::Update( CObservable* pObservable, CTObject* pObj )
{
	assert( pObservable );
	assert( pObj );

	if( pObj == NULL || strcmp( pObj->toString(), "SVR_LIST" ) )
	{
		assert( 0 && "Invalid Event Type or Null" );
		return;
	}

	CTEventServerList* pEvent = (CTEventServerList*)pObj;

	switch( pEvent->GetID() )
	{
	case CTEventServerList::EID_CLEAR_WORLDSERVER_LIST:
		{
			m_ServerInfoList.clear();
			m_rmlWorldID = 0;
			m_rmlChannelNo = 0;
			CWinCtrl* pCtrl = Find( IID_LISTBOX_SERVER );
			if( pCtrl && pCtrl->GetControlType() == CTRL_LISTBOX )
			{
				CTListBox* pListBox = (CTListBox*)pCtrl;
				pListBox->ClearText();
			}

		}
		break;
	case CTEventServerList::EID_CLEAR_CHANNELSERVER_LIST:
		{
			m_Channels.clear();
			CWinCtrl* pCtrl = Find( IID_LISTBOX_CHANNEL );
			if( pCtrl && pCtrl->GetControlType() == CTRL_LISTBOX )
			{
				CTListBox* pListBox = (CTListBox*)pCtrl;
				pListBox->ClearText();
			}
		}
		break;
	case CTEventServerList::EID_ADD_WORLDSERVER:
		{
			WORLDSERVER_INFO worldserver_info = pEvent->GetWorldServerInfo();
			ServerInfo info;
			info.strServerName = std::string( worldserver_info.m_world_name.c_str() );
			info.iServerID = worldserver_info.m_world_id;

			m_ServerInfoList.push_back( info );
			
			CWinCtrl* pCtrl = Find( IID_LISTBOX_SERVER );
			if( pCtrl && pCtrl->GetControlType() == CTRL_LISTBOX )
			{
				CTListBox* pListBox = (CTListBox*)pCtrl;
				pListBox->AppendText( info.strServerName.c_str() ,D3DCOLOR_RGBA(255,255,255,255) );
				pListBox->SetValue(0);
				pListBox->SetSelectedItem(0);
			}

		}
		break;
	case CTEventServerList::EID_ADD_CHANNELSERVER:
		{
			CHANNELSERVER_INFO info = pEvent->GetChannelServerInfo();
			ChannelInfo Channel;
			Channel.m_btChannelNO	= info.m_channel_id;
			Channel.m_btHighAGE		= 0;
			Channel.m_btLowAGE		= 0;
			m_Channels.push_back( Channel );

			CWinCtrl* pCtrl = Find( IID_LISTBOX_CHANNEL );
			if( pCtrl && pCtrl->GetControlType() == CTRL_LISTBOX )
			{
				DWORD dwColor = 0;
				std::string	strTemp( info.m_channel_name );

				CTListBox* pListBox = (CTListBox*)pCtrl;
				if( info.m_user_percent <= 20 )
				{
					dwColor = g_dwGREEN;
					strTemp.append(STR_SERVERSTATE_SMOOTH);
				}
				else if( info.m_user_percent <= 60 )
				{
					dwColor = g_dwGREEN;
					strTemp.append(STR_SERVERSTATE_NORMAL);
				}
				else if( info.m_user_percent <= 99 )
				{
					dwColor = g_dwYELLOW;
					strTemp.append(STR_SERVERSTATE_CONFUSION);
				}
				else 
				{
					dwColor = g_dwRED;
					strTemp.append(STR_SERVERSTATE_EXCESS);
				}
				pListBox->AppendText( strTemp.c_str() , dwColor);
			}
			else
			{
				std::vector< ServerInfo >::iterator iter;
				int index = 0;
				for( iter = m_ServerInfoList.begin(); iter != m_ServerInfoList.end(); ++iter,++index )
				{
					if( iter->iServerID == info.m_worldserver_id )
					{
						pCtrl = Find( IID_LISTBOX_SERVER );
						if( pCtrl && pCtrl->GetControlType() == CTRL_LISTBOX )
						{
							DWORD dwColor = 0;
							std::string	strTemp( iter->strServerName.c_str() );

							CTListBox* pListBox = (CTListBox*)pCtrl;
							if( info.m_user_percent <= 20 )///대만 요청으로 25->20으로 수정 : 
							{
								dwColor = g_dwGREEN;
								strTemp.append(STR_SERVERSTATE_SMOOTH);
							}
							else if( info.m_user_percent <= 60 )
							{
								dwColor = g_dwGREEN;
								strTemp.append(STR_SERVERSTATE_NORMAL);
							}
							else if( info.m_user_percent <= 99 )
							{
								dwColor = g_dwYELLOW;
								strTemp.append(STR_SERVERSTATE_CONFUSION);
							}
							else 
							{
								dwColor = g_dwRED;
								strTemp.append(STR_SERVERSTATE_EXCESS);
							}
							pListBox->SetText(index, strTemp.c_str() , dwColor);
						}
						break;
					}
				}
			}
		}
		break;
	default:
		break;
	}

}