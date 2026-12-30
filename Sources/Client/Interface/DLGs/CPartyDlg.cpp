#include "stdafx.h"
#include ".\cpartydlg.h"
#include "CPartyMember.h"
#include "ExchangeDlg.h"
#include "../IT_MGR.h"
#include "../CToolTipMgr.h"
#include "../IO_ImageRes.h"
#include "../CTDrawImpl.h"
#include "../Command/CTCmdHotExec.h"

#include "../../Object.h"
#include "../../Game.h"
#include "../../Object.h"
#include "../../Network/CNetwork.h"
#include "../../GameData/Event/CTEventParty.h"
#include "../../GameData/CParty.h"

#include "ResourceMgr.h"
#include "TListBox.h"
#include "TEditBox.h"
#include "TabbedPane.h"
#include "JContainer.h"
#include "TScrollBar.h"
#include "TRadioBox.h"
#include "TRadioButton.h"

#include <algorithm>
#include "../RmlUi/LunaRmlSocialInput.h"
#include "../../CObjUSER.h"

const int   g_iAutoExpDecreaseTimeSpace = 10000;///클라이언트에서 파티 경험치를 얼마의 시간마다 파티레벨만큼 빼주나
///TDialog의 Left-Top에서부터의 거리

const int	g_iPartyExpGuageWidth	= 111;
const int	g_iPartyExpGuageHeight	= 9;


CPartyDlg::CPartyDlg(void)
{
	m_iGuagePartyExpIdx		= 0;
	m_iGuagePartyExpBGIdx	= 0;
}

CPartyDlg::~CPartyDlg(void)
{
	ClearMemberList();
}


/// 방장은 맨위로 ,, 나머지는 그대로
void CPartyDlg::ResetMemberPositions()
{
    if(m_social.active)
    {
        int i=0;
        for(auto* member:m_listPartyMember)
        {
            const int row=i++-m_partyFirst;
            POINT p={-10000,-10000};
            if(row>=0&&row<m_partyRows){const auto b=LunaRmlSocial::PartyRow(row);p={m_sPosition.x+b.x,m_sPosition.y+b.y};}
            member->SetModernPosition(p,true);
        }
        return;
    }
	POINT pt = { m_sPosition.x + 5 , m_sPosition.y + m_iHeight + 5 };
	POINT ptMember = pt;
	LIST_PARTY_MEMBER_ITER iter;

	int iCount = 0;
	
	for( iter = m_listPartyMember.begin(); iter != m_listPartyMember.end(); ++iter, ++iCount )
	{
		ptMember.y  = pt.y + iCount * 45;
		(*iter)->SetModernPosition(ptMember,false);
	}
}

unsigned int CPartyDlg::Process(UINT uiMsg,WPARAM wParam,LPARAM lParam)
{
	if(!IsVision())return 0;
    if(m_social.active)
    {
        if(LunaRmlSocial::CanUse(LunaRmlSocial::Party))return ProcessModern(uiMsg,wParam,lParam);
        RestoreModern();
    }

	if( uiMsg == WM_LBUTTONDOWN )
	{
		CPartyMember* pMember = NULL;
		LIST_PARTY_MEMBER_ITER iter,iter2;
		for( iter = m_listPartyMember.begin(); iter != m_listPartyMember.end(); ++iter )
		{
			if( (*iter)->Process( uiMsg, wParam, lParam ))
			{
				pMember = *iter;
				for( iter2 = m_listPartyMember.begin(); iter2 != m_listPartyMember.end(); ++iter2 )
				{
					if( pMember == *iter2 )
						(*iter2)->SetSelected( true );
					else
						(*iter2)->SetSelected( false );
				}
				return uiMsg;
			}
		}
	}

	unsigned iProcID =  0;
	if( iProcID = CTDialog::Process( uiMsg,wParam, lParam ) )
	{
		switch(uiMsg)
		{
		case WM_LBUTTONUP:
			OnLButtonUp( iProcID );
			break;
		default:
			break;
		}
		return uiMsg;
	}
	else
	{
	}
	return 0;
}

