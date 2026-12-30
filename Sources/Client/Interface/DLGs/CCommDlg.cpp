#include "stdafx.h"
#include ".\ccommdlg.h"
#include "../it_mgr.h"
#include "../../Network/CNetwork.h"
#include "subclass/CFriendListItem.h"
#include "subclass/CMailBoxListItem.h"
#include "subclass/CChatRoomListItem.h"
#include "../Command/UICommand.h"
#include "../../SqliteDB.h"
#include "../../Country.h"
#include "../../System/CGame.h"

#include "TabbedPane.h"
#include "JContainer.h"
#include "ZListBox.h"
#include "TCommand.h"
#include "../../CApplication.h"
#include "Net_Prototype.h"
#include "../RmlUi/LunaRmlCommunity.h"

CCommDlg::CCommDlg( int iDlgType )
{
	SetDialogType( iDlgType );
}

CCommDlg::~CCommDlg(void)
{

}


unsigned CCommDlg::Process( unsigned uiMsg, WPARAM wParam, LPARAM lParam )
{
	if( !IsVision() ) return 0;
    if(m_rmlActive)
    {
        if(LunaRmlDx9::IsReady() && LunaRmlCommunity::Fits(::getScreenWidth(),::getScreenHeight()))
            return RmlProcess(uiMsg,wParam,lParam);
        RmlRestore();
    }



	int iCurrSelectTab = 0;
	CWinCtrl* pCtrl = Find( IID_TABBEDPANE );
	if( pCtrl && pCtrl->GetControlType() == CTRL_TABBEDPANE )
	{
		CTabbedPane* pTabbedPane = (CTabbedPane*)pCtrl;
		iCurrSelectTab = pTabbedPane->GetSelectedIndex();
	}

	if( unsigned uiProcID = CTDialog::Process( uiMsg, wParam, lParam ) )
	{
		switch( uiMsg )
		{
		case WM_LBUTTONUP:
			OnLButtonUp( uiProcID, wParam, lParam );
			break;
		case WM_LBUTTONDOWN:
			{
				if( uiProcID == IID_TABBUTTON_FRIEND )
				{
					if( CCountry::GetSingleton().IsJapan() )
					{
						if( !(CGame::GetInstance().GetPayType() & PLAY_FLAG_COMMUNITY) )
						{
							CWinCtrl* pCtrl = Find( IID_TABBEDPANE );

							assert( pCtrl );
							if( pCtrl == NULL ) return 0;
							
							assert( pCtrl->GetControlType() == CTRL_TABBEDPANE );
							if( pCtrl->GetControlType() != CTRL_TABBEDPANE ) return 0;

							CTabbedPane* pTabbedPane = (CTabbedPane*)pCtrl;

							pTabbedPane->SetSelectedIndex( iCurrSelectTab );

							g_itMGR.OpenMsgBox( STR_JP_BILL_CANT_USE_FREINDLIST, CMsgBox::BT_OK, false );
						}
					}
				}						
				else if( uiProcID == IID_TABBUTTON_CHATROOM )
				{
					if( CCountry::GetSingleton().IsJapan() )
					{
						if( !(CGame::GetInstance().GetPayType() & PLAY_FLAG_COMMUNITY) )
						{
							CWinCtrl* pCtrl = Find( IID_TABBEDPANE );

							assert( pCtrl );
							if( pCtrl == NULL ) return 0;

							assert( pCtrl->GetControlType() == CTRL_TABBEDPANE );
							if( pCtrl->GetControlType() != CTRL_TABBEDPANE ) return 0;

							CTabbedPane* pTabbedPane = (CTabbedPane*)pCtrl;

							pTabbedPane->SetSelectedIndex( iCurrSelectTab );

							g_itMGR.OpenMsgBox( STR_JP_BILL_CANT_USE_CHATROOM, CMsgBox::BT_OK, false );
						}
					}
				}
			}
			break;
		default:

			break;
		}
		return uiMsg;
	}
	return 0;
}
void CCommDlg::OnLButtonUp( unsigned uiProcID, WPARAM wParam, LPARAM lParam )
{
	switch( uiProcID )
	{
	case IID_BTN_ICONIZE:
		g_itMGR.AddDialogIcon( 	GetDialogType() );
		break;
	case IID_BTN_REMOVEFRIEND:
		{
			CZListBox* pZListBox = GetZListBox( TAB_FRIEND, IID_ZLIST_FRIEND );
			assert( pZListBox );
			if( pZListBox && pZListBox->GetSelectedItemIndex() >= 0 )
			{
				CWinCtrl* pCtrl = pZListBox->GetItem( pZListBox->GetSelectedItemIndex() );
				if( pCtrl )
				{
					CFriendListItem* pItem = (CFriendListItem*)pCtrl;
					CTCmdRemoveFriend* pCmd = new CTCmdRemoveFriend( pItem->GetUserTag() );

					g_itMGR.OpenMsgBox( CStr::Printf(F_STR_QUERY_DELETE_FRIEND, pItem->GetName() ),
						CMsgBox::BT_OK | CMsgBox::BT_CANCEL, true, 0, pCmd, NULL );
				}
			}
			break;
		}
	case IID_BTN_ADDFRIEND:
		g_itMGR.OpenDialog( DLG_TYPE_ADDFRIEND );
		//g_itMGR.OpenDialog( DLG_TYPE_MEMO );
		break;
	case IID_BTN_CREATECHATROOM:
		if( !g_itMGR.IsDlgOpened( DLG_TYPE_CHATROOM ) )
			g_itMGR.OpenDialog( DLG_TYPE_CHATROOM );
		break;
	case IID_BTN_CLOSE:
		Hide();
		break;
	default:
		break;
	}
}
void CCommDlg::AddFriend( DWORD dwUserTag, BYTE btStatus, const char* pszName )
{
	CZListBox* pZlist = GetZListBox( TAB_FRIEND, IID_ZLIST_FRIEND );
	assert( pZlist );
	if( pZlist == NULL ) return;

	CFriendListItem* pItem = new CFriendListItem( dwUserTag, btStatus, pszName );
	pZlist->Add( pItem );

}
void CCommDlg::ClearFriendList()
{
	CZListBox* pZlist = GetZListBox( TAB_FRIEND, IID_ZLIST_FRIEND );
	assert( pZlist );
	if( pZlist == NULL ) return;

	pZlist->Clear();
    pZlist->SetValue(0);
    m_scroll[TAB_FRIEND]=0;

}
void CCommDlg::ChangeFriendStatus( DWORD dwUserTag, BYTE btStatus )
{
	CWinCtrl*	pCtrl = NULL;	
	CZListBox* pZlist = GetZListBox( TAB_FRIEND, IID_ZLIST_FRIEND );
	assert( pZlist );
	if( pZlist == NULL ) return;

	CFriendListItem* pItem = NULL;
	for( int i = 0; i < pZlist->GetSize(); ++i )
	{
		pCtrl = pZlist->GetItem( i );
		assert( pCtrl );
		if( pCtrl )
		{
			pItem = ( CFriendListItem* )pCtrl;
			if( pItem->GetUserTag() == dwUserTag )
			{
				pItem->SetStatus( btStatus );
				break;
			}
		}
	}
}