void	CPartyDlg::OnLButtonUp( unsigned iProcID )
{

	if(!g_pAVATAR||!CParty::GetInstance().HasParty())return;
    if(iProcID==IID_BTN_ENTRUST&&!CanManage(true))return;
    if(iProcID==IID_BTN_BAN&&!CanManage(false))return;
    switch(iProcID)
    {
	case IID_BTN_OPTION:
		if( CTDialog* pDlg = g_itMGR.FindDlg( DLG_TYPE_PARTYOPTION ) )
		{
			const bool modern=LunaRmlSocial::CanUse(LunaRmlSocial::Settings);
            const int width=modern?LunaRmlSocial::SettingsW:pDlg->GetWidth();
            const int height=modern?LunaRmlSocial::SettingsH:pDlg->GetHeight();
            int x=m_sPosition.x-width-6;
            if(x<0)x=m_sPosition.x+m_iWidth+6;
            POINT pt={LunaRmlSocial::Clamp(x,0,int(::getScreenWidth())-width),
                LunaRmlSocial::Clamp(m_sPosition.y,0,int(::getScreenHeight())-height)};
            pDlg->MoveWindow(pt);
		}
		g_itMGR.OpenDialog( DLG_TYPE_PARTYOPTION );
		break;
	case IID_BTN_ENTRUST:
		{
			if( CPartyMember* pMember = GetSelectedMember())
			{
				//자기자신은 안되지
				if( pMember->GetObjectTag() == g_pAVATAR->GetUniqueTag() )
					break;
				if( pMember->GetObjSvrIdx() <= 0 )
					break;
				CTCmdSendPacketPartyReq* pCmd = new CTCmdSendPacketPartyReq( PARTY_REQ_CHANGE_OWNER, pMember->GetObjSvrIdx() );
				sprintf(g_MsgBuf,FORMAT_STR_PARTY_QUERY_ENTRUST,pMember->GetName());
				g_itMGR.OpenMsgBox(g_MsgBuf, CMsgBox::BT_OK | CMsgBox::BT_CANCEL, true, 0 ,pCmd, NULL );

			}
			break;
		}
	case IID_BTN_CLOSE:
	case IID_BTN_LEAVE:
		{
			CTMacroCommand* pMacroCmd = new CTMacroCommand;

			CTCmdSendPacketPartyReq*	pSubCmd1 = new CTCmdSendPacketPartyReq(PARTY_REQ_LEFT, g_pObjMGR->Get_ServerObjectIndex(g_pAVATAR->Get_INDEX() ) );
			CTCmdLeaveParty*			pSubCmd2 = new CTCmdLeaveParty;

			pMacroCmd->AddSubCommand( pSubCmd1 );
			pMacroCmd->AddSubCommand( pSubCmd2 );

			g_itMGR.OpenMsgBox( STR_PARTY_QUERY_LEAVE,CMsgBox::BT_OK | CMsgBox::BT_CANCEL, true, 0 ,pMacroCmd, NULL );
		}
		break;
	case IID_BTN_BAN:
		{
			if( CPartyMember* pMember = GetSelectedMember())
			{
				//자기자신은 안되지
				if( pMember->GetObjectTag()  == g_pAVATAR->GetUniqueTag() )
					break;

				CTCmdSendPacketPartyReq* pCmd = new CTCmdSendPacketPartyReq( PARTY_REQ_BAN, pMember->GetObjectTag() );
				sprintf(g_MsgBuf,FORMAT_STR_PARTY_QUERY_BAN,pMember->GetName());
				g_itMGR.OpenMsgBox(g_MsgBuf, CMsgBox::BT_OK | CMsgBox::BT_CANCEL, true, 0 ,pCmd, NULL );
			}
			break;
		}
	default:
		break;
	}
}

WORD	CPartyDlg::GetSelectedMemberSvrIdx()
{
	LIST_PARTY_MEMBER_ITER iter;
	for( iter = m_listPartyMember.begin(); iter != m_listPartyMember.end();  ++iter)
	{
		if( (*iter)->IsSelected() )
			return (*iter)->GetObjSvrIdx();
	}
	return 0;
}
DWORD  CPartyDlg::GetSelectedMemberUserTag()
{
	LIST_PARTY_MEMBER_ITER iter;
	for( iter = m_listPartyMember.begin(); iter != m_listPartyMember.end();  ++iter)
	{
		if( (*iter)->IsSelected() )
			return (*iter)->GetObjectTag();
	}
	return 0;
}

CPartyMember* CPartyDlg::GetSelectedMember()
{
	LIST_PARTY_MEMBER_ITER iter;
	for( iter = m_listPartyMember.begin(); iter != m_listPartyMember.end();  ++iter)
	{
		if( (*iter)->IsSelected() )
			return (*iter);
	}
	return NULL;
}
CPartyMember* CPartyDlg::FindMember( WORD wObjSvrIdx )
{
	LIST_PARTY_MEMBER_ITER iter;
	for( iter = m_listPartyMember.begin(); iter != m_listPartyMember.end();  ++iter)
	{
		if( (*iter)->GetObjSvrIdx() == wObjSvrIdx )
			return *iter;
	}
	return NULL;
}

void	CPartyDlg::ClearMemberList()
{
	LIST_PARTY_MEMBER_ITER iter;
	for( iter = m_listPartyMember.begin(); iter != m_listPartyMember.end();  )
	{
		delete *iter;
		iter = m_listPartyMember.erase( iter );
	}
}



void CPartyDlg::Show()
{
	
	m_iGuagePartyExpIdx		= CResourceMgr::GetInstance()->GetImageNID( IMAGE_RES_UI, "UI18_GUAGE_PARTYLEVEL");
	m_iGuagePartyExpBGIdx	= CResourceMgr::GetInstance()->GetImageNID( IMAGE_RES_UI, "UI18_GUAGE_PARTYLEVEL_BASE");

	CTDialog::Show();
    LunaRmlSocial::View view;
    if(LunaRmlSocial::Ensure(LunaRmlSocial::Party,::getScreenWidth(),::getScreenHeight(),view))SyncModern();
}

void CPartyDlg::Hide()
{
    RestoreModern();
	CTDialog::Hide();
}

void CPartyDlg::Draw()
{
	if( !IsVision() )
		return;

	if(DrawModern())return;
    CTDialog::Draw();

	CParty& Party = CParty::GetInstance();
	for_each( m_listPartyMember.begin(), m_listPartyMember.end(), std::mem_fn( &CPartyMember::Draw) );

	///파티레벨, 파티 경험치
	D3DXMATRIX mat;	
	D3DXMatrixTranslation( &mat, (float)m_sPosition.x, (float)m_sPosition.y, 0.0f);
	::setTransformSprite( mat );

	drawFont( g_GameDATA.m_hFONT[ FONT_NORMAL_BOLD ], true, 35,  7, g_dwBLACK, STR_PARTY );
	//drawFont( g_GameDATA.m_hFONT[ FONT_NORMAL ], true, 17, 34, g_dwWHITE, CStr::Printf("%s %d", STR_PARTYLEVEL, Party.GetLevel() ));
	drawFont( g_GameDATA.m_hFONT[ FONT_NORMAL ], true, 11, 32, g_dwWHITE, CStr::Printf("%s %d", STR_PARTYLEVEL, Party.GetLevel() ));

	///경험치
	short nWidth = 0;
	
	int iPartyExpMax = Party.GetMaxExp();
	int iPartyExp	 = Party.GetCurrExp();

	if( iPartyExpMax <= 0 )///Devide By Zero
		iPartyExpMax = 1;

	if ( iPartyExp < 0 ) 
		iPartyExp = 0;

	nWidth = ( g_iPartyExpGuageWidth * iPartyExp)/ iPartyExpMax;

	g_DrawImpl.Draw( m_sPosition.x + 96, m_sPosition.y + 34, IMAGE_RES_UI, m_iGuagePartyExpBGIdx );
	g_DrawImpl.Draw( m_sPosition.x + 96, m_sPosition.y + 34, nWidth, IMAGE_RES_UI,  m_iGuagePartyExpIdx );
	
	///
	float fExp = iPartyExp * 100 / (float)iPartyExpMax;

	RECT rcDraw = { 0,0,g_iPartyExpGuageWidth,g_iPartyExpGuageHeight + 5};

	::drawFont( g_GameDATA.m_hFONT[ FONT_NORMAL ], true, &rcDraw, g_dwWHITE, DT_CENTER,
		CStr::Printf( "%2.1f%%", fExp  ) );		
}