CZListBox* CCommDlg::GetZListBox( int iTab, int iListID )
{
	CWinCtrl* pCtrl = Find( IID_TABBEDPANE );

	assert( pCtrl );
	if( pCtrl == NULL ) return NULL;
	
	assert( pCtrl->GetControlType() == CTRL_TABBEDPANE );
	if( pCtrl->GetControlType() != CTRL_TABBEDPANE ) return NULL;

	CTabbedPane* pTabbedPane = (CTabbedPane*)pCtrl;

	CJContainer* pContainer = pTabbedPane->GetTabContainer( iTab );
	assert( pContainer );
	if( pContainer == NULL ) return NULL;
	
	pCtrl = pContainer->Find( iListID );
	assert( pCtrl );
	if( pCtrl == NULL ) return NULL;
	
	assert( pCtrl->GetControlType() == CTRL_ZLISTBOX );
	if( pCtrl->GetControlType() != CTRL_ZLISTBOX ) return NULL;
	
	return (CZListBox*)pCtrl;
}

void CCommDlg::RemoveFriend( DWORD dwUserTag )
{
	CWinCtrl*	pCtrl = NULL;	
	CZListBox* pZlist = GetZListBox( TAB_FRIEND, IID_ZLIST_FRIEND );
	assert( pZlist );
	if( pZlist == NULL ) return;

	CFriendListItem* pItem = NULL;
	for( int i = 0; i < pZlist->GetSize(); ++i )
	{
		pCtrl = pZlist->GetItem( i );
		assert( pCtrl );
		if( pCtrl )
		{
			pItem = ( CFriendListItem* )pCtrl;
			if( pItem->GetUserTag() == dwUserTag )
			{
				pZlist->DelItem( i );
                pZlist->SetValue(LunaRmlCommunity::Clamp(pZlist->GetValue(),0,pZlist->GetSize()));
				//pItem->SetStatus( btStatus );
				break;
			}
		}
	}
}