void CPartyDlg::Update( POINT ptMouse )
{
	if( !IsVision() )
		return ;

	static DWORD s_dwPrevTime = g_GameDATA.GetGameTime();
	//DWORD	dwCurrTime        = g_GameDATA.GetGameTime();


	if(m_social.active)
    {
        if(LunaRmlSocial::CanUse(LunaRmlSocial::Party))
        {
            SyncModern();UpdateModern(ptMouse);
            if(!IsVision())return;
            for(auto* member:m_listPartyMember)member->Update(ptMouse);
            return;
        }
        RestoreModern();
    }
    CTDialog::Update(ptMouse);

	for_each( m_listPartyMember.begin(), m_listPartyMember.end(), std::bind( std::mem_fn( &CPartyMember::Update), std::placeholders::_1, ptMouse ));

	CTDialog* pDlg = CTDialog::GetProcessMouseOverDialog();
	if( pDlg && pDlg != this )
		return ;


	CWinCtrl* pCtrl;
	pCtrl = Find( IID_BTN_LEAVE );
	if( pCtrl && pCtrl->IsInside( ptMouse.x, ptMouse.y ) )
	{
		CToolTipMgr::GetInstance().RegToolTip( pCtrl->GetPosition().x - 20, pCtrl->GetPosition().y - 20 , TT_PARTY_LEAVE );
		return;
	}


	pCtrl = Find( IID_BTN_OPTION );
	if( pCtrl && pCtrl->IsInside( ptMouse.x, ptMouse.y ) )
	{
		CToolTipMgr::GetInstance().RegToolTip( pCtrl->GetPosition().x - 20, pCtrl->GetPosition().y - 20, STR_OPTION );
		return;
	}


	pCtrl = Find( IID_BTN_ENTRUST );
	if( pCtrl && pCtrl->IsVision() && pCtrl->IsInside( ptMouse.x, ptMouse.y ) )
	{
		CToolTipMgr::GetInstance().RegToolTip( pCtrl->GetPosition().x - 20, pCtrl->GetPosition().y - 20, TT_PARTY_ENTRUST );
		return;
	}

	pCtrl = Find( IID_BTN_BAN );
	if( pCtrl && pCtrl->IsVision() && pCtrl->IsInside( ptMouse.x, ptMouse.y ) )
	{
		CToolTipMgr::GetInstance().RegToolTip( pCtrl->GetPosition().x - 20, pCtrl->GetPosition().y - 20, TT_PARTY_BAN );
		return;
	}

}



void CPartyDlg::MoveWindow( POINT pt )
{
	CTDialog::MoveWindow( pt );
	ResetMemberPositions();
}


void CPartyDlg::Update( CObservable* pObservable, CTObject* pObj )
{
	assert( pObservable );
	assert( pObj );
	if( pObj == NULL )
		return;

	if( strcmp( pObj->toString(), "Party" ) )
	{
		assert( 0 && "Event Type is Invalid @PartyDlg" );	
		return;
	}

	CTEventParty* pEvent = (CTEventParty*)pObj;
	CParty& Party = CParty::GetInstance();
	int iObjSvrIdx = pEvent->GetObjSvrIdx();
	switch( pEvent->GetID() )
	{
	case CTEventParty::EID_MEMBER_DISCONNECTED:
		{
			LIST_PARTY_MEMBER_ITER iter;
			//CPartyMember* pMember = NULL;
			for( iter = m_listPartyMember.begin(); iter != m_listPartyMember.end(); ++iter )
			{
				if( (*iter)->GetObjectTag() == pEvent->GetObjectTag() )
				{
					(*iter)->SetObjSvrIdx( iObjSvrIdx );
					break;
				}
			}
			break;
		}
	case CTEventParty::EID_JOIN_MEMBER:
		{
			CPartyMember* pMember = new CPartyMember( pEvent->GetObjectTag(), pEvent->GetObjSvrIdx(), pEvent->GetName() );
			m_listPartyMember.push_back( pMember );
			ResetMemberPositions();

			g_itMGR.AppendChatMsg( CStr::Printf(FORMAT_STR_PARTY_JOIN, pEvent->GetName() ), IT_MGR::CHAT_TYPE_SYSTEM );
			break;
		}
	case CTEventParty::EID_LEAVE_MEMBER:
		{
			LIST_PARTY_MEMBER_ITER iter;
			CPartyMember* pMember = NULL;
			for( iter = m_listPartyMember.begin(); iter != m_listPartyMember.end(); ++iter )
			{
				if( (*iter)->GetObjectTag() == pEvent->GetObjectTag() )
				{
					pMember = *iter;
					m_listPartyMember.erase( iter );
					
					g_itMGR.AppendChatMsg( 
						CStr::Printf( FORMAT_STR_PARTY_LEAVE, pMember->GetName() ), 
						IT_MGR::CHAT_TYPE_SYSTEM);

					delete pMember;
					ResetMemberPositions();

					break;
				}
			}
			break;
		}
	case CTEventParty::EID_CHANGE_LEADER:
		{
			CWinCtrl* pCtrl = NULL;

			LIST_PARTY_MEMBER_ITER iter;
			
			CPartyMember* pMember = NULL;
			for( iter = m_listPartyMember.begin(); iter != m_listPartyMember.end(); ++iter )
			{
				pMember = *iter;
				if( pMember->GetObjectTag() == Party.GetLeaderObjectTAG() )
				{
					m_listPartyMember.erase( iter );
					m_listPartyMember.push_front( pMember );

					if( Party.IsPartyLeader() )
					{
						ShowChild(IID_BTN_ENTRUST);
						ShowChild(IID_BTN_BAN);
						g_itMGR.AppendChatMsg( STR_PARTY_ENTRUSTED_LEADER, IT_MGR::CHAT_TYPE_SYSTEM );
					}
					else
					{
						HideChild(IID_BTN_ENTRUST);
						HideChild(IID_BTN_BAN);
						g_itMGR.AppendChatMsg( CStr::Printf(FORMAT_STR_PARTY_CHANGE_LEADER,pMember->GetName()), IT_MGR::CHAT_TYPE_SYSTEM );
					}
					break;
				}
			}
			
			ResetMemberPositions();
			
			break;
		}
	case  CTEventParty::EID_BAN_MEMBER:
		{
			LIST_PARTY_MEMBER_ITER iter;
			CPartyMember* pMember = NULL;
			for( iter = m_listPartyMember.begin(); iter != m_listPartyMember.end(); ++iter )
			{
				if( (*iter)->GetObjectTag() == pEvent->GetObjectTag() )
				{
					pMember = *iter;
					m_listPartyMember.erase( iter );
					
					g_itMGR.AppendChatMsg( CStr::Printf(FORMAT_STR_PARTY_BANNED,pMember->GetName()), IT_MGR::CHAT_TYPE_SYSTEM );

					delete pMember;
					ResetMemberPositions();
					break;
				}
			}
			break;
		}
	case CTEventParty::EID_CLEAR:
		{
			LIST_PARTY_MEMBER_ITER iter;
			CPartyMember* pMember = NULL;
			for( iter = m_listPartyMember.begin(); iter != m_listPartyMember.end(); )
			{
				pMember = *iter;
				iter = m_listPartyMember.erase( iter );
				delete pMember;
			}

			Hide();
            g_itMGR.CloseDialog(DLG_TYPE_PARTYOPTION);
			ClearMemberList();
			g_itMGR.DelDialogIcon( GetDialogType() );

			break;
		}
	case CTEventParty::EID_CHANGE_OBJECT_SERVERINDEX:
		{
			LIST_PARTY_MEMBER_ITER iter;
			for( iter = m_listPartyMember.begin(); iter != m_listPartyMember.end(); ++iter )
			{
				if( (*iter)->GetObjectTag() == pEvent->GetObjectTag() )
				{
					(*iter)->SetObjSvrIdx( pEvent->GetObjSvrIdx() );
					break;
				}
			}
			break;
		}
	case CTEventParty::EID_INIT:
        m_partyFirst=0;m_social.ResetInput();
		ClearMemberList();
		Show();
		break;
	default:
		break;
	}
}