CFriendListItem* CCommDlg::FindFriend( DWORD dwUserTag )
{
	CWinCtrl*	pCtrl = NULL;	
	CZListBox* pZlist = GetZListBox( TAB_FRIEND, IID_ZLIST_FRIEND );
	assert( pZlist );
	if( pZlist == NULL ) return NULL;

	CFriendListItem* pItem;
	for( int i = 0; i < pZlist->GetSize(); ++i )
	{
		pCtrl = pZlist->GetItem( i );
		assert( pCtrl );
		if( pCtrl )
		{
			pItem = (CFriendListItem*)pCtrl;
			if( pItem->GetUserTag() == dwUserTag )
				return pItem;
		}
	}
	return NULL;
}
CFriendListItem* CCommDlg::FindFriendByName( const char* pszName )
{
	assert( pszName );
	if( pszName == NULL ) return NULL;

	CWinCtrl*	pCtrl = NULL;	
	CZListBox* pZlist = GetZListBox( TAB_FRIEND, IID_ZLIST_FRIEND );
	assert( pZlist );
	if( pZlist == NULL ) return NULL;

	CFriendListItem* pItem;
	for( int i = 0; i < pZlist->GetSize(); ++i )
	{
		pCtrl = pZlist->GetItem( i );
		assert( pCtrl );
		if( pCtrl )
		{
			pItem = (CFriendListItem*)pCtrl;
			if( strcmpi( pszName, pItem->GetName() ) == 0 )
				return pItem;
		}
	}
	return NULL;
}

void CCommDlg::Show()
{
	m_rmlLastWarning.clear();
    CTDialog::Show();
    if(g_pAVATAR) LoadMemoFromDB();
    else ClearMemoList();
    m_scroll[TAB_MAILBOX]=m_scroll[TAB_CHATROOM]=0;

	ClearChatRoomList();
	//g_pNet->Send_cli_CHAT_ROOM_LIST( 0, 0 );
	if( CCountry::GetSingleton().IsJapan( ) )
	{
		if( !(CGame::GetInstance().GetPayType() & PLAY_FLAG_COMMUNITY) )
		{
			CWinCtrl* pCtrl = Find( IID_TABBEDPANE );

			assert( pCtrl );
			if( pCtrl == NULL ) return;
			
			assert( pCtrl->GetControlType() == CTRL_TABBEDPANE );
			if( pCtrl->GetControlType() != CTRL_TABBEDPANE ) return;

			CTabbedPane* pTabbedPane = (CTabbedPane*)pCtrl;

			pTabbedPane->SetSelectedIndex( TAB_MAILBOX );
		}        
	} 
    LunaRmlCommunity::View view;
    if(LunaRmlCommunity::Ensure(::getScreenWidth(),::getScreenHeight(),view))
        RmlApply();
}
 
void CCommDlg::ClearMemoList()
{
	CZListBox* pZlist = GetZListBox( TAB_MAILBOX, IID_ZLIST_MAILBOX );
	assert( pZlist );
	if( pZlist == NULL ) return;

	pZlist->Clear();
    pZlist->SetValue(0);
    m_scroll[TAB_MAILBOX]=0;
}

void CCommDlg::ClearChatRoomList()
{
	CZListBox* pZlist = GetZListBox( TAB_CHATROOM, IID_ZLIST_CHATROOM );
	assert( pZlist );
	if( pZlist == NULL ) return;

	pZlist->Clear();
    pZlist->SetValue(0);
    m_scroll[TAB_CHATROOM]=0;
}

void CCommDlg::AddMemo( int iRowid, const char* pszFromName, const char* pszMemo , DWORD dwRecvTime )
{
	CZListBox* pZlist = GetZListBox( TAB_MAILBOX, IID_ZLIST_MAILBOX );
	assert( pZlist );
	if( pZlist == NULL ) return;


	CMailBoxListItem* pItem = new CMailBoxListItem( pszFromName, pszMemo, dwRecvTime  );
	pZlist->Add( pItem );
	pItem->SetControlID( iRowid );
}

void CCommDlg::DeleteMemo( int iIndex )
{
	CZListBox* pZlist = GetZListBox( TAB_MAILBOX, IID_ZLIST_MAILBOX );
	assert( pZlist );
	if( pZlist == NULL ) return;

	pZlist->DelItemByControlID( iIndex );
    pZlist->SetValue(LunaRmlCommunity::Clamp(pZlist->GetValue(),0,pZlist->GetSize()));
}
void CCommDlg::AddChatRoom( const char* pszTitle, BYTE btRoomType, short nRoomID, BYTE btUserCount )
{
	CZListBox* pZList = GetZListBox( TAB_CHATROOM, IID_ZLIST_CHATROOM );
	assert( pZList );
	if( pZList == NULL ) return;

	CChatRoomListItem* pItem = NULL;
	pItem = new CChatRoomListItem( nRoomID, btRoomType, btUserCount, pszTitle );
	pZList->Add( pItem );

}

void CCommDlg::LoadMemoFromDB()
{
	ClearMemoList();
	CSqliteDB::GetInstance().LoadMemo( g_pAVATAR->Get_NAME(), callback );
}

int CCommDlg::callback(void *NotUsed, int argc, char **argv, char **azColName)
{
	assert( argc == 4 );
	if( argc == 4 )
	{
		if( CTDialog* pDlg = g_itMGR.FindDlg( DLG_TYPE_COMMUNITY ) )
		{
			CCommDlg* pCommDlg = (CCommDlg*)pDlg;
			pCommDlg->AddMemo( atoi(argv[0]), argv[1], argv[2], atoi( argv[3] ) );
		}
	}
	return 0;
}
int CCommDlg::RmlTab()
{
    CWinCtrl* ctrl=Find(IID_TABBEDPANE);
    if(ctrl&&ctrl->GetControlType()==CTRL_TABBEDPANE)
    {
        const int index=static_cast<CTabbedPane*>(ctrl)->GetSelectedIndex();
        if(index>=TAB_MAILBOX&&index<=TAB_FRIEND) return index;
    }
    return TAB_FRIEND;
}

CZListBox* CCommDlg::RmlList(int tab)
{
    switch(tab)
    {
    case TAB_FRIEND:return GetZListBox(TAB_FRIEND,IID_ZLIST_FRIEND);
    case TAB_CHATROOM:return GetZListBox(TAB_CHATROOM,IID_ZLIST_CHATROOM);
    case TAB_MAILBOX:return GetZListBox(TAB_MAILBOX,IID_ZLIST_MAILBOX);
    default:return nullptr;
    }
}
int CCommDlg::RmlCount(int tab)
{
    CZListBox* list=RmlList(tab);
    return list?list->GetSize():0;
}
CWinCtrl* CCommDlg::RmlItem(int tab,int index)
{
    CZListBox* list=RmlList(tab);
    return list&&index>=0&&index<list->GetSize()?list->GetItem(index):nullptr;
}
CWinCtrl* CCommDlg::RmlSelected(int tab)
{
    CZListBox* list=RmlList(tab);
    return list?RmlItem(tab,list->GetSelectedItemIndex()):nullptr;
}
unsigned long long CCommDlg::RmlKey(int tab,CWinCtrl* item)
{
    if(!item) return 0;
    // Real friend tag, room identity, or SQLite row ID; never a visible
    // row number or a pointer retained across a network update.
    if(tab==TAB_FRIEND)
        return 1ULL+static_cast<CFriendListItem*>(item)->GetUserTag();
    if(tab==TAB_CHATROOM)
    {
        CChatRoomListItem* room=static_cast<CChatRoomListItem*>(item);
        return 1ULL+(static_cast<unsigned long long>(room->GetRoomType())<<16)+room->GetRoomID();
    }
    return 1ULL+static_cast<unsigned>(item->GetControlID());
}
bool CCommDlg::RmlAllowed(int tab,bool notify)
{
    if(tab==TAB_MAILBOX||!CCountry::GetSingleton().IsJapan()||
       (CGame::GetInstance().GetPayType()&PLAY_FLAG_COMMUNITY)) return true;
    if(notify)
        g_itMGR.OpenMsgBox(tab==TAB_FRIEND?STR_JP_BILL_CANT_USE_FREINDLIST:STR_JP_BILL_CANT_USE_CHATROOM,
            CMsgBox::BT_OK,false);
    return false;
}
void CCommDlg::RmlSelectTab(int tab)
{
    if(!RmlAllowed(tab,true)) return;
    CWinCtrl* ctrl=Find(IID_TABBEDPANE);
    if(ctrl&&ctrl->GetControlType()==CTRL_TABBEDPANE&&RmlTab()!=tab)
        static_cast<CTabbedPane*>(ctrl)->SetSelectedIndex(tab);
    m_wheel=0;
    RmlScroll(tab,m_scroll[tab]);
}
void CCommDlg::RmlScroll(int tab,int next)
{
    using namespace LunaRmlCommunity;
    m_scroll[tab]=Clamp(next,0,Last(RmlCount(tab)));
}
void CCommDlg::RmlActivate(int tab,CWinCtrl* item)
{
    if(!item||!RmlAllowed(tab,true)) return;
    switch(tab)
    {
    case TAB_FRIEND:static_cast<CFriendListItem*>(item)->Activate();break;
    case TAB_CHATROOM:static_cast<CChatRoomListItem*>(item)->Activate();break;
    case TAB_MAILBOX:static_cast<CMailBoxListItem*>(item)->Activate();break;
    }
}