CPartyMember* CPartyDlg::VisibleMember(int row)
{
    if(row<0||row>=m_partyRows)return nullptr;
    int i=0;
    for(auto* member:m_listPartyMember)if(i++==m_partyFirst+row)return member;
    return nullptr;
}

bool CPartyDlg::CanManage(bool promote)
{
    auto* selected=GetSelectedMember();
    if(!g_pAVATAR||!CParty::GetInstance().HasParty()||!CParty::GetInstance().IsPartyLeader()||
        !selected||selected->GetObjectTag()==g_pAVATAR->GetUniqueTag())return false;
    return !promote||selected->GetObjSvrIdx()>0;
}

void CPartyDlg::SyncModern()
{
    using namespace LunaRmlSocial;
    const int count=(int)m_listPartyMember.size();
    m_partyRows=PartyVisible(count,::getScreenHeight());
    m_partyFirst=Clamp(m_partyFirst,0,count-m_partyRows);
    Apply(*this,m_social,PartyW,PartyHeight(m_partyRows));
    ResetMemberPositions();
}

void CPartyDlg::RestoreModern()
{
    if(!m_social.active)return;
    LunaRmlSocial::Restore(*this,m_social);
    ResetMemberPositions();
}

bool CPartyDlg::DrawModern()
{
    using namespace LunaRmlSocial;
    View view;
    if(!g_pAVATAR||!LunaRmlSocial::Ensure(Party,::getScreenWidth(),::getScreenHeight(),view))
    {RestoreModern();return false;}
    SyncModern();
    auto& party=CParty::GetInstance();
    const POINT pos=GetPosition();
    Panel(view,pos.x,pos.y,GetWidth(),GetHeight());
    Text(view.Get("party_level"),"Party level "+std::to_string(party.GetLevel()));
    const int count=(int)m_listPartyMember.size();
    Text(view.Get("party_count"),std::to_string(count)+" member"+(count==1?"":"s"));
    const int exp=party.GetCurrExp(),maxExp=party.GetMaxExp();
    const int fill=Fill(exp,maxExp,203);
    Px(view.Get("exp_fill"),"width",fill);
    LunaRmlSocial::Show(view.Get("exp_fill"),fill>0);
    const int tenths=maxExp>0?int(1000LL*Clamp(exp,0,maxExp)/maxExp):0;
    Text(view.Get("exp_text"),std::to_string(tenths/10)+"."+std::to_string(tenths%10)+"%");
    Button(view.Get("options"),PartyOptions,Options,m_social);
    Button(view.Get("prev"),PartyPrev,Prev,m_social,m_partyFirst>0);
    Button(view.Get("next"),PartyNext,Next,m_social,m_partyFirst+m_partyRows<count);
    const bool pages=count>m_partyRows;
    LunaRmlSocial::Show(view.Get("prev"),pages);LunaRmlSocial::Show(view.Get("next"),pages);
    LunaRmlSocial::Show(view.Get("empty"),count==0);
    for(int i=0;i<PartyRows;++i)
    {
        auto* member=VisibleMember(i);
        if(!member){Row(view,i,false,"",false,false,false,0,0,0,"");continue;}
        auto* avatar=member->GetLiveAvatar();
        bool leader=party.GetLeaderObjectTAG()==member->GetObjectTag();
        const int buffs=member->GetBuffCount();
        Row(view,i,true,Escape(member->GetName())+(leader?" (Leader)":""),leader,member->IsSelected(),avatar!=nullptr,
            avatar?avatar->Get_HP():0,avatar?avatar->Get_MaxHP():0,buffs,member->GetObjSvrIdx()?"Out of range":"Offline");
        if(buffs>MemberBuffs)
            Text(view.Get(Id("buff_more_",i)),std::to_string(member->GetBuffPage()+1)+"/"+std::to_string((buffs+MemberBuffs-2)/(MemberBuffs-1)));
    }
    Button(view.Get("promote"),PartyPromote(GetHeight()),Promote,m_social,CanManage(true));
    Button(view.Get("kick"),PartyKick(GetHeight()),Kick,m_social,CanManage(false));
    Button(view.Get("leave"),PartyLeave(GetHeight()),Leave,m_social,party.HasParty());
    if(!Render(view)){RestoreModern();return false;}
    // Existing game status icons and their native tooltip data render over the Rml shell.
    for(int i=0;i<m_partyRows;++i)if(auto* member=VisibleMember(i))member->DrawModernEffects();
    return true;
}