namespace
{
    bool IsFriendOnline(CFriendListItem* item)
    {
        if(!item) return false;
        const BYTE status=item->GetStatus();
        return status!=FRIEND_STATUS_OFFLINE&&status!=FRIEND_STATUS_DELETED&&status!=FRIEND_STATUS_REFUSED;
    }
    std::string TwoDigits(unsigned value)
    { return (value<10?"0":"")+std::to_string(value); }
}

void CCommDlg::RmlMove(int x,int y)
{
    using namespace LunaRmlCommunity;
    const POINT offset=GetOffset();
    POINT parent={Clamp(x,0,::getScreenWidth()>Width?::getScreenWidth()-Width:0)-offset.x,
        Clamp(y,0,::getScreenHeight()>Height?::getScreenHeight()-Height:0)-offset.y};
    CTDialog::MoveWindow(parent);
}
bool CCommDlg::RmlApply()
{
    using namespace LunaRmlCommunity;
    if(!g_pAVATAR||!RmlList(RmlTab())) return false;
    if(!m_rmlActive)
    {
        m_oldWidth=GetWidth();m_oldHeight=GetHeight();
        SetWidth(Width);SetHeight(Height);
        m_rmlActive=true;
        m_pressed=m_hover=None;m_pressedTab=-1;m_pressedKey=0;m_wheel=0;
    }
    const POINT pos=GetPosition();
    if(pos.x<0||pos.y<0||pos.x+Width>::getScreenWidth()||pos.y+Height>::getScreenHeight())
        RmlMove(pos.x,pos.y);
    RmlScroll(RmlTab(),m_scroll[RmlTab()]);
    return true;
}
void CCommDlg::RmlRestore()
{
    using namespace LunaRmlCommunity;
    if(!m_rmlActive) return;
    const POINT pos=GetPosition(),offset=GetOffset();
    SetWidth(m_oldWidth);SetHeight(m_oldHeight);
    m_rmlActive=false;m_pressed=m_hover=None;m_pressedTab=-1;m_pressedKey=0;
    for(int tab=0;tab<3;++tab)
        if(CZListBox* list=RmlList(tab))
            list->SetValue(Clamp(m_scroll[tab],0,list->GetSize()));
    POINT parent={pos.x-offset.x,pos.y-offset.y};CTDialog::MoveWindow(parent);
}
void CCommDlg::Hide()
{
    RmlRestore();
    CTDialog::Hide();
}
void CCommDlg::Draw()
{
    if(!IsVision()) return;
    if(RmlDraw()) return;
    CTDialog::Draw();
}
void CCommDlg::Update(POINT mouse)
{
    if(!IsVision()) return;
    if(m_rmlActive)
    {
        if(LunaRmlDx9::IsReady()&&LunaRmlCommunity::Fits(::getScreenWidth(),::getScreenHeight()))
        {
            RmlUpdate(mouse);return;
        }
        RmlRestore();
    }
    CTDialog::Update(mouse);
}

bool CCommDlg::RmlDraw()
{
    using namespace LunaRmlCommunity;
    View v;
    const int sw=::getScreenWidth(),sh=::getScreenHeight();
    if(!g_pAVATAR) { RmlRestore();return false; }
    if(!LunaRmlCommunity::Ensure(sw,sh,v)||!RmlApply())
    { RmlRestore();ReportRmlFailure();return false; }

    const POINT pos=GetPosition();
    Px(v.Get("panel"),"left",pos.x);Px(v.Get("panel"),"top",pos.y);
    Button(v.Get("close"),CloseBox,Close,m_hover,m_pressed);
    const int tab=RmlTab(),visibleTab=TAB_FRIEND-tab;
    const int count=RmlCount(tab),last=Last(count);
    for(int t=0;t<3;++t)
        Button(v.Get(Id("tab_",t)),Tab(t),TabFirst+t,m_hover,m_pressed,t==visibleTab);
    Place(v.Get("list_background"),ListBackground,1);
    Button(v.Get("scroll_up"),ScrollUpBox,ScrollUp,m_hover,m_pressed,false,m_scroll[tab]>0);
    Button(v.Get("scroll_down"),ScrollDownBox,ScrollDown,m_hover,m_pressed,false,m_scroll[tab]<last);
    Place(v.Get("scroll_track"),ScrollTrack,1);
    auto* thumb=v.Get("scroll_thumb");
    LunaRmlCommunity::Show(thumb,last>0);
    if(last>0)
    {
        Place(thumb,Thumb(m_scroll[tab],last),1);
        thumb->SetClass("is-hover",m_hover==ScrollBar||m_pressed==ScrollBar);
    }

    auto* selected=RmlSelected(tab);
    const bool friendTab=tab==TAB_FRIEND,chatTab=tab==TAB_CHATROOM;
    const bool hasRoomDialog=g_itMGR.IsDlgOpened(DLG_TYPE_CHATROOM);
    LunaRmlCommunity::Show(v.Get("empty"),count==0);
    Text(v.Get("empty"),friendTab?"No friends yet.":chatTab?"No chat rooms.":"No mail.");
    for(int row=0;row<Rows;++row)
    {
        auto* item=RmlItem(tab,m_scroll[tab]+row);
        auto* bg=v.Get(Id("row_",row));auto* name=v.Get(Id("name_",row));
        auto* meta=v.Get(Id("meta_",row));auto* dot=v.Get(Id("dot_",row));
        LunaRmlCommunity::Show(bg,item!=nullptr);
        LunaRmlCommunity::Show(name,item!=nullptr);
        LunaRmlCommunity::Show(meta,item&&!friendTab);
        LunaRmlCommunity::Show(dot,item&&friendTab);
        if(!item) continue;
        const Box box=Row(row);
        const bool chosen=item==selected;
        Place(bg,box,1);
        bg->SetClass("is-selected",chosen);
        bg->SetClass("is-hover",m_hover==RowFirst+row);
        name->SetClass("is-selected",chosen);
        if(friendTab)
        {
            CFriendListItem* f=static_cast<CFriendListItem*>(item);
            Place(dot,{box.x+11,box.y+13,10,10});
            dot->SetClass("online",IsFriendOnline(f));
            Place(name,{box.x+30,box.y+9,box.w-40,19});
            Text(name,Escape(f->GetName()));
        }
        else
        {
            Place(name,{box.x+10,box.y+3,box.w-20,18});
            Place(meta,{box.x+10,box.y+20,box.w-20,14});
            if(chatTab)
            {
                CChatRoomListItem* room=static_cast<CChatRoomListItem*>(item);
                Text(name,Escape(room->GetTitle()));
                Text(meta,std::to_string(room->GetUserCount())+
                    (room->GetUserCount()==1?" player":" players"));
            }
            else
            {
                CMailBoxListItem* mail=static_cast<CMailBoxListItem*>(item);
                Text(name,Escape(mail->GetSender()));
                const SYSTEMTIME& time=mail->GetReceiveTime();
                Text(meta,TwoDigits(time.wDay)+"/"+TwoDigits(time.wMonth)+"/"+
                    std::to_string(time.wYear)+"  "+TwoDigits(time.wHour)+":"+TwoDigits(time.wMinute));
            }
        }
    }
    auto* primary=v.Get("primary");auto* secondary=v.Get("secondary");auto* tertiary=v.Get("tertiary");
    Text(primary,friendTab?"Add Friend":chatTab?"Create Room":"Read Mail");
    Text(secondary,friendTab?"Remove":"Join Room");
    Text(tertiary,friendTab&&selected&&!IsFriendOnline(static_cast<CFriendListItem*>(selected))?"Open":"Message");
    secondary->SetClass("danger",friendTab);
    LunaRmlCommunity::Show(secondary,friendTab||chatTab);
    LunaRmlCommunity::Show(tertiary,friendTab);
    const bool allowed=RmlAllowed(tab,false);
    Button(primary,Primary(visibleTab),PrimaryAction,m_hover,m_pressed,false,
        allowed&&(friendTab||(chatTab?!hasRoomDialog:selected!=nullptr)));
    Button(secondary,Secondary(visibleTab),SecondaryAction,m_hover,m_pressed,false,
        allowed&&selected&&(friendTab||(chatTab&&!hasRoomDialog)));
    Button(tertiary,Tertiary,TertiaryAction,m_hover,m_pressed,false,allowed&&friendTab&&selected);

    if(!::flushSprite()||!LunaRmlDx9::RenderContext(v.context,sw,sh))
    {
        LunaRmlCommunity::SetError("DX9 community render failed.");
        RmlRestore();ReportRmlFailure();return false;
    }
    LunaRmlCommunity::SetError("");
    m_rmlLastWarning.clear();
    return true;
}