unsigned CPartyDlg::ProcessModern(UINT msg,WPARAM wp,LPARAM lp)
{
    using namespace LunaRmlSocial;
    POINT mouse;
    if(!MouseMessage(msg)||!MousePoint(msg,lp,mouse))return 0;
    const bool inside=IsInside(mouse.x,mouse.y);const POINT pos=GetPosition();
    const int action=inside?PartyAction(mouse.x-pos.x,mouse.y-pos.y,GetHeight(),m_partyRows):None;
    if(DragMessage(*this,m_social,msg,wp,mouse))return msg;
    if(msg==WM_MOUSEWHEEL&&inside)
    {
        const int count=(int)m_listPartyMember.size();
        m_partyFirst=Clamp(m_partyFirst-(static_cast<short>(HIWORD(wp))>0?1:-1),0,count-m_partyRows);
        ResetMemberPositions();return msg;
    }
    if(msg==WM_LBUTTONDOWN)
    {
        m_social.pressed=None;
        if(!inside)return 0;
        if(action>=MemberFirst)
        {
            const int row=action-MemberFirst;
            if(auto* member=VisibleMember(row))
            {
                const auto box=PartyRow(row);
                if(member->GetBuffCount()>MemberBuffs&&mouse.x-pos.x>=box.x+249&&mouse.y-pos.y>=box.y+24)
                    member->CycleBuffPage();
                else if(member->Process(msg,wp,lp))
                    for(auto* entry:m_listPartyMember)entry->SetSelected(entry==member);
            }
            return msg;
        }
        BeginClick(*this,m_social,action,mouse);
        if(auto* picked=GetSelectedMember())m_pressedMember=picked->GetObjectTag();else m_pressedMember=0;
        return msg;
    }
    if(msg==WM_LBUTTONUP)
    {
        const int pressed=m_social.pressed;m_social.pressed=None;
        if(inside&&pressed==action)
        {
            if(action==Options)OnLButtonUp(IID_BTN_OPTION);
            else if(action==Leave)OnLButtonUp(IID_BTN_LEAVE);
            else if(action==Prev||action==Next)
            {
                m_partyFirst=Clamp(m_partyFirst+(action==Next?1:-1),0,int(m_listPartyMember.size())-m_partyRows);
                ResetMemberPositions();
            }
            else if(action==Promote||action==Kick)
            {
                auto* member=GetSelectedMember();
                if(member&&member->GetObjectTag()==m_pressedMember&&CanManage(action==Promote))
                    OnLButtonUp(action==Promote?IID_BTN_ENTRUST:IID_BTN_BAN);
            }
        }
        return inside||pressed!=None?msg:0;
    }
    return inside?msg:0;
}

void CPartyDlg::UpdateModern(POINT mouse)
{
    using namespace LunaRmlSocial;
    UpdatePointer(*this,m_social,mouse);
    if(m_social.over){const POINT pos=GetPosition();m_social.hover=PartyAction(mouse.x-pos.x,mouse.y-pos.y,GetHeight(),m_partyRows);}
    Commands(*this);
}