int CCommDlg::RmlHit(POINT mouse)
{
    using namespace LunaRmlCommunity;
    const POINT pos=GetPosition();
    const int tab=RmlTab(),hit=Action(TAB_FRIEND-tab,mouse.x-pos.x,mouse.y-pos.y);
    if(hit>=RowFirst&&hit<RowFirst+Rows)
        return RmlItem(tab,m_scroll[tab]+hit-RowFirst)?hit:None;
    if(hit==ScrollUp&&m_scroll[tab]<=0) return None;
    if(hit==ScrollDown&&m_scroll[tab]>=Last(RmlCount(tab))) return None;
    if(hit==ScrollBar&&Last(RmlCount(tab))==0) return None;
    if(hit==PrimaryAction||hit==SecondaryAction||hit==TertiaryAction)
    {
        if(!RmlAllowed(tab,false)) return None;
        if(tab==TAB_CHATROOM&&g_itMGR.IsDlgOpened(DLG_TYPE_CHATROOM)) return None;
        if(!(hit==PrimaryAction&&(tab==TAB_FRIEND||tab==TAB_CHATROOM))&&!RmlSelected(tab)) return None;
    }
    return hit;
}
void CCommDlg::RmlDragScroll(int tab,int y)
{
    using namespace LunaRmlCommunity;
    const int last=Last(RmlCount(tab));
    RmlScroll(tab,DragValue(Thumb(m_scroll[tab],last),y,m_scrollGrab,last));
}

unsigned CCommDlg::RmlProcess(UINT msg,WPARAM wParam,LPARAM lParam)
{
    using namespace LunaRmlCommunity;
    switch(msg)
    {
    case WM_MOUSEMOVE:case WM_LBUTTONDOWN:case WM_LBUTTONUP:case WM_LBUTTONDBLCLK:
    case WM_RBUTTONDOWN:case WM_RBUTTONUP:case WM_RBUTTONDBLCLK:
    case WM_MBUTTONDOWN:case WM_MBUTTONUP:case WM_MBUTTONDBLCLK:case WM_MOUSEWHEEL:break;
    default:return 0;
    }
    POINT mouse={static_cast<short>(LOWORD(lParam)),static_cast<short>(HIWORD(lParam))};
    if(msg==WM_MOUSEWHEEL&&(!g_pCApp||!ScreenToClient(g_pCApp->GetHWND(),&mouse))) return 0;
    const int tab=RmlTab();
    RmlScroll(tab,m_scroll[tab]);
    const bool inside=IsInside(mouse.x,mouse.y);
    const bool captured=m_pressed==Drag||m_pressed==ScrollBar;
    if(!inside&&!captured)
    { if(msg==WM_LBUTTONUP) {m_pressed=None;m_pressedTab=-1;m_pressedKey=0;}return 0; }
    const POINT pos=GetPosition();
    const int x=mouse.x-pos.x,y=mouse.y-pos.y,hit=inside?RmlHit(mouse):None;
    m_hover=hit;
    if(msg==WM_MOUSEWHEEL&&inside&&Inside(ListArea,x,y))
    {
        m_wheel+=static_cast<short>(HIWORD(wParam));
        RmlScroll(tab,m_scroll[tab]-m_wheel/WHEEL_DELTA);
        m_wheel%=WHEEL_DELTA;
    }
    else if(msg==WM_LBUTTONDOWN&&inside)
    {
        m_pressed=hit;m_pressedTab=tab;m_pressedKey=0;
        if(hit==Drag) m_dragOffset={x,y};
        else if(hit==ScrollBar)
        {
            const Box thumb=Thumb(m_scroll[tab],Last(RmlCount(tab)));
            m_scrollGrab=Inside(thumb,x,y)?y-thumb.y:thumb.h/2;
            RmlDragScroll(tab,y);
        }
        else if(hit>=RowFirst&&hit<RowFirst+Rows)
            m_pressedKey=RmlKey(tab,RmlItem(tab,m_scroll[tab]+hit-RowFirst));
        else if(hit==PrimaryAction||hit==SecondaryAction||hit==TertiaryAction)
            m_pressedKey=RmlKey(tab,RmlSelected(tab));
    }
    else if(msg==WM_MOUSEMOVE&&captured)
    {
        if(m_pressed==Drag) RmlMove(mouse.x-m_dragOffset.x,mouse.y-m_dragOffset.y);
        else if(m_pressedTab==tab) RmlDragScroll(tab,y);
    }
    else if(msg==WM_LBUTTONDBLCLK&&inside)
    {
        m_pressed=None;m_pressedTab=-1;m_pressedKey=0;
        if(hit>=RowFirst&&hit<RowFirst+Rows&&RmlAllowed(tab,true))
        {
            const int index=m_scroll[tab]+hit-RowFirst;
            CWinCtrl* item=RmlItem(tab,index);
            if(item&&RmlKey(tab,item)==RmlKey(tab,RmlSelected(tab))) RmlActivate(tab,item);
            else if(item) RmlList(tab)->SetSelected(index);
        }
    }
    else if(msg==WM_LBUTTONUP)
    {
        const int pressed=m_pressed,pressedTab=m_pressedTab;
        const auto pressedKey=m_pressedKey;
        m_pressed=None;m_pressedTab=-1;m_pressedKey=0;
        if(hit==pressed&&tab==pressedTab)
        {
            if(hit==Close) Hide();
            else if(hit>=TabFirst&&hit<TabFirst+3) RmlSelectTab(TAB_FRIEND-(hit-TabFirst));
            else if(hit==ScrollUp) RmlScroll(tab,m_scroll[tab]-1);
            else if(hit==ScrollDown) RmlScroll(tab,m_scroll[tab]+1);
            else if(hit>=RowFirst&&hit<RowFirst+Rows&&RmlAllowed(tab,true))
            {
                const int index=m_scroll[tab]+hit-RowFirst;
                if(pressedKey&&pressedKey==RmlKey(tab,RmlItem(tab,index)))
                    RmlList(tab)->SetSelected(index);
            }
            else if((hit==PrimaryAction||hit==SecondaryAction||hit==TertiaryAction)&&RmlAllowed(tab,true))
            {
                if(hit==PrimaryAction&&tab==TAB_FRIEND) OnLButtonUp(IID_BTN_ADDFRIEND,wParam,lParam);
                else if(hit==PrimaryAction&&tab==TAB_CHATROOM) OnLButtonUp(IID_BTN_CREATECHATROOM,wParam,lParam);
                else
                {
                    CWinCtrl* item=RmlSelected(tab);
                    if(pressedKey&&pressedKey==RmlKey(tab,item))
                    {
                        if(tab==TAB_FRIEND&&hit==SecondaryAction)
                            OnLButtonUp(IID_BTN_REMOVEFRIEND,wParam,lParam);
                        else RmlActivate(tab,item);
                    }
                }
            }
        }
    }
    return msg;
}
void CCommDlg::RmlUpdate(POINT mouse)
{
    using namespace LunaRmlCommunity;
    const int tab=RmlTab();
    RmlScroll(tab,m_scroll[tab]);
    const bool active=g_pCApp&&g_pCApp->IsActive();
    if(!active||!(GetAsyncKeyState(VK_LBUTTON)&0x8000))
    { m_pressed=None;m_pressedTab=-1;m_pressedKey=0; }
    if(active&&m_pressed==Drag) RmlMove(mouse.x-m_dragOffset.x,mouse.y-m_dragOffset.y);
    if(active&&m_pressed==ScrollBar&&m_pressedTab==tab) RmlDragScroll(tab,mouse.y-GetPosition().y);
    const CTDialog* top=CTDialog::GetProcessMouseOverDialog();
    m_hover=None;
    if(active&&IsInside(mouse.x,mouse.y)&&(!top||top==this))
    {
        CTDialog::SetProcessMouseOverDialog(this);CWinCtrl::SetProcessMouseOver(true);
        m_hover=RmlHit(mouse);
    }
    // Preserve native modal commands and their safe execution order.
    if(CTCommand* command=GetTCommand())
    {
        if(command->Exec(this)) delete command;
        else if(command->IsWaitExecSucceed()) Push_Front_Cmd(command);
        else Push_Back_Cmd(command);
    }
}
void CCommDlg::ReportRmlFailure()
{
    const std::string& error=LunaRmlCommunity::LastError();
    if(error.empty()||error==m_rmlLastWarning) return;
    m_rmlLastWarning=error;
    const std::string message="[Community UI] "+error;
    g_itMGR.AppendChatMsg(message.c_str(),IT_MGR::CHAT_TYPE_SYSTEM);
}
