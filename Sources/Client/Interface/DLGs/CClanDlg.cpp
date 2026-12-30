#include "stdafx.h"
#include ".\cclandlg.h"
#include "../../Game.h"
#include "../CTDrawImpl.h"
#include "../IO_ImageRes.h"
#include "../it_mgr.h"
#include "../TypeResource.h"
#include "../../GameData/Event/CTEventClan.h"
#include "../../GameData/CClan.h"
#include "subclass/ClanMemberItem.h"
#include "subclass/CClanSkillListItem.h"
#include "../icon/ciconskillclan.h"
#include "../GameCommon/StringManager.h"
#include "../Network/CNetwork.h"
#include "../JCommandState.h"
#include "../Command/UICommand.h"
#include "../../IO_Terrain.h"
#include "../ClanMarkTransfer.h"
#include "../../Country.h"


#include "TButton.h"
#include "TabbedPane.h"
#include "ZListBox.h"
#include "JContainer.h"
#include "ResourceMgr.h"
#include "../CClanMarkView.h"
#include "../RmlUi/LunaRmlClan.h"
#include "../RmlUi/LunaRmlClanMissionView.h"
#include "../RmlUi/LunaClanPermissionClient.h"

namespace CP=LunaClanPermissions;
static bool ClanPermission(int action)
{
    auto& clan=CClan::GetInstance();
    auto& state=LunaClanPermissionClient::State();state.SetClan((DWORD)clan.GetClanNo());
    return state.Allowed(clan.GetClass(),action);
}
#include "../RmlUi/LunaClanMissionLoad.h"
#include "../RmlUi/LunaClanStatSkillLoad.h"
#include "../CToolTipMgr.h"
#include "../../CApplication.h"
#include "../../Object.h"
#include "../../GameData/CParty.h"
#include "ChattingDLG.h"
#include "TEditBox.h"
#include "TCommand.h"
#include "../Command/CTCmdNumberInput.h"
#include "CNumberInputDlg.h"
#include "../../../Common/LunaClanDonationInventory.h"
#include <cctype>
#include "../RmlUi/LunaRmlClanStatView.h"
namespace SV=LunaRmlClanStatView;
namespace
{
    namespace MW=LunaClanMissionWire;
    std::int64_t ClanMissionOwned(const LunaClanMissions::Definition& mission)
    {
        if(!g_pAVATAR||!g_pAVATAR->GetInventory()) return 0;
        return LunaClanDonationInventory::Owned(*g_pAVATAR->GetInventory(),mission.type,mission.targetId,
            MAX_EQUIP_IDX,INVENTORY_SHOT_ITEM0);
    }
    void SendClanMissionRequest(const MW::Request& req)
    {
        if(g_pNet&&req.token) g_pNet->Send_cli_CLAN_MISSION(req.action,req.token,req.missionId,req.amount,req.cycleId);
    }
    class ClanMissionDonationCommand : public CTCmdNumberInput
    {
        int mission_=0;
        std::int64_t cycle_=0;
        std::uint32_t clan_=0,generation_=0;
    public:
        void Arm(int mission,std::int64_t cycle)
        {
            auto& cache=LunaClanMissionClient::State();
            mission_=mission;cycle_=cycle;clan_=cache.Clan();generation_=cache.Generation();
        }
        void Cancel(){mission_=0;}
        bool Exec(CTObject*) override
        {
            const int id=mission_;Cancel();
            auto& cache=LunaClanMissionClient::State();
            if(!g_pNet||!g_pAVATAR||!id||cache.Clan()!=clan_||cache.Generation()!=generation_||
               clan_!=(DWORD)CClan::GetInstance().GetClanNo()||!cache.CanDonate()||m_iNumber<=0) return true;
            const auto* def=LunaClanMissions::Definitions().Find(id);
            const auto* e=cache.Find(id);
            const DWORD now=GetTickCount();
            if(!def||!e||e->cycleId!=cycle_||e->missionType!=def->type||e->targetId!=def->targetId||
               !LunaClanMissions::Eligible(*def,CClan::GetInstance().GetLevel()))
                cache.RejectQueued(MW::MissionChanged,now);
            else if(m_iNumber>ClanMissionOwned(*def)) cache.RejectQueued(MW::Insufficient,now);
            else if(m_iNumber>e->goal-e->progress) cache.RejectQueued(MW::ExcessAmount,now);
            else if(cache.QueueDonation(id,cycle_,m_iNumber)) SendClanMissionRequest(cache.BeginQueued(now));
            return true;
        }
    };
    ClanMissionDonationCommand& DonationCommand(){static ClanMissionDonationCommand command;return command;}
    bool CanDonateMission(const LunaClanMissions::Definition& def,const MW::Entry* e)
    {
        return e&&e->missionType!=LunaClanMissions::KillMonster&&e->missionType==def.type&&
            e->targetId==def.targetId&&ClanMissionOwned(def)>0&&LunaClanMissionClient::State().CanDonate();
    }
    class ClanStatDonationCommand : public CTCmdNumberInput
    {
        int root_=0,row_=0;
        std::uint32_t clan_=0,generation_=0;
    public:
        void Arm(int root,int row)
        {
            auto& cache=LunaClanStatSkillClient::State();
            root_=root;row_=row;clan_=cache.Clan();generation_=cache.Generation();
        }
        bool Exec(CTObject*) override
        {
            auto& cache=LunaClanStatSkillClient::State();
            const int root=root_,row=row_;root_=row_=0;
            const auto* def=LunaClanStatSkills::Definitions().Find(row);
            if(!g_pNet||!g_pAVATAR||!def||cache.Clan()!=clan_||cache.Generation()!=generation_||
               clan_!=(DWORD)CClan::GetInstance().GetClanNo()||m_iNumber<=0||m_iNumber>SV::OwnedMaterial(*def))return true;
            if(cache.QueueDonation(root,row,m_iNumber))
            {
                const auto req=cache.Next(GetTickCount(),0,false);
                if(req.token)g_pNet->Send_cli_CLAN_STAT_SKILL(req.action,req.token,req.root,req.page,req.row,req.amount);
            }
            return true;
        }
    };
    ClanStatDonationCommand& StatDonationCommand(){static ClanStatDonationCommand command;return command;}
    void OpenClanStatDonation(int root)
    {
        auto& cache=LunaClanStatSkillClient::State();const auto* e=cache.Find(root);
        const auto* def=e?LunaClanStatSkills::Definitions().Find(e->row):nullptr;
        if(!def||!SV::CanContribute(root))return;
        const auto owned=SV::OwnedMaterial(*def),remaining=cache.Remaining(root,def->row);
        const auto maximum=owned<remaining?owned:remaining;
        if(maximum<=0)return;
        auto* dialog=static_cast<CNumberInputDlg*>(g_itMGR.FindDlg(DLG_TYPE_N_INPUT));
        if(!dialog||dialog->IsVision())return;
        StatDonationCommand().Arm(root,def->row);
        dialog->SetMaxNumber(maximum);dialog->SetCommand(&StatDonationCommand(),nullptr);
        g_itMGR.OpenDialog(DLG_TYPE_N_INPUT);
        auto* input=dialog->Find(CNumberInputDlg::IID_EDITBOX);
        if(input&&input->GetControlType()==CTRL_EDITBOX)static_cast<CTEditBox*>(input)->SetText("1");
    }
    void OpenClanDonation(const LunaClanMissions::Definition& def,const MW::Entry& e)
    {
        if(!CanDonateMission(def,&e)) return;
        const auto owned=ClanMissionOwned(def),remaining=e.goal-e.progress;
        const auto maximum=owned<remaining?owned:remaining;
        if(maximum<=0) return;
        auto* dialog=static_cast<CNumberInputDlg*>(g_itMGR.FindDlg(DLG_TYPE_N_INPUT));
        if(!dialog||dialog->IsVision()) return;
        DonationCommand().Arm(def.id,e.cycleId);
        // Direct 64-bit path: old generic open command casts money to int.
        dialog->SetMaxNumber(maximum);dialog->SetCommand(&DonationCommand(),nullptr);
        g_itMGR.OpenDialog(DLG_TYPE_N_INPUT);
        auto* input=dialog->Find(CNumberInputDlg::IID_EDITBOX);
        if(input&&input->GetControlType()==CTRL_EDITBOX) static_cast<CTEditBox*>(input)->SetText("1");
    }
}

CClanDlg::CClanDlg(void)
{
	m_iTab = TAB_INFO;
}

CClanDlg::~CClanDlg(void)
{
    if(m_rmlSearch) m_rmlSearch->Hide();
    if(m_rmlEdit) m_rmlEdit->Hide();
    delete m_rmlSearch; delete m_rmlEdit;
}

void CClanDlg::Draw()
{
	if( !IsVision() ) return;
    if(RmlDraw()) return;
	CTDialog::Draw();


	D3DVECTOR vCharPos = { m_sPosition.x + 238,  m_sPosition.y + 102,  0 };


	switch( m_iTab )
	{
	case TAB_INFO:		
		CClanMarkView::Draw( g_pAVATAR, vCharPos );
		DrawInfomation();	
		m_ClanMarkPreView.Draw( vCharPos );
		break;
	case TAB_MEMBER:	
		CClanMarkView::Draw( g_pAVATAR, vCharPos );		
		DrawMembers();		
		break;
	case TAB_SKILL:		
		if( !CCountry::GetSingleton().IsApplyNewVersion() )
		{
			CClanMarkView::Draw( g_pAVATAR, vCharPos );		
			DrawSkills();
		}
		break;
	case TAB_NOTICE:	
		CClanMarkView::Draw( g_pAVATAR, vCharPos );		
		DrawNotice();		
		break;
	default:
		break;
	}

	//vCharPos = { m_sPosition.x + 238,  m_sPosition.y + 102,  0 };
	//CClanMarkView::Draw( g_pAVATAR, vCharPos );

	///내가 클랜에 가입중이라면
	//g_DrawImpl.Draw( (int)m_sPosition.x + 238, (int)m_sPosition.y + 102, IMAGE_RES_CLANBACK,   CClan::GetInstance().GetMarkBack() );
	//g_DrawImpl.Draw( (int)m_sPosition.x + 238, (int)m_sPosition.y + 102, IMAGE_RES_CLANCENTER, CClan::GetInstance().GetMarkCenter() );

}
unsigned CClanDlg::Process( unsigned uiMsg, WPARAM wParam, LPARAM lParam )
{
	if( !IsVision() ) return 0;
    if(RmlPrepare()) return RmlProcess(uiMsg,wParam,lParam);
	if( unsigned uiProcID = CTDialog::Process( uiMsg, wParam, lParam ))
	{
		switch( uiMsg )
		{
		case WM_LBUTTONDOWN:
			OnLButtonDown( uiProcID, wParam , lParam );
			break;
		case WM_LBUTTONUP:
			OnLButtonUp( uiProcID, wParam, lParam );
			break;
		default:
			break;
		}
		return uiMsg;
	}
	return 0;
}

void CClanDlg::OnLButtonDown( unsigned uiProcID, WPARAM wParam, LPARAM lParam )
{
	switch( uiProcID )
	{

	case IID_BTN_TAB_INFO:
		m_iTab = TAB_INFO;
		break;
	case IID_BTN_TAB_MEMBER:
		m_iTab = TAB_MEMBER;
		break;
	case IID_BTN_TAB_SKILL:
		m_iTab = TAB_SKILL;
		break;
	case IID_BTN_TAB_NOTICE:
		m_iTab = TAB_NOTICE;
		break;
	default:
		break;
	}
}

void CClanDlg::OnLButtonUp( unsigned uiProcID, WPARAM wParam, LPARAM lParam )
{
	switch( uiProcID )
	{
	case IID_BTN_PREVIEW:
		{
			m_ClanMarkPreView.Free();
			///Mark.bmp를 로드해서 CClanMarkUserDefined에 넣는다.
			///CClanMarkTransfer::RegisterMarkToServer()와 비슷한 체크루틴이 필요하다.
			HANDLE hBmpFile = CreateFile( CClanMarkUserDefined::NewClanMarkFileName.c_str(), GENERIC_READ,FILE_SHARE_READ, NULL,OPEN_EXISTING,FILE_ATTRIBUTE_READONLY,NULL );
			if( hBmpFile == INVALID_HANDLE_VALUE )
			{
				//DWORD dwErr = GetLastError();
				//_RPTF1( _CRT_ASSERT,"CreateFile Error : Bmp File - Invalid_handle_value(%d)", dwErr );
				g_itMGR.OpenMsgBox( CStr::Printf("%s %s",STR_CLANMARK_FILE_NOTFOUND , STR_CLANMARK_HELP_HOMEPAGE) );
				return;
			}

			if( false == CClanMarkTransfer::GetSingleton().Check_BmpFile( hBmpFile, CClanMarkUserDefined::ClanMarkSize ) )
			{
				//g_itMGR.OpenMsgBox( CStr::Printf("%s %s",STR_CLANMARK_INVALID_FORMAT , STR_CLANMARK_HELP_HOMEPAGE) );			
				CloseHandle( hBmpFile );
				break;
			}

			CloseHandle( hBmpFile );
			HNODE hNode = loadTexture( CClanMarkUserDefined::NewClanMarkFileName.c_str(), CClanMarkUserDefined::NewClanMarkFileName.c_str(), 1,  0 );
			m_ClanMarkPreView.SetNode( hNode );
		}
		break;
	case IID_BTN_REGIST_CLANMARK:
		if( CClan::GetInstance().GetClanNo() )
		{
			if(  ClanPermission(CP::ChangeMark) )
			{
				//CClanMarkTransfer::GetSingleton().RegisterMarkToServer( g_pAVATAR->GetClanID(), CClanMarkUserDefined::NewClanMarkFileName.c_str() );
				CTCommand* pCmdOk = new CTCmdRegisterClanMark( g_pAVATAR->GetClanID(), CClanMarkUserDefined::NewClanMarkFileName.c_str() );
				g_itMGR.OpenMsgBox( CStr::Printf("%s %s",STR_QUERY_CHANGE_CLANMARK,STR_CLANMARK_UPDATE_ERROR), CMsgBox::BT_OK | CMsgBox::BT_CANCEL, true, 0, pCmdOk, 0 );
			}
			else
				g_itMGR.OpenMsgBox( STR_CLAN_NO_RIGHT );
		}
		break;
	case IID_BTN_CLOSE:
		Hide();
		break;
	case IID_BTN_ICONIZE:
		g_itMGR.AddDialogIcon( 	GetDialogType() );
		break;
	case IID_BTN_REGIST_NOTICE:
		{
			CClan& Clan = CClan::GetInstance();
			if( Clan.GetClanNo() )
			{
				///클랜 마스터일경우에만
				if( ClanPermission(CP::EditText) )
					g_itMGR.OpenDialog( DLG_TYPE_CLAN_NOTICE );
				else
					g_itMGR.OpenMsgBox( STR_CLAN_NO_RIGHT );
			}
		}
		break;
	case IID_BTN_DELETE_NOTICE:
		///클랜 마스터일경우에만
		break;
	case IID_BTN_WITHDRAWAL:
		{
			if( g_pTerrain->IsAgitZone() )
			{
				g_itMGR.OpenMsgBox( STR_CANT_SKILL_IN_AGIT );
				break;
			}

			CClan& Clan = CClan::GetInstance();
			if( Clan.GetClanNo() && !g_pTerrain->IsPVPZone() )
			{
				if( CClan::GetInstance().GetClass() < CClan::CLAN_MASTER )
				{
					///클랜 마스터가 아닐경우에만
					g_pNet->Send_cli_CLAN_COMMAND( GCMD_QUIT , NULL );
					CClan::GetInstance().Clear();
					g_pAVATAR->ResetClan();
				}
				else
				{
					g_itMGR.OpenMsgBox( STR_CLAN_CANT_QUIT_CLANMASTER );
				}
			}
		}
		break;
	case IID_BTN_ENTRUST:
		{
			CClan& Clan = CClan::GetInstance();
			if( Clan.GetClanNo() && !g_pTerrain->IsPVPZone() )
			{
				if( CClan::GetInstance().GetClass() >= CClan::CLAN_MASTER )
				{
					CClanMemberItem* pMember = GetSelectedMember();
					if( pMember != NULL && strcmpi( pMember->GetName(), g_pAVATAR->Get_NAME() )) 
					{
						if( pMember->GetClass() >= CClan::CLAN_COMMANDER )
						{
							CTCmdClanCommand* pCmd = new CTCmdClanCommand( GCMD_LEADER, pMember->GetName() );

							g_itMGR.OpenMsgBox( CStr::Printf( STR_CLAN_QUERY_ENTRUST, pMember->GetName() ), 
								CMsgBox::BT_OK | CMsgBox::BT_CANCEL, true, 0, pCmd );

						}
						else
						{
							g_itMGR.OpenMsgBox( STR_CLAN_CANT_ENTRUST_TO_LOW_CLASS );
						}
					}
				}
				else
				{
					g_itMGR.OpenMsgBox( STR_CLAN_NO_RIGHT );
				}
			}
		}
		break;
	case IID_BTN_BAN:
		{
			if( g_pTerrain->IsAgitZone() )
			{
				g_itMGR.OpenMsgBox( STR_CANT_SKILL_IN_AGIT );
				break;
			}
			CClan& Clan = CClan::GetInstance();
			if( Clan.GetClanNo() && !g_pTerrain->IsPVPZone() )
			{
				if( ClanPermission(CP::Kick) )
				{
					CClanMemberItem* pMember = GetSelectedMember();
					if( pMember != NULL &&  strcmpi( pMember->GetName(), g_pAVATAR->Get_NAME() ))
					{
						if(!CP::CanTarget(CClan::GetInstance().GetClass(),pMember->GetClass(),CP::Kick)) return;
                    CTCmdClanCommand* pCmd = new CTCmdClanCommand( GCMD_REMOVE, pMember->GetName() );
						g_itMGR.OpenMsgBox( CStr::Printf( STR_CLAN_QUERY_BAN, pMember->GetName() ), 
							CMsgBox::BT_OK | CMsgBox::BT_CANCEL, true, 0, pCmd );
					}
				}
				else
				{
					g_itMGR.OpenMsgBox( STR_CLAN_NO_RIGHT );
				}
			}
		}
		break;
	case IID_BTN_CLASS_UP:
		{
			CClanMemberItem* pMember = GetSelectedMember();
			if( pMember != NULL &&  strcmpi( pMember->GetName(), g_pAVATAR->Get_NAME() ) && !g_pTerrain->IsPVPZone() )
			{
				if( ClanPermission(CP::Promote) )
				{
					if( CClan::GetInstance().IsValidClassUp( pMember->GetClass() ) )
					{
						if(!CP::CanTarget(CClan::GetInstance().GetClass(),pMember->GetClass(),CP::Promote)) return;
                    CTCmdClanCommand* pCmd = new CTCmdClanCommand( GCMD_PROMOTE, pMember->GetName() );
						g_itMGR.OpenMsgBox( CStr::Printf( STR_CLAN_QUERY_PROMOTE, pMember->GetName() ), 
							CMsgBox::BT_OK | CMsgBox::BT_CANCEL, true, 0, pCmd );
					}
					else
					{
						g_itMGR.OpenMsgBox( 
							CStr::Printf( STR_CLAN_CANT_PROMOTE, CStringManager::GetSingleton().GetClanClass( pMember->GetClass() + 1 ) )
						);
					}
				}
				else
				{
					g_itMGR.OpenMsgBox( STR_CLAN_NO_RIGHT );
				}
			}
		}
		break;
	case IID_BTN_CLASS_DOWN:
		{
			CClanMemberItem* pMember = GetSelectedMember();
			if( pMember &&  strcmpi( pMember->GetName(), g_pAVATAR->Get_NAME() ) && !g_pTerrain->IsPVPZone() )
			{
				if( ClanPermission(CP::Demote) )
				{
					if( pMember->GetClass() > 0 )
					{
						if(!CP::CanTarget(CClan::GetInstance().GetClass(),pMember->GetClass(),CP::Demote)) return;
                    CTCmdClanCommand* pCmd = new CTCmdClanCommand( GCMD_DEMOTE, pMember->GetName() );
						g_itMGR.OpenMsgBox( CStr::Printf( STR_CLAN_QUERY_DEMOTE, pMember->GetName() ), 
							CMsgBox::BT_OK | CMsgBox::BT_CANCEL, true, 0, pCmd );
					}
				}
				else
				{
					g_itMGR.OpenMsgBox( STR_CLAN_NO_RIGHT );
				}
			}
		}
		break;
	case IID_BTN_REQJOIN:
		{

			CClan& Clan = CClan::GetInstance();
			
			if( Clan.GetClanNo() && !g_pTerrain->IsPVPZone() )
			{
				if( ClanPermission(CP::Invite) )
				{
					CObjAVT* pAvt = g_pObjMGR->Get_ClientCharAVT( 
						g_pObjMGR->Get_ServerObjectIndex(g_UserInputSystem.GetCurrentTarget()), 
						false 
					);

					if( pAvt )
					{
						if( Clan.IsValidJoinMember() )
							g_pNet->Send_cli_CLAN_COMMAND( GCMD_INVITE , pAvt->Get_NAME() );
						else
							g_itMGR.OpenMsgBox( STR_CLAN_CANT_MORE_JOINMEMBER );
					}
				}
				else
				{
					g_itMGR.OpenMsgBox( STR_CLAN_RESULT_CLAN_JOIN_NO_RIGHT );
				}
			}
		}
		break;
	default:
		break;
	}
}

void CClanDlg::DrawInfomation()
{
	CClan& Clan = CClan::GetInstance();
	
	if( Clan.GetClanNo() )
	{
		D3DXMATRIX mat;	
		D3DXMatrixTranslation( &mat, (float)m_sPosition.x, (float)m_sPosition.y,0.0f);
		::setTransformSprite( mat );
	//	DebugBreak();

		::drawFont( g_GameDATA.m_hFONT[ FONT_NORMAL ], true, 15, 73, g_dwBLACK, STR_CLAN_NAME);
		::drawFont( g_GameDATA.m_hFONT[ FONT_NORMAL ], true, 88, 73, g_dwWHITE, Clan.GetName());

		::drawFont( g_GameDATA.m_hFONT[ FONT_NORMAL ], true, 15, 94, g_dwBLACK, STR_CLAN_LEV);
		::drawFontf( g_GameDATA.m_hFONT[ FONT_NORMAL ], true, 88, 94, g_dwWHITE, "%d" ,Clan.GetLevel() );

		::drawFont( g_GameDATA.m_hFONT[ FONT_NORMAL ], true, 15,115, g_dwBLACK, STR_CLAN_POINT);
		::drawFontf( g_GameDATA.m_hFONT[ FONT_NORMAL ], true, 88,115, g_dwWHITE, "%d", Clan.GetPoint());		

		::drawFont( g_GameDATA.m_hFONT[ FONT_NORMAL ], true, 15, 135, g_dwBLACK, STR_CLAN_SLOGAN);

		RECT rcDraw = { 88, 135, 210, 180 };
		::drawFont( g_GameDATA.m_hFONT[ FONT_NORMAL ], true, &rcDraw, g_dwWHITE, DT_WORDBREAK,Clan.GetSlogan() );		

		::drawFont( g_GameDATA.m_hFONT[ FONT_NORMAL ], true, 15, 187, g_dwBLACK, STR_CLAN_MONEY );
		::drawFontf( g_GameDATA.m_hFONT[ FONT_NORMAL ], true, 88, 187, g_dwWHITE,"%d", Clan.GetMoney());




		::drawFont( g_GameDATA.m_hFONT[ FONT_NORMAL ], true, 15, 208, g_dwBLACK, STR_CLAN_MEMBER_COUNT);
		SetRect( &rcDraw, 88, 208, 210, 230 );
		::drawFontf( g_GameDATA.m_hFONT[ FONT_NORMAL ], true, &rcDraw, g_dwWHITE, DT_CENTER, "%d / %d", Clan.GetMemberCount(), Clan.GetMemberMaxCount() );		


		::drawFont( g_GameDATA.m_hFONT[ FONT_NORMAL ], true, 15, 229, g_dwBLACK, STR_CLANMARK_REGISTER_TIME);
		if( Clan.GetClanNo() && Clan.GetClass() >= CClan::CLAN_MASTER && g_pAVATAR->GetClanMarkBack() == 0 )
		{
			SYSTEMTIME clanmark_regtime = Clan.GetClanMarkRegTime();
			::drawFontf( g_GameDATA.m_hFONT[ FONT_NORMAL ], true, 88, 229, g_dwWHITE, "%d/%d/%d %d:%02d", 
				clanmark_regtime.wYear,clanmark_regtime.wMonth, clanmark_regtime.wDay, clanmark_regtime.wHour, clanmark_regtime.wMinute );
		}


		::drawFont( g_GameDATA.m_hFONT[ FONT_NORMAL ], true, 15,248, g_dwBLACK, STR_CLAN_ALLYED);
		::drawFont( g_GameDATA.m_hFONT[ FONT_NORMAL ], true, 88,248, g_dwWHITE, Clan.GetAllyName(0) );
//		::drawFont( g_GameDATA.m_hFONT[ FONT_NORMAL ], true, 71,229, g_dwWHITE, Clan.GetAllyName(1) );
//		::drawFont( g_GameDATA.m_hFONT[ FONT_NORMAL ], true, 71,250, g_dwWHITE, Clan.GetAllyName(2) );



		DWORD dwColor = g_dwWHITE;
		if( CClan::GetInstance().GetClass() <= CClan::CLAN_PENALTY )
			dwColor = g_dwRED;

		::drawFont( g_GameDATA.m_hFONT[ FONT_NORMAL ], true, 84,288, dwColor, CStringManager::GetSingleton().GetClanClass( CClan::GetInstance().GetClass() ) );///자신의 직위
		::drawFontf( g_GameDATA.m_hFONT[ FONT_NORMAL ], true, 84,309, g_dwWHITE, "%d",Clan.GetMyClanPoint() );


		g_DrawImpl.Draw(  m_sPosition.x + 229, m_sPosition.y + 283, IMAGE_RES_UI, m_iClassMarkImageNo[ Clan.GetClass() ] );
	}

}

void CClanDlg::DrawMembers()
{

	if( !m_strSelectedMemberView.empty() )
	{
		D3DXMATRIX mat;	
		D3DXMatrixTranslation( &mat, (float)m_sPosition.x + 20, (float)m_sPosition.y + m_iHeight - 28,0.0f);
		::setTransformSprite( mat );

		::drawFont( g_GameDATA.m_hFONT[ FONT_NORMAL ], true, 0,0 , g_dwWHITE, m_strSelectedMemberView.c_str() );
	}
}

void CClanDlg::DrawSkills()
{

}

void CClanDlg::DrawNotice()
{
	D3DXMATRIX mat;	
	D3DXMatrixTranslation( &mat, (float)m_sPosition.x, (float)m_sPosition.y,0.0f);
	::setTransformSprite( mat );

	RECT rcDraw = { 30, 75, 190, 310 };

	drawFont( g_GameDATA.m_hFONT[ FONT_NORMAL ], true, &rcDraw, g_dwBLACK, DT_WORDBREAK,CClan::GetInstance().GetNotice() );
}

void CClanDlg::Update( CObservable* pObservable, CTObject* pObj )
{
	assert( pObservable );
	assert( pObj );

	if( pObservable == NULL || pObj == NULL ) return;

	if( strcmp( pObj->toString(), "CTEventClan") == 0 )
	{

		CTEventClan* pEvent = (CTEventClan*)pObj;

		switch( pEvent->GetID() )
		{
        case CTEventClan::EID_SET_CONTRIBUTION:
        {
            CZListBox* list=RmlList(TAB_MEMBER,IID_ZLIST_MEMBER);
            if (!list) break;
            for (int i=0;i<list->GetSize();++i)
            {
                CClanMemberItem* item=(CClanMemberItem*)list->GetItem(i);
                if (!item || strcmpi(item->GetName(),pEvent->GetName())!=0) continue;
                item->SetClanPoint(pEvent->GetPoint());
                if (GetSelectedMember()==item) SetSelectedMember(item->GetClanPoint());
                break;
            }
            break;
        }
		case CTEventClan::EID_SET_JOB:
			{
				CWinCtrl* pCtrl = Find( IID_TABBEDPANE );
				if( pCtrl && pCtrl->GetControlType() == CTRL_TABBEDPANE )
				{
					CTabbedPane* pPane = (CTabbedPane*)pCtrl;
					pCtrl = FindCtrlInTabbedPane( pPane, TAB_MEMBER, IID_ZLIST_MEMBER );
					assert( pCtrl );
					if( pCtrl && pCtrl->GetControlType() == CTRL_ZLISTBOX )
					{
						CZListBox* pList = (CZListBox*) pCtrl;
						CClanMemberItem* pItem	= NULL;
						for( int i = 0 ; i < pList->GetSize(); ++i )
						{
							if( pCtrl = pList->GetItem( i ) )
							{
								CClanMemberItem* pItem = (CClanMemberItem*)pCtrl;
								if( strcmpi( pItem->GetName(), pEvent->GetName() ) == 0 )
								{
									pItem->SetJob( pEvent->GetJob() );
									break;
								}
							}
						}
					}
				}			
			}
			break;
		case CTEventClan::EID_SET_LEVEL:
			{
				CWinCtrl* pCtrl = Find( IID_TABBEDPANE );
				if( pCtrl && pCtrl->GetControlType() == CTRL_TABBEDPANE )
				{
					CTabbedPane* pPane = (CTabbedPane*)pCtrl;
					pCtrl = FindCtrlInTabbedPane( pPane, TAB_MEMBER, IID_ZLIST_MEMBER );
					assert( pCtrl );
					if( pCtrl && pCtrl->GetControlType() == CTRL_ZLISTBOX )
					{
						CZListBox* pList = (CZListBox*) pCtrl;
						CClanMemberItem* pItem	= NULL;
						for( int i = 0 ; i < pList->GetSize(); ++i )
						{
							if( pCtrl = pList->GetItem( i ) )
							{
								CClanMemberItem* pItem = (CClanMemberItem*)pCtrl;
								if( strcmpi( pItem->GetName(), pEvent->GetName() ) == 0 )
								{
									pItem->SetLevel( pEvent->GetLevel() );
									break;
								}
							}
						}
					}
				}			
			}
			break;
		case CTEventClan::EID_ADD_MEMBER:
			{
				CWinCtrl* pCtrl = Find( IID_TABBEDPANE );
				if( pCtrl && pCtrl->GetControlType() == CTRL_TABBEDPANE )
				{
					CTabbedPane* pPane = (CTabbedPane*)pCtrl;
					pCtrl = FindCtrlInTabbedPane( pPane, TAB_MEMBER, IID_ZLIST_MEMBER );
					assert( pCtrl );
					if( pCtrl && pCtrl->GetControlType() == CTRL_ZLISTBOX )
					{
						CZListBox* pList = (CZListBox*) pCtrl;
						CClanMemberItem* pItem = new CClanMemberItem( pEvent->GetName(),  pEvent->GetClass() , pEvent->GetPoint(), pEvent->GetChannelNo() ,pEvent->GetLevel(), pEvent->GetJob());
						pList->Add( pItem );

						if( pList->GetSize() > 1 )
							SortMemberlistByClass();
					}
				}			
			}
			break;
		case CTEventClan::EID_REMOVE_MEMBER:
			{
				CWinCtrl* pCtrl = Find( IID_TABBEDPANE );
				if( pCtrl && pCtrl->GetControlType() == CTRL_TABBEDPANE )
				{
					CTabbedPane* pPane = (CTabbedPane*)pCtrl;
					pCtrl = FindCtrlInTabbedPane( pPane, TAB_MEMBER, IID_ZLIST_MEMBER );
					assert( pCtrl );
					if( pCtrl && pCtrl->GetControlType() == CTRL_ZLISTBOX )
					{
						CZListBox* pList = (CZListBox*) pCtrl;
						CClanMemberItem* pItem	= NULL;
						for( int i = 0 ; i < pList->GetSize(); ++i )
						{
							if( pCtrl = pList->GetItem( i ) )
							{
								CClanMemberItem* pItem = (CClanMemberItem*)pCtrl;
								if( strcmpi( pItem->GetName(), pEvent->GetName() ) == 0 )
								{
									pList->DelItem( i );
									break;
								}
							}
						}
					}
				}			
			}
			break;
		case CTEventClan::EID_CHANGE_CLASS:
			{
				CWinCtrl* pCtrl = Find( IID_TABBEDPANE );
				if( pCtrl && pCtrl->GetControlType() == CTRL_TABBEDPANE )
				{
					CTabbedPane* pPane = (CTabbedPane*)pCtrl;
					pCtrl = FindCtrlInTabbedPane( pPane, TAB_MEMBER, IID_ZLIST_MEMBER );
					assert( pCtrl );
					if( pCtrl && pCtrl->GetControlType() == CTRL_ZLISTBOX )
					{
						CZListBox* pList = (CZListBox*) pCtrl;
						CClanMemberItem* pItem	= NULL;
						for( int i = 0 ; i < pList->GetSize(); ++i )
						{
							if( pCtrl = pList->GetItem( i ) )
							{
								CClanMemberItem* pItem = (CClanMemberItem*)pCtrl;
								if( strcmpi( pItem->GetName(), pEvent->GetName() ) == 0 )
								{
									pItem->SetClass( pEvent->GetClass() );
									SortMemberlistByClass();
									break;
								}
							}
						}
					}
				}			
			}
			break;
		case CTEventClan::EID_CHANGE_CONNECT_STATUS:
			{
				CWinCtrl* pCtrl = Find( IID_TABBEDPANE );
				if( pCtrl && pCtrl->GetControlType() == CTRL_TABBEDPANE )
				{
					CTabbedPane* pPane = (CTabbedPane*)pCtrl;
					pCtrl = FindCtrlInTabbedPane( pPane, TAB_MEMBER, IID_ZLIST_MEMBER );
					assert( pCtrl );
					if( pCtrl && pCtrl->GetControlType() == CTRL_ZLISTBOX )
					{
						CZListBox* pList = (CZListBox*) pCtrl;
						CClanMemberItem* pItem	= NULL;
						for( int i = 0 ; i < pList->GetSize(); ++i )
						{
							if( pCtrl = pList->GetItem( i ) )
							{
								CClanMemberItem* pItem = (CClanMemberItem*)pCtrl;
								if( strcmpi( pItem->GetName(), pEvent->GetName() ) == 0 )
								{
									pItem->SetConnectStatus( pEvent->GetChannelNo() );
									break;
								}
							}
						}
					}
				}			
			}
			break;
		default:
			break;
		}
	}
	else if( strcmp( pObj->toString(), "ETClanSkill") == 0 )
	{
		CTEventClanSkill* pEvent = (CTEventClanSkill*)pObj;
		switch( pEvent->GetID() )
		{
		case CTEventClanSkill::EID_ADD_SKILL:
			{
				CWinCtrl* pCtrl = Find( IID_TABBEDPANE );
				if( pCtrl && pCtrl->GetControlType() == CTRL_TABBEDPANE )
				{
					CTabbedPane* pPane = (CTabbedPane*)pCtrl;
					pCtrl = FindCtrlInTabbedPane( pPane, TAB_SKILL, IID_ZLIST_SKILL );
					assert( pCtrl );
					if( pCtrl && pCtrl->GetControlType() == CTRL_ZLISTBOX )
					{
						CZListBox* pList = (CZListBox*)pCtrl;
						
						CIconSkillClan* pIcon		= new CIconSkillClan( pEvent->GetIndex() );
						CClanSkillListItem* pItem	= new CClanSkillListItem;
						pItem->Show();
						pItem->SetIcon( pIcon );
						pList->Add( pItem );
					}
				}			
			}
			break;
		case CTEventClanSkill::EID_DEL_SKILL:
			{
				CWinCtrl* pCtrl = Find( IID_TABBEDPANE );
				if( pCtrl && pCtrl->GetControlType() == CTRL_TABBEDPANE )
				{
					CTabbedPane* pPane = (CTabbedPane*)pCtrl;
					pCtrl = FindCtrlInTabbedPane( pPane, TAB_SKILL, IID_ZLIST_SKILL );
					assert( pCtrl );
					if( pCtrl && pCtrl->GetControlType() == CTRL_ZLISTBOX )
					{
						CZListBox* pList = (CZListBox*)pCtrl;
						RemoveClanSkillListItem( pList, pEvent->GetIndex() );
					}
				}			
			}
			break;
		default:
			break;
		}
	}
}

void CClanDlg::RemoveClanSkillListItem( CZListBox* pListBox, int iSkillSlotIndex )
{
	CClanSkillListItem*	pItem	= NULL;
	CWinCtrl* pCtrl				= NULL;
	CIconSkillClan* pSkillIcon	= NULL;
	for( int i = 0 ; i < pListBox->GetSize(); ++i )
	{
		pCtrl = pListBox->GetItem( i );
		assert( pCtrl );
		if( pCtrl )
		{
			pItem = (CClanSkillListItem*)pCtrl;
			pSkillIcon = pItem->GetIcon();
			assert( pSkillIcon );
			if( pSkillIcon )
			{
				if( pSkillIcon->GetSkillSlotFromIcon() == iSkillSlotIndex )
				{
					pListBox->DelItem( i );
					break;
				}
			}
		}
	}
}
CWinCtrl* CClanDlg::FindCtrlInTabbedPane( CTabbedPane* pPane, int iTabID, int iCtrlID )
{
	CWinCtrl* pCtrl = NULL;
	CJContainer* pContainer = pPane->GetTabContainer( iTabID );
	assert( pContainer );
	if( pContainer )
		return pContainer->Find( iCtrlID );

	return NULL;
}

CClanMemberItem* CClanDlg::GetSelectedMember()
{
    if(m_rmlActive) return RmlSelected();
	CWinCtrl* pCtrl = Find( IID_TABBEDPANE );
	if( pCtrl && pCtrl->GetControlType() == CTRL_TABBEDPANE )
	{
		CTabbedPane* pPane = (CTabbedPane*)pCtrl;
		pCtrl = FindCtrlInTabbedPane( pPane, TAB_MEMBER, IID_ZLIST_MEMBER );
		assert( pCtrl );
		if( pCtrl && pCtrl->GetControlType() == CTRL_ZLISTBOX )
		{
			CZListBox* pList = (CZListBox*) pCtrl;
			int iSelectedIndex = pList->GetSelectedItemIndex();
			if( iSelectedIndex >= 0 )
			{
				if( pCtrl = pList->GetItem( iSelectedIndex ) )
				{
					return (CClanMemberItem*)pCtrl;
				}
			}
		}
	}			
	return NULL;
}

void CClanDlg::SortMemberlistByClass()
{
	std::multimap< int , CClanMemberItem* > TempMap;
	std::multimap< int , CClanMemberItem* >::reverse_iterator riterMap;

	CClanMemberItem* pItem = NULL;
	CClanMemberItem* pNewItem = NULL;
	CWinCtrl* pCtrl = Find( IID_TABBEDPANE );
	if( pCtrl && pCtrl->GetControlType() == CTRL_TABBEDPANE )
	{
		CTabbedPane* pPane = (CTabbedPane*)pCtrl;
		pCtrl = FindCtrlInTabbedPane( pPane, TAB_MEMBER, IID_ZLIST_MEMBER );
		assert( pCtrl );
		if( pCtrl && pCtrl->GetControlType() == CTRL_ZLISTBOX )
		{
			CZListBox* pList = (CZListBox*) pCtrl;
			for( int i = 0 ; i < pList->GetSize(); ++i )
			{

				pItem = (CClanMemberItem*)pList->GetItem( i );
				pNewItem = new CClanMemberItem( pItem->GetName(), pItem->GetClass() , pItem->GetClanPoint(), pItem->GetChannelNo(), pItem->GetLevel(), pItem->GetJob() );

				TempMap.insert(std::make_pair( pItem->GetClass() , pNewItem ) );
			}

			pList->Clear();
			for( riterMap = TempMap.rbegin(); riterMap != TempMap.rend(); ++riterMap )
				pList->Add( riterMap->second );

			TempMap.clear();
		}
	}
}

bool CClanDlg::Create( const char* IDD )
{
	bool bRet = CTDialog::Create( IDD );
	if( bRet )
	{
		m_iClassMarkImageNo[0] = CResourceMgr::GetInstance()->GetImageNID( IMAGE_RES_UI, "CLAN01_MARK_JUNIOR" );
		m_iClassMarkImageNo[1] = CResourceMgr::GetInstance()->GetImageNID( IMAGE_RES_UI, "CLAN01_MARK_JUNIOR" );
		m_iClassMarkImageNo[2] = CResourceMgr::GetInstance()->GetImageNID( IMAGE_RES_UI, "CLAN01_MARK_SENIOR" );
		m_iClassMarkImageNo[3] = CResourceMgr::GetInstance()->GetImageNID( IMAGE_RES_UI, "CLAN01_MARK_LANDER" );
		m_iClassMarkImageNo[4] = CResourceMgr::GetInstance()->GetImageNID( IMAGE_RES_UI, "CLAN01_MARK_COMMANDER" );
		m_iClassMarkImageNo[5] = CResourceMgr::GetInstance()->GetImageNID( IMAGE_RES_UI, "CLAN01_MARK_SUBMASTER" );
		m_iClassMarkImageNo[6] = CResourceMgr::GetInstance()->GetImageNID( IMAGE_RES_UI, "CLAN01_MARK_MASTER" );
		
		CWinCtrl* pCtrl = Find( IID_TABBEDPANE );
		if( pCtrl && pCtrl->GetControlType() == CTRL_TABBEDPANE )
		{
			CTabbedPane* pPane = (CTabbedPane*)pCtrl;

			CTButton* pButton = NULL;
			pCtrl = FindCtrlInTabbedPane( pPane, TAB_INFO, IID_BTN_PREVIEW );
			assert( pCtrl && pCtrl->GetControlType() == CTRL_BUTTON );
			if( pCtrl && pCtrl->GetControlType() == CTRL_BUTTON )
			{
				pButton = (CTButton*)pCtrl;
				pButton->SetText( STR_PREVIEW );
			}

			pCtrl = pCtrl = FindCtrlInTabbedPane( pPane, TAB_INFO, IID_BTN_REGIST_CLANMARK );
			assert( pCtrl && pCtrl->GetControlType() == CTRL_BUTTON );
			if( pCtrl && pCtrl->GetControlType() == CTRL_BUTTON )
			{
				pButton = (CTButton*)pCtrl;
				pButton->SetText( STR_REGIST_CLANMARK );
			}
		}
	}
	return bRet;
}

void CClanDlg::SetSelectedMember( int iClanPoint )
{
	m_strSelectedMemberView.clear();
	m_strSelectedMemberView.append( STR_CLAN_MEMBER_CONTRIB );
	m_strSelectedMemberView.append( CStr::Printf(" : %d", iClanPoint ) );
}

void CClanDlg::Hide()
{
    RmlRestore();
	CTDialog::Hide();
	m_ClanMarkPreView.Free();
}

void CClanDlg::Show()
{
	CTDialog::Show();
    RmlPrepare();
	///내가 마스터 이상이고 등록된 마크 이미지를 사용한다면
	SYSTEMTIME clanmark_regtime = CClan::GetInstance().GetClanMarkRegTime();
	if( g_pAVATAR && g_pAVATAR->GetClanPos() >= CClan::CLAN_MASTER && g_pAVATAR->GetClanMarkBack() == 0 && clanmark_regtime.wYear == 0 )
		g_pNet->Send_cli_CLANMARK_REG_TIME();

}
// LunaROSE clan dashboard. Native clan observer, network commands and skill
// slots remain authoritative; RmlUi replaces the visible legacy dialog only.
namespace
{
    namespace LC=LunaRmlClan;
    const char* ClanRank(int r)
    {
        static const char* names[]={"Probation","Junior","Senior","Captain","Commander","Deputy Master","Master"};
        return r>=0&&r<7?names[r]:"Unknown";
    }
    std::string LowerClan(std::string value)
    { for(char& c:value) c=static_cast<char>(std::tolower(static_cast<unsigned char>(c))); return value; }
    bool ClanOnline(CClanMemberItem* m){return m&&m->GetChannelNo()!=0xff;}
    std::string ClanJob(CClanMemberItem* m)
    {
        if(!m||m->GetLevel()<=0) return "-";
        const char* job=CStringManager::GetSingleton().GetJobName(m->GetJob());
        return job&&*job?LC::Escape(job):"-";
    }
    void ClanEditShow(CTEditBox* edit)
    {
        CTEditBox* old=CTEditBox::s_pFocusEdit;
        edit->Show(); edit->SetFocus(false);
        if(old&&old!=edit) old->SetFocus(true);
    }
    CObjAVT* ClanNearby(const char* name)
    {
        if(!name||!g_pObjMGR) return nullptr;
        CObjCHAR* c=g_pObjMGR->Get_ClientCharOBJByName(name);
        return c?g_pObjMGR->Get_CharAVT(c->Get_INDEX(),true):nullptr;
    }
}

CZListBox* CClanDlg::RmlList(int tab,int id)
{
    CWinCtrl* pane=Find(IID_TABBEDPANE);
    if(!pane||pane->GetControlType()!=CTRL_TABBEDPANE) return nullptr;
    CWinCtrl* ctrl=FindCtrlInTabbedPane((CTabbedPane*)pane,tab,id);
    return ctrl&&ctrl->GetControlType()==CTRL_ZLISTBOX?(CZListBox*)ctrl:nullptr;
}
std::vector<CClanMemberItem*> CClanDlg::RmlMembers(bool filtered)
{
    std::vector<CClanMemberItem*> result;
    CZListBox* list=RmlList(TAB_MEMBER,IID_ZLIST_MEMBER);
    if(!list) return result;
    std::string q=filtered&&m_rmlSearch?LowerClan(m_rmlSearch->get_text()):"";
    for(int i=0;i<list->GetSize();++i)
    {
        auto* m=(CClanMemberItem*)list->GetItem(i);
        if(!m) continue;
        if(filtered&&((m_rmlFilter==LC::Online&&!ClanOnline(m))||
            (m_rmlFilter==LC::Officers&&m->GetClass()<CClan::CLAN_LANDER)||
            (!q.empty()&&LowerClan(m->GetName()).find(q)==std::string::npos))) continue;
        result.push_back(m);
    }
    return result;
}
CClanMemberItem* CClanDlg::RmlSelected()
{
    if(m_rmlSelected.empty()) return nullptr;
    for(auto* m:RmlMembers(false))
        if(strcmpi(m->GetName(),m_rmlSelected.c_str())==0) return m;
    return nullptr;
}
void CClanDlg::RmlSelect(const char* name)
{
    m_rmlSelected=name?name:""; m_rmlPicked=true;
    CZListBox* list=RmlList(TAB_MEMBER,IID_ZLIST_MEMBER);
    if(!list) return;
    list->DeselectAll();
    for(int i=0;i<list->GetSize();++i)
    {
        auto* m=(CClanMemberItem*)list->GetItem(i);
        if(m&&strcmpi(m->GetName(),m_rmlSelected.c_str())==0)
        { list->SetSelected(i); SetSelectedMember(m->GetClanPoint());break; }
    }
}
std::vector<CClanSkillListItem*> CClanDlg::RmlSkills()
{
    std::vector<CClanSkillListItem*> result;
    CZListBox* list=RmlList(TAB_SKILL,IID_ZLIST_SKILL);
    if(list) for(int i=0;i<list->GetSize();++i)
    {
        auto* item=(CClanSkillListItem*)list->GetItem(i);
        if(item&&item->GetIcon()&&item->GetIcon()->GetSkill()&&item->GetIcon()->GetSkillIndex()>0)
            result.push_back(item);
    }
    return result;
}
void CClanDlg::RmlResetSkills()
{
    for(auto* item:RmlSkills()) item->RmlReset();
}
void CClanDlg::RmlPositionSkills()
{
    if(m_rmlTab!=LC::Skills||m_rmlStatMode!=SV::Npc||m_rmlEditMode) return;
    const POINT p=GetPosition();
    auto list=RmlSkills();
    for(int i=0;i<SV::LegacyRows&&i+m_rmlSkillOffset<(int)list.size();++i)
    {
        auto b=SV::LegacyIcon(i);
        POINT pos={p.x+b.x+3,p.y+b.y+3};
        list[i+m_rmlSkillOffset]->RmlPosition(pos);
    }
}
void CClanDlg::RmlPositionEdits()
{
    POINT p=GetPosition();
    if(m_rmlSearch) { POINT q={p.x+LC::SearchBox.x+6,p.y+LC::SearchBox.y+5}; m_rmlSearch->SetPosition(q); }
    if(m_rmlEdit) { POINT q={p.x+LC::EditorBox.x+7,p.y+LC::EditorBox.y+6}; m_rmlEdit->SetPosition(q); }
}
void CClanDlg::RmlMove(int x,int y)
{
    POINT o=GetOffset();
    POINT parent={LC::Clamp(x,0,::getScreenWidth()-LC::Width)-o.x,
        LC::Clamp(y,0,::getScreenHeight()-LC::Height)-o.y};
    CTDialog::MoveWindow(parent);
    RmlPositionEdits(); RmlPositionSkills();
}
void CClanDlg::RmlSetTab(int t)
{
    RmlResetSkills(); RmlCancelEdit();DonationCommand().Cancel();
    if(m_rmlSearch) m_rmlSearch->SetFocus(false);
    m_rmlTab=t;
    m_rmlStatConfirm=0;LunaClanStatSkillClient::State().CancelQueued();
    m_iTab=t==LC::Members?TAB_MEMBER:t==LC::Skills?TAB_SKILL:TAB_INFO;
    CWinCtrl* ctrl=Find(IID_TABBEDPANE);
    if(ctrl&&ctrl->GetControlType()==CTRL_TABBEDPANE)
        ((CTabbedPane*)ctrl)->SetSelectedIndex(m_iTab);
    RmlPositionSkills();
}
void CClanDlg::RmlSync()
{
    CClan& c=CClan::GetInstance();
    if(m_rmlClanId!=c.GetClanNo())
    {
        m_rmlClanId=c.GetClanNo();m_rmlSelected.clear();m_rmlPicked=false;
        m_rmlFilter=LC::All;m_rmlOffset=m_rmlSkillOffset=0;
        m_rmlMissionPage=0;m_rmlMissionActive=false;
        m_rmlStatMode=SV::Npc;m_rmlStatPage=m_rmlStatSelected=m_rmlStatConfirm=0;
        LunaClanMissionClient::State().SetClan((DWORD)c.GetClanNo());
        LunaClanStatSkillClient::State().SetClan((DWORD)c.GetClanNo());
        m_rmlSearch->SetText("");m_rmlLastSearch.clear();
        RmlCancelEdit();RmlSetTab(LC::Members);m_ClanMarkPreView.Free();
        m_rmlPressed=LC::None;
    }
    if(!m_rmlClanId)
    {
        m_rmlSearch->SetFocus(false);RmlCancelEdit();return;
    }
    if(!m_rmlPicked&&g_pAVATAR)
    {
        for(auto* m:RmlMembers(false)) if(!strcmpi(m->GetName(),g_pAVATAR->Get_NAME()))
        { RmlSelect(m->GetName());break; }
    }
    if(!RmlSelected()) m_rmlSelected.clear();
    std::string q=m_rmlSearch->get_text();
    if(q!=m_rmlLastSearch) {m_rmlOffset=0;m_rmlLastSearch=q;}
    m_rmlOffset=LC::Clamp(m_rmlOffset,0,LC::Last((int)RmlMembers(true).size()));
    m_rmlSkillOffset=LC::Clamp(m_rmlSkillOffset,0,LC::Last((int)RmlSkills().size(),SV::LegacyRows));
    auto& missionCache=LunaClanMissionClient::State();
    missionCache.SetClan((DWORD)c.GetClanNo());
    const DWORD now=GetTickCount();
    auto& permissions=LunaClanPermissionClient::State();
    permissions.SetClan((DWORD)c.GetClanNo());
    if(g_pNet&&permissions.NeedQuery(now))
    {
        char args[24];sprintf(args,"%u",(unsigned)c.GetClanNo());
        g_pNet->Send_cli_CLAN_COMMAND(CP::QueryCommand,args);
    }
    auto& statCache=LunaClanStatSkillClient::State();
    statCache.SetClan((DWORD)c.GetClanNo());statCache.Tick(now);
    if(m_rmlTab==LC::Skills&&m_rmlStatMode!=SV::Npc&&LunaClanStatSkillLoad::EnsureLoaded(now)&&g_pNet)
    {
        const auto req=statCache.Next(now,m_rmlStatMode==SV::History?m_rmlStatPage:0,ClanPermission(CP::BuySkill));
        if(req.token)g_pNet->Send_cli_CLAN_STAT_SKILL(req.action,req.token,req.root,req.page,req.row,req.amount);
    }
    missionCache.Tick(now);
    if(m_rmlTab==LC::Missions) LunaClanMissionLoad::EnsureLoaded(now);
    if(missionCache.Queued().action)
    {
        const auto pending=missionCache.Queued();
        const auto* def=LunaClanMissions::Definitions().Find(pending.missionId);
        const auto* e=missionCache.Find(pending.missionId);
        if(!g_pNet||!def||!LunaClanMissions::Eligible(*def,c.GetLevel()))
            missionCache.RejectQueued(MW::MissionChanged,now);
        else if(pending.action==MW::Activate&&!ClanPermission(CP::StartMission))
            missionCache.RejectQueued(MW::NotMaster,now);
        else if(pending.action==MW::Donate&&(!e||e->cycleId!=pending.cycleId||
                e->missionType!=def->type||e->targetId!=def->targetId))
            missionCache.RejectQueued(MW::MissionChanged,now);
        else if(pending.action==MW::Donate&&pending.amount>ClanMissionOwned(*def))
            missionCache.RejectQueued(MW::Insufficient,now);
        else SendClanMissionRequest(missionCache.BeginQueued(now));
    }
    if(m_rmlTab==LC::Missions&&LunaClanMissions::Definitions().IsLoaded()&&g_pNet&&missionCache.NeedsQuery(now)&&
       !(m_rmlPressed>=LC::MissionActivateFirst&&m_rmlPressed<LC::MissionActivateFirst+LC::MissionRows))
    {
        auto request=missionCache.Begin(LunaClanMissionWire::Query,0,now);
        SendClanMissionRequest(request);
    }
    if(missionCache.TakeActivated()&&m_rmlTab==LC::Missions)
    {m_rmlMissionActive=true;m_rmlMissionPage=0;}
    m_rmlMissionPage=LC::Clamp(m_rmlMissionPage,0,
        LC::LastMissionPage((int)missionCache.List(c.GetLevel(),m_rmlMissionActive).size()));
    if(!ClanPermission(CP::EditText)&&m_rmlEditMode) RmlCancelEdit();
}
bool CClanDlg::RmlPrepare()
{
    LC::View v;
    const int sw=::getScreenWidth(),sh=::getScreenHeight();
    if(!g_pAVATAR||!LC::Fits(sw,sh)||!LunaRmlDx9::IsReady())
    { RmlRestore();return false; }
    v.context=Rml::GetContext(LC::ContextName());
    v.document=v.context?v.context->GetDocument(0):nullptr;
    if((!m_rmlActive||!v.document)&&!LC::Ensure(sw,sh,v))
    { RmlRestore();return false; }
    if(!m_rmlActive)
    {
        if(!m_rmlSearch) { m_rmlSearch=new CTEditBox; m_rmlSearch->Create(0,0,184,20,8);m_rmlSearch->SetLimitText(32);m_rmlSearch->SetTextColor(0); }
        if(!m_rmlEdit) { m_rmlEdit=new CTEditBox;m_rmlEdit->Create(0,0,728,226,8);m_rmlEdit->SetTextColor(0);m_rmlEdit->SetMultiline(true); }
        m_rmlOldW=GetWidth();m_rmlOldH=GetHeight();SetWidth(LC::Width);SetHeight(LC::Height);
        m_rmlActive=true;m_rmlHover=m_rmlPressed=LC::None;
        ClanEditShow(m_rmlSearch);m_rmlSearch->SetText(m_rmlLastSearch.c_str());
        RmlSetTab(m_rmlTab);
    }
    POINT p=GetPosition();
    if(p.x<0||p.y<0||p.x+LC::Width>::getScreenWidth()||p.y+LC::Height>::getScreenHeight())
        RmlMove(p.x,p.y);
    RmlPositionEdits();RmlSync();return true;
}
void CClanDlg::RmlRestore()
{
    if(!m_rmlActive) return;
    LunaClanMissionClient::State().CancelQueued();
    LunaClanStatSkillClient::State().CancelQueued();m_rmlStatConfirm=0;
    DonationCommand().Cancel();
    RmlResetSkills();RmlCancelEdit();m_rmlSearch->Hide();
    m_rmlActive=false;m_rmlHover=m_rmlPressed=LC::None;
    SetWidth(m_rmlOldW);SetHeight(m_rmlOldH);
    POINT p=GetPosition(),o=GetOffset(),parent={p.x-o.x,p.y-o.y};
    CTDialog::MoveWindow(parent);
    if(auto* list=RmlList(TAB_SKILL,IID_ZLIST_SKILL)) list->SetValue(list->GetValue());
}
void CClanDlg::RmlCancelEdit()
{
    if(m_rmlEdit&&m_rmlEditMode) m_rmlEdit->Hide();
    m_rmlEditMode=0;
}
void CClanDlg::RmlStartEdit(int action)
{
    CClan& c=CClan::GetInstance();
    if(!ClanPermission(CP::EditText)) return;
    m_rmlEditMode=action; m_rmlEdit->SetFocus(false);
    m_rmlEdit->SetLimitText(action==LC::EditNotice?366:126);
    m_rmlEdit->Show();
    m_rmlEdit->SetText(action==LC::EditNotice?c.GetNotice():c.GetSlogan());
    m_rmlEdit->SetFocus(true);
    RmlPositionEdits();
}
bool CClanDlg::RmlAllowed(int action)
{
    CClan& c=CClan::GetInstance();
    if(!c.GetClanNo()||!g_pAVATAR||!g_pTerrain) return false;
    const bool master=c.GetClass()>=CClan::CLAN_MASTER;
    const bool war=g_pTerrain->IsPVPZone(),agit=g_pTerrain->IsAgitZone();
    auto* m=RmlSelected();
    const bool other=m&&strcmpi(m->GetName(),g_pAVATAR->Get_NAME());
    switch(action)
    {
    case LC::Whisper:return other&&ClanOnline(m);
    case LC::Party:return other&&ClanOnline(m)&&(!CParty::GetInstance().HasParty()||
           (CParty::GetInstance().IsPartyLeader()&&!CParty::GetInstance().IsPartyFull()));
    case LC::Promote:return other&&ClanPermission(CP::Promote)&&!war&&CP::CanTarget(c.GetClass(),m->GetClass(),CP::Promote)&&c.IsValidClassUp(m->GetClass());
    case LC::Demote:return other&&ClanPermission(CP::Demote)&&!war&&CP::CanTarget(c.GetClass(),m->GetClass(),CP::Demote);
    case LC::Kick:return other&&ClanPermission(CP::Kick)&&!war&&!agit&&CP::CanTarget(c.GetClass(),m->GetClass(),CP::Kick);
    case LC::Entrust:return other&&master&&!war&&m->GetClass()>=CClan::CLAN_COMMANDER;
    case LC::Invite:return ClanPermission(CP::Invite)&&!war&&c.IsValidJoinMember();
    case LC::Leave:return !master&&!war&&!agit;
    case LC::EditNotice:case LC::EditSlogan:case LC::SaveText:return ClanPermission(CP::EditText);
    case LC::ApplyMark:return ClanPermission(CP::ChangeMark);
    case LC::Preview:return true;
    case LC::Disband:return master&&!war&&!agit&&c.GetMemberCount()==1;
    default:return true;
    }
}
void CClanDlg::RmlAction(int action)
{
    if(action==LC::Close){Hide();return;}
    if(!RmlAllowed(action)) return;
    CClan& c=CClan::GetInstance();
    auto* m=RmlSelected();
    switch(action)
    {
    case LC::Whisper:
        if(m)
        {
            CChatDLG* chat=g_itMGR.GetChatDLG();
            CTEditBox* edit=chat?(CTEditBox*)chat->Find(CChatDLG::IID_EDITBOX):nullptr;
            if(edit)
            {
                if(*edit->get_text()) {g_itMGR.OpenMsgBox("Finish your current chat message first.");break;}
                std::string prefix="@"+std::string(m->GetName())+" ";
                edit->SetText(prefix.c_str());edit->SetFocus(true);
            }
        }
        break;
    case LC::Party:
        if(m)
        {
            CObjAVT* target=ClanNearby(m->GetName());
            if(!target) {g_itMGR.OpenMsgBox("This member must be nearby to invite them to a party.");break;}
            WORD idx=g_pObjMGR->Get_ServerObjectIndex(target->Get_INDEX());
            CParty& party=CParty::GetInstance();
            if(idx&&!party.IsPartyMember(idx))
                g_pNet->Send_cli_PARTY_REQ(party.HasParty()?PARTY_REQ_JOIN:PARTY_REQ_MAKE,idx);
        }
        break;
    case LC::Promote:OnLButtonUp(IID_BTN_CLASS_UP,0,0);break;
    case LC::Demote:OnLButtonUp(IID_BTN_CLASS_DOWN,0,0);break;
    case LC::Kick:OnLButtonUp(IID_BTN_BAN,0,0);break;
    case LC::Entrust:OnLButtonUp(IID_BTN_ENTRUST,0,0);break;
    case LC::Invite:
        {
            int selected=g_UserInputSystem.GetCurrentTarget();
            CObjAVT* target=selected>0?g_pObjMGR->Get_CharAVT(selected,false):nullptr;
            if(!target||target==g_pAVATAR||target->GetClanID())
                g_itMGR.OpenMsgBox("Select a nearby player who is not in a clan.");
            else g_pNet->Send_cli_CLAN_COMMAND(GCMD_INVITE,target->Get_NAME());
        }
        break;
    case LC::Leave:
        g_itMGR.OpenMsgBox("Leave your clan?",CMsgBox::BT_OK|CMsgBox::BT_CANCEL,true,0,new CTCmdClanCommand(GCMD_QUIT,NULL));
        break;
    case LC::Disband:
        g_itMGR.OpenMsgBox(STR_CLAN_QUERY_DISORGANIZE,CMsgBox::BT_OK|CMsgBox::BT_CANCEL,true,0,new CTCmdClanCommand(GCMD_DISBAND,NULL));
        break;
    case LC::Preview:OnLButtonUp(IID_BTN_PREVIEW,0,0);break;
    case LC::ApplyMark:OnLButtonUp(IID_BTN_REGIST_CLANMARK,0,0);break;
    case LC::EditNotice:case LC::EditSlogan:RmlStartEdit(action);break;
    case LC::SaveText:
        if(m_rmlEditMode&&ClanPermission(CP::EditText))
        {
            char* s=m_rmlEdit->get_text();
            if(!s||!*s){g_itMGR.OpenMsgBox("Enter some text before saving.");break;}
            const size_t limit=m_rmlEditMode==LC::EditNotice?366:126;
            if(strlen(s)>limit){g_itMGR.OpenMsgBox("The text is too long.");break;}
            g_pNet->Send_cli_CLAN_COMMAND(m_rmlEditMode==LC::EditNotice?GCMD_MOTD:GCMD_SLOGAN,s);
            RmlCancelEdit();
        }
        break;
    case LC::CancelText:RmlCancelEdit();break;
    }
}
bool CClanDlg::RmlDraw()
{
    using namespace LC;
    if(!RmlPrepare()) return false;
    View v; const int sw=::getScreenWidth(),sh=::getScreenHeight();
    v.context=Rml::GetContext(LC::ContextName());
    v.document=v.context?v.context->GetDocument(0):nullptr;
    if(!v.document){RmlRestore();return false;}
    POINT p=GetPosition();
    Px(v.Get("panel"),"left",p.x);Px(v.Get("panel"),"top",p.y);
    Button(v.Get("close"),CloseBox,Close,m_rmlHover,m_rmlPressed);
    CClan& c=CClan::GetInstance();const bool clan=c.GetClanNo()!=0;
    auto all=RmlMembers(false), list=RmlMembers(true);
    int online=0,officers=0,counts[7]={};
    for(auto* m:all) {if(ClanOnline(m))++online;if(m->GetClass()>=CClan::CLAN_LANDER)++officers;
        if(m->GetClass()>=0&&m->GetClass()<7)++counts[m->GetClass()];}
    Text(v.Get("clan_name"),clan?Escape(c.GetName()):"No clan");
    Text(v.Get("grade"),clan?"Grade "+Number(c.GetLevel()):"");
    const char* clanColor=GradeColor(clan?c.GetLevel():0);
    v.Get("clan_name")->SetProperty("color",clanColor);
    v.Get("grade")->SetProperty("color",clanColor);
    Text(v.Get("summary"),clan?"|  "+Number(c.GetPoint())+" points  |  "+Number(c.GetMemberCount())+" / "+Number(c.GetMemberMaxCount())+" members  |  "+Number(online)+" online":"");
    Text(v.Get("funds"),clan?Number(c.GetMoney())+" Funds":"");
    const char* tabs[]={"members","info","missions","skills","permissions"};
    for(int i=0;i<5;++i)
    {
        Button(v.Get(Id("tab_",i)),TabBox(i),TabFirst+i,m_rmlHover,m_rmlPressed,m_rmlTab==i,clan&&!m_rmlEditMode);
        LC::Show(v.Get(tabs[i]),clan&&m_rmlTab==i&&!m_rmlEditMode);
    }
    LC::Show(v.Get("no_clan"),!clan);
    LC::Show(v.Get("mark_frame"),clan);
    Text(v.Get("tab_0"),"Members ("+Number(c.GetMemberCount())+")");
    if(clan&&m_rmlTab==Members&&!m_rmlEditMode)
    {
        Place(v.Get("search"),SearchBox,1);
        v.Get("search")->SetClass("focus",CTEditBox::s_pFocusEdit==m_rmlSearch);
        LC::Show(v.Get("search_hint"),!*m_rmlSearch->get_text()&&CTEditBox::s_pFocusEdit!=m_rmlSearch);
        Button(v.Get("clear_search"),ClearBox,ClearSearch,m_rmlHover,m_rmlPressed,false,*m_rmlSearch->get_text()!=0);
        const char* filters[]={"All ","Online ","Officers "};int numbers[]={(int)all.size(),online,officers};
        for(int i=0;i<3;++i)
        { Button(v.Get(Id("filter_",i)),FilterBox(i),FilterFirst+i,m_rmlHover,m_rmlPressed,i==m_rmlFilter);
          Text(v.Get(Id("filter_",i)),std::string(filters[i])+Number(numbers[i])); }
        Place(v.Get("member_panel"),MemberPanel,1);Place(v.Get("detail_panel"),DetailPanel,1);
        ScrollUI(v,"scroll_up","scroll_down","scroll_track","scroll_thumb",ListUp,ListDown,ListTrack,m_rmlOffset,Last((int)list.size()),Rows,ScrollUp,ScrollDown,ScrollDrag,m_rmlHover,m_rmlPressed);
        for(int i=0;i<Rows;++i)
        {
            auto* m=i+m_rmlOffset<(int)list.size()?list[i+m_rmlOffset]:nullptr;
            const char* prefixes[]={"row_","dot_","name_","level_","job_","rank_","contrib_"};
            for(auto prefix:prefixes) LC::Show(v.Get(Id(prefix,i)),m!=nullptr);
            if(!m) continue;
            Box b=Row(i);
            bool sel=!strcmpi(m_rmlSelected.c_str(),m->GetName());
            auto* row=v.Get(Id("row_",i));Place(row,b,1);
            row->SetClass("is-selected",sel);row->SetClass("is-hover",m_rmlHover==RowFirst+i);row->SetClass("alt",i%2!=0);
            auto* dot=v.Get(Id("dot_",i));Place(dot,{b.x+8,b.y+8,8,8});dot->SetClass("online",ClanOnline(m));
            Label(v,Id("name_",i),{34,b.y,146,24},Escape(m->GetName()));
            Label(v,Id("level_",i),{180,b.y,42,24},m->GetLevel()>0?Number(m->GetLevel()):"-");
            Label(v,Id("job_",i),{222,b.y,111,24},ClanJob(m));
            Label(v,Id("rank_",i),{333,b.y,110,24},ClanRank(m->GetClass()));
            v.Get(Id("rank_",i))->SetClass("master",m->GetClass()==CClan::CLAN_MASTER);
            Label(v,Id("contrib_",i),{443,b.y,78,24},Number(m->GetClanPoint()));
        }
        LC::Show(v.Get("no_members"),list.empty());
        Text(v.Get("no_members"),all.empty()?"Waiting for clan members...":"No matching members.");
        auto* m=RmlSelected();
        Text(v.Get("selected_name"),m?Escape(m->GetName()):"Select a member");
        Text(v.Get("selected_status"),m?(ClanOnline(m)?"Online":"Offline"):"");
        v.Get("selected_status")->SetClass("green",ClanOnline(m));
        Text(v.Get("selected_rank"),m?ClanRank(m->GetClass()):"");
        Text(v.Get("selected_level"),m&&m->GetLevel()>0?"Lv. "+Number(m->GetLevel())+"  "+ClanJob(m):"");
        Text(v.Get("selected_points"),m?"Contribution: "+Number(m->GetClanPoint()):"");
        for(int i=0;i<6;++i) Button(v.Get(Id("member_btn_",i)),MemberButton(i),Whisper+i,m_rmlHover,m_rmlPressed,false,RmlAllowed(Whisper+i));
        Button(v.Get("invite"),InviteBox,Invite,m_rmlHover,m_rmlPressed,false,RmlAllowed(Invite));
        Button(v.Get("leave"),LeaveBox,Leave,m_rmlHover,m_rmlPressed,false,RmlAllowed(Leave));
        Text(v.Get("member_count"),Number((int)list.size())+" of "+Number((int)all.size())+" members");
    }
    if(clan&&m_rmlTab==Info&&!m_rmlEditMode)
    {
        Place(v.Get("notice_box"),NoticeBox,1);Place(v.Get("slogan_box"),SloganBox,1);
        Place(v.Get("mark_box"),MarkBox,1);Place(v.Get("right_info"),RightInfo,1);
        Text(v.Get("notice"),*c.GetNotice()?Escape(c.GetNotice()):"No clan notice.");
        Text(v.Get("slogan"),*c.GetSlogan()?Escape(c.GetSlogan()):"No slogan.");
        Button(v.Get("notice_edit"),NoticeEdit,EditNotice,m_rmlHover,m_rmlPressed,false,RmlAllowed(EditNotice));
        Button(v.Get("slogan_edit"),SloganEdit,EditSlogan,m_rmlHover,m_rmlPressed,false,RmlAllowed(EditSlogan));
        Button(v.Get("preview"),PreviewBox,Preview,m_rmlHover,m_rmlPressed,false,RmlAllowed(Preview));
        Button(v.Get("apply_mark"),ApplyBox,ApplyMark,m_rmlHover,m_rmlPressed,false,RmlAllowed(ApplyMark));
        for(int i=0;i<4;++i)
        {int rank=6-i;Text(v.Get(Id("rank_slot_",i)),std::string(ClanRank(rank))+"     "+Number(counts[rank])+" / "+Number(Capacity(c.GetLevel(),rank)));}
        Text(v.Get("rank_slot_4"),"Senior and below     "+Number(counts[0]+counts[1]+counts[2]));
        std::string allies;for(int i=0;i<3;++i) if(c.GetAllyID(i)&&c.GetAllyName(i)&&*c.GetAllyName(i))
        {if(!allies.empty()) allies+=", ";allies+=Escape(c.GetAllyName(i));}
        Text(v.Get("alliance"),allies.empty()?"None":allies);
        std::string personal=std::string(ClanRank(c.GetClass()))+"\nContribution: "+Number(c.GetMyClanPoint());
        SYSTEMTIME t=c.GetClanMarkRegTime();
        if(c.GetClass()>=CClan::CLAN_MASTER&&g_pAVATAR->GetClanMarkBack()==0&&t.wYear)
            personal+="\nMark registered: "+std::to_string(t.wYear)+"-"+std::to_string(t.wMonth)+"-"+std::to_string(t.wDay);
        Text(v.Get("personal"),personal);
        Button(v.Get("disband"),DisbandBox,Disband,m_rmlHover,m_rmlPressed,false,RmlAllowed(Disband));
    }
    if(clan&&m_rmlTab==Missions&&!m_rmlEditMode)
        LC::DrawMissionCatalogue(v,c.GetLevel(),ClanPermission(CP::StartMission),m_rmlMissionActive,m_rmlMissionPage,m_rmlHover,m_rmlPressed,GetTickCount(),ClanMissionOwned);

    auto skills=RmlSkills();
    if(clan&&m_rmlTab==Skills&&!m_rmlEditMode)
    {
        Place(v.Get("skills_panel"),SkillsPanel,1);
        SV::Draw(v,m_rmlStatMode,m_rmlStatPage,m_rmlStatSelected,m_rmlStatConfirm,m_rmlHover,m_rmlPressed,ClanPermission(CP::BuySkill));
        if(m_rmlStatMode==SV::Npc)
        {
        for(int i=SV::LegacyRows;i<LC::SkillRows;++i)
            for(const char* pre:{"skill_row_","skill_icon_","skill_name_","skill_meta_"}) LC::Show(v.Get(Id(pre,i)),false);
        LC::Show(v.Get("skill_up"),true);LC::Show(v.Get("skill_down"),true);LC::Show(v.Get("skill_track"),true);
        LC::Show(v.Get("skills_empty"),skills.empty());
        ScrollUI(v,"skill_up","skill_down","skill_track","skill_thumb",SV::LegacyUp,SV::LegacyDown,SV::LegacyTrack,m_rmlSkillOffset,Last((int)skills.size(),SV::LegacyRows),SV::LegacyRows,SkillUp,SkillDown,SkillScroll,m_rmlHover,m_rmlPressed);
        for(int i=0;i<SV::LegacyRows;++i)
        {
            auto* item=i+m_rmlSkillOffset<(int)skills.size()?skills[i+m_rmlSkillOffset]:nullptr;
            for(auto prefix:{"skill_row_","skill_icon_","skill_name_","skill_meta_"}) LC::Show(v.Get(Id(prefix,i)),item!=nullptr);
            if(!item) continue;
            auto b=SV::LegacyRow(i);auto* icon=item->GetIcon();
            Place(v.Get(Id("skill_row_",i)),b,1);Place(v.Get(Id("skill_icon_",i)),SV::LegacyIcon(i),1);
            Label(v,Id("skill_name_",i),{b.x+60,b.y+5,b.w-70,22},Escape(icon->GetName()));
            Label(v,Id("skill_meta_",i),{b.x+60,b.y+27,b.w-70,20},icon->GetSkillLevel()>0?"Level "+Number(icon->GetSkillLevel()):"NPC clan skill");
        }
        }
    }
    if(clan&&m_rmlTab==Permissions)
    {
        auto& permissions=LunaClanPermissionClient::State();
        Text(v.Get("perm_note"),permissions.Status(c.GetClass()));
        for(int a=0;a<PermissionRows;++a)for(int r=1;r<=6;++r)
        {
            auto* el=v.Get("perm_"+std::to_string(a)+"_"+std::to_string(r));
            const bool editable=r<=5&&permissions.MayEdit(c.GetClass());
            const bool allowed=permissions.Allowed(r,a);
            const int hit=PermissionFirst+a*5+r-1;
            el->SetClass("allowed",allowed);el->SetClass("locked",r==6);
            el->SetClass("editable",editable);el->SetClass("hover",editable&&m_rmlHover==hit);
            el->SetClass("pressed",editable&&m_rmlPressed==hit);
            Text(el,allowed?"&#10003;":permissions.Ready()?"-":"...");
        }
    }
    LC::Show(v.Get("editor"),clan&&m_rmlEditMode!=0);
    if(clan&&m_rmlEditMode)
    {
        Text(v.Get("edit_title"),m_rmlEditMode==EditNotice?"Edit clan notice":"Edit clan slogan");
        Text(v.Get("edit_hint"),m_rmlEditMode==EditNotice?"Maximum 366 bytes.":"Maximum 126 bytes.");
        Place(v.Get("edit_field"),EditorBox,1);
        Button(v.Get("save_text"),EditorSave,SaveText,m_rmlHover,m_rmlPressed);
        Button(v.Get("cancel_text"),EditorCancel,CancelText,m_rmlHover,m_rmlPressed);
    }
    if(!::flushSprite()||!LunaRmlDx9::RenderContext(v.context,sw,sh))
    {LC::SetError("Clan sprite flush or render failed.");RmlRestore();return false;}
    if(clan)
    {
        D3DVECTOR pos={float(p.x+18),float(p.y+49),0};
        CClanMarkView::Draw(g_pAVATAR,pos);
        if(m_rmlEditMode) m_rmlEdit->Draw();
        else if(m_rmlTab==Members) m_rmlSearch->Draw();
        else if(m_rmlTab==Info)
        {
            D3DVECTOR cur={float(p.x+32),float(p.y+448),0},pre={float(p.x+79),float(p.y+448),0};
            CClanMarkView::Draw(g_pAVATAR,cur);m_ClanMarkPreView.Draw(pre);
        }
        else if(m_rmlTab==Skills&&m_rmlStatMode!=SV::Npc)
            SV::DrawIcons(p,m_rmlStatMode,m_rmlStatPage,m_rmlStatSelected);
        else if(m_rmlTab==Skills)
        {
            RmlPositionSkills();
            for(int i=0;i<SV::LegacyRows&&i+m_rmlSkillOffset<(int)skills.size();++i)
                skills[i+m_rmlSkillOffset]->RmlDrawIcon();
        }
    }
    return true;
}
int CClanDlg::RmlHit(POINT mouse)
{
    POINT p=GetPosition();int h=LC::Action(m_rmlTab,m_rmlEditMode!=0,mouse.x-p.x,mouse.y-p.y);
    if(h==LC::Close||h==LC::Drag) return h;
    if(!m_rmlClanId) return LC::None;
    if(LC::PermissionHit(h))
        return LunaClanPermissionClient::State().MayEdit(CClan::GetInstance().GetClass())?h:LC::None;
    if(m_rmlTab==LC::Skills&&!m_rmlEditMode&&h!=LC::Close&&h!=LC::Drag&&
       !(h>=LC::TabFirst&&h<LC::TabFirst+5))
    {
        h=SV::Hit(m_rmlStatMode,mouse.x-p.x,mouse.y-p.y);
        auto& cache=LunaClanStatSkillClient::State();
        if(h==SV::Buy&&!cache.CanBuy(m_rmlStatSelected,ClanPermission(CP::BuySkill)))return LC::None;
        if(h==SV::Contribute&&!SV::CanContribute(m_rmlStatSelected))return LC::None;
        if(h>=SV::RowFirst&&h<SV::RowFirst+SV::Rows)
        {
            auto list=cache.List(m_rmlStatMode==SV::Shop);
            if(m_rmlStatPage*SV::Rows+h-SV::RowFirst>=(int)list.size())return LC::None;
        }
    }
    if(h==LC::MissionPrev||h==LC::MissionNext)
    {
        const int count=(int)LunaClanMissionClient::State().List(CClan::GetInstance().GetLevel(),m_rmlMissionActive).size();
        if(!LunaClanMissions::Definitions().IsLoaded()||
           (h==LC::MissionPrev?m_rmlMissionPage<=0:m_rmlMissionPage>=LC::LastMissionPage(count)))
            return LC::None;
    }
    if(h>=LC::MissionActivateFirst&&h<LC::MissionActivateFirst+LC::MissionRows)
    {
        auto& clan=CClan::GetInstance();
        auto& cache=LunaClanMissionClient::State();
        const auto list=cache.List(clan.GetLevel(),m_rmlMissionActive);
        int index=m_rmlMissionPage*LC::MissionRows+h-LC::MissionActivateFirst;
        if(index<0||index>=(int)list.size()) return LC::None;
        if(m_rmlMissionActive)
        {
            if(!CanDonateMission(*list[index],cache.Find(list[index]->id))) return LC::None;
        }
        else if(!cache.CanActivate()||!ClanPermission(CP::StartMission)) return LC::None;
    }
    if(h>=LC::RowFirst&&h<LC::RowFirst+LC::Rows&&m_rmlOffset+h-LC::RowFirst>=(int)RmlMembers(true).size()) return LC::None;
    if(h>=LC::SkillFirst&&h<LC::SkillFirst+SV::LegacyRows&&m_rmlSkillOffset+h-LC::SkillFirst>=(int)RmlSkills().size()) return LC::None;
    return RmlAllowed(h)?h:LC::None;
}
void CClanDlg::RmlDragScroll(int y)
{
    const bool skill=m_rmlPressed==LC::SkillScroll;
    const int max=skill?LC::Last((int)RmlSkills().size(),SV::LegacyRows):LC::Last((int)RmlMembers(true).size());
    const auto track=skill?SV::LegacyTrack:LC::ListTrack;
    int& offset=skill?m_rmlSkillOffset:m_rmlOffset;
    offset=LC::DragValue(track,LC::Thumb(track,offset,max,skill?SV::LegacyRows:LC::Rows),y,m_rmlGrab,max);
    if(skill){RmlResetSkills();RmlPositionSkills();}
}
unsigned CClanDlg::RmlProcess(unsigned msg,WPARAM wp,LPARAM lp)
{
    using namespace LC;
    CTEditBox* focus=m_rmlEditMode?m_rmlEdit:(m_rmlTab==Members?m_rmlSearch:nullptr);
    if(focus&&CTEditBox::s_pFocusEdit==focus)
    {
        // Copy/paste is handled by CGameStateMain using the globally
        // focused native edit box. Let those two shortcuts reach it.
        if(msg==WM_KEYDOWN&&(GetAsyncKeyState(VK_CONTROL)&0x8000)&&(wp=='C'||wp=='V')) return 0;
        if(msg==WM_KEYDOWN&&wp==VK_ESCAPE)
        {if(m_rmlEditMode)RmlCancelEdit();else focus->SetFocus(false);return msg;}
        if(msg==WM_KEYDOWN&&wp==VK_RETURN)
        {if(!m_rmlEditMode)focus->SetFocus(false);return msg;}
        if(msg==WM_CHAR||msg==WM_KEYDOWN||msg==WM_KEYUP||msg==WM_SYSKEYDOWN)
        {focus->Process(msg,wp,lp);return msg;}
    }
    switch(msg)
    {
    case WM_MOUSEMOVE:case WM_LBUTTONDOWN:case WM_LBUTTONUP:case WM_LBUTTONDBLCLK:
    case WM_RBUTTONDOWN:case WM_RBUTTONUP:case WM_RBUTTONDBLCLK:
    case WM_MBUTTONDOWN:case WM_MBUTTONUP:case WM_MBUTTONDBLCLK:case WM_MOUSEWHEEL:break;
    default:return 0;
    }
    POINT mouse={static_cast<short>(LOWORD(lp)),static_cast<short>(HIWORD(lp))};
    if(msg==WM_MOUSEWHEEL&&(!g_pCApp||!ScreenToClient(g_pCApp->GetHWND(),&mouse))) return 0;
    const bool inside=IsInside(mouse.x,mouse.y);
    const bool captured=m_rmlPressed==Drag||m_rmlPressed==ScrollDrag||m_rmlPressed==SkillScroll;
    if(!inside&&!captured)
    {if(msg==WM_LBUTTONUP){m_rmlPressed=None;RmlResetSkills();}return 0;}
    POINT p=GetPosition();int x=mouse.x-p.x,y=mouse.y-p.y;
    int hit=inside?RmlHit(mouse):None;m_rmlHover=hit;
    if(msg==WM_MOUSEWHEEL&&inside&&m_rmlClanId&&!m_rmlEditMode)
    {
        const int steps=static_cast<short>(HIWORD(wp))/WHEEL_DELTA;
        if(m_rmlTab==Members&&Inside(MemberPanel,x,y)) m_rmlOffset=Clamp(m_rmlOffset-steps,0,Last((int)RmlMembers(true).size()));
        if(m_rmlTab==Skills&&Inside(SkillsPanel,x,y))
        {
            if(m_rmlStatMode==SV::Npc)
            {m_rmlSkillOffset=Clamp(m_rmlSkillOffset-steps,0,Last((int)RmlSkills().size(),SV::LegacyRows));RmlResetSkills();RmlPositionSkills();}
            else
            {
                auto& cache=LunaClanStatSkillClient::State();
                const bool history=m_rmlStatMode==SV::History;
                const int count=history?cache.Snapshot().totalHistory:(int)cache.List(m_rmlStatMode==SV::Shop).size();
                m_rmlStatPage=Clamp(m_rmlStatPage-steps,0,SV::LastPage(count,history?SV::HistoryRows:SV::Rows));
                m_rmlStatConfirm=0;
            }
        }
        if(m_rmlTab==Missions&&Inside(MissionPanel,x,y))
        {
            const int count=(int)LunaClanMissionClient::State().List(CClan::GetInstance().GetLevel(),m_rmlMissionActive).size();
            m_rmlMissionPage=Clamp(m_rmlMissionPage-steps,0,LastMissionPage(count));
        }
        if(m_rmlTab==Info&&(Inside(NoticeBox,x,y)||Inside(SloganBox,x,y)))
        {
            auto* ctx=Rml::GetContext(ContextName());auto* doc=ctx?ctx->GetDocument(0):nullptr;
            auto* e=doc?doc->GetElementById(Inside(NoticeBox,x,y)?"notice":"slogan"):nullptr;
            if(e) e->SetScrollTop(e->GetScrollTop()-steps*36.f);
        }
    }
    else if((msg==WM_LBUTTONDOWN||msg==WM_LBUTTONDBLCLK)&&inside)
    {
        if(hit==Search||hit==EditText){if(focus){focus->SetFocus(true);focus->Process(msg,wp,lp);}m_rmlPressed=None;return msg;}
        if(focus&&CTEditBox::s_pFocusEdit==focus)focus->SetFocus(false);
        m_rmlPressed=hit;m_rmlPressedName=m_rmlSelected;
        if(hit==Drag) m_rmlDrag={x,y};
        else if(hit==ScrollDrag||hit==SkillScroll)
        {
            bool skill=hit==SkillScroll;
            auto track=skill?SV::LegacyTrack:ListTrack;
            int max=skill?Last((int)RmlSkills().size(),SV::LegacyRows):Last((int)RmlMembers(true).size());
            auto b=Thumb(track,skill?m_rmlSkillOffset:m_rmlOffset,max,skill?SV::LegacyRows:Rows);
            m_rmlGrab=Inside(b,x,y)?y-b.y:b.h/2;RmlDragScroll(y);
        }
        else if(hit>=MissionActivateFirst&&hit<MissionActivateFirst+MissionRows)
        {
            auto& cache=LunaClanMissionClient::State();
            const auto list=cache.List(CClan::GetInstance().GetLevel(),m_rmlMissionActive);
            const int index=m_rmlMissionPage*MissionRows+hit-MissionActivateFirst;
            m_rmlPressedMissionId=index>=0&&index<(int)list.size()?list[index]->id:0;
            const auto* entry=cache.Find(m_rmlPressedMissionId);
            m_rmlPressedMissionCycle=entry?entry->cycleId:0;
        }
        else if(hit>=RowFirst&&hit<RowFirst+Rows)
        {auto list=RmlMembers(true);m_rmlPressedName=list[m_rmlOffset+hit-RowFirst]->GetName();}
        else if(hit>=SkillFirst&&hit<SkillFirst+SV::LegacyRows)
        {RmlPositionSkills();auto list=RmlSkills();list[m_rmlSkillOffset+hit-SkillFirst]->Process(msg,wp,lp);}
    }
    else if(msg==WM_MOUSEMOVE&&captured)
    {if(m_rmlPressed==Drag)RmlMove(mouse.x-m_rmlDrag.x,mouse.y-m_rmlDrag.y);else RmlDragScroll(y);}
    else if(msg==WM_LBUTTONUP)
    {
        int pressed=m_rmlPressed;m_rmlPressed=None;
        RmlResetSkills();
        if(hit==pressed&&hit!=None)
        {
            if(PermissionHit(hit))
            {
                auto& clan=CClan::GetInstance();auto& state=LunaClanPermissionClient::State();
                if(g_pNet&&state.MayEdit(clan.GetClass()))
                {
                    const int a=(hit-PermissionFirst)/5,r=(hit-PermissionFirst)%5+1;
                    char args[64];sprintf(args,"%u %d %d %d",(unsigned)clan.GetClanNo(),r,a,state.Allowed(r,a)?0:1);
                    state.BeginSet(GetTickCount());g_pNet->Send_cli_CLAN_COMMAND(CP::SetCommand,args);
                }
            }
            else if(hit>=TabFirst&&hit<TabFirst+5)RmlSetTab(hit-TabFirst);
            else if(hit>=FilterFirst&&hit<FilterFirst+3){m_rmlFilter=hit-FilterFirst;m_rmlOffset=0;}
            else if(hit>=RowFirst&&hit<RowFirst+Rows)
            {auto list=RmlMembers(true);int i=m_rmlOffset+hit-RowFirst;if(i<(int)list.size()&&!strcmpi(list[i]->GetName(),m_rmlPressedName.c_str()))RmlSelect(list[i]->GetName());}
            else if(hit==ClearSearch){m_rmlSearch->SetText("");m_rmlOffset=0;m_rmlSearch->SetFocus(true);}
            else if(hit==ScrollUp||hit==ScrollDown)m_rmlOffset=Clamp(m_rmlOffset+(hit==ScrollUp?-1:1),0,Last((int)RmlMembers(true).size()));
            else if(hit==SkillUp||hit==SkillDown){m_rmlSkillOffset=Clamp(m_rmlSkillOffset+(hit==SkillUp?-1:1),0,Last((int)RmlSkills().size(),SV::LegacyRows));RmlPositionSkills();}
            else if(hit>=SV::NavFirst&&hit<SV::NavFirst+4)
            {
                RmlResetSkills();m_rmlStatMode=hit-SV::NavFirst;
                m_rmlStatPage=m_rmlStatSelected=m_rmlStatConfirm=0;
                LunaClanStatSkillClient::State().CancelQueued();RmlPositionSkills();
            }
            else if(hit>=SV::RowFirst&&hit<SV::RowFirst+SV::Rows)
            {
                auto list=LunaClanStatSkillClient::State().List(m_rmlStatMode==SV::Shop);
                int i=m_rmlStatPage*SV::Rows+hit-SV::RowFirst;
                if(i<(int)list.size()){m_rmlStatSelected=list[i];m_rmlStatConfirm=0;}
            }
            else if(hit==SV::Previous||hit==SV::Next)
            {
                auto& cache=LunaClanStatSkillClient::State();const bool hist=m_rmlStatMode==SV::History;
                int count=hist?cache.Snapshot().totalHistory:(int)cache.List(m_rmlStatMode==SV::Shop).size();
                if(cache.Ready())m_rmlStatPage=Clamp(m_rmlStatPage+(hit==SV::Previous?-1:1),0,SV::LastPage(count,hist?SV::HistoryRows:SV::Rows));
                m_rmlStatConfirm=0;
            }
            else if(hit==SV::Contribute)
            {if(m_rmlStatMode==SV::Owned)OpenClanStatDonation(m_rmlStatSelected);}
            else if(hit==SV::Buy)
            {
                auto& cache=LunaClanStatSkillClient::State();
                if(cache.CanBuy(m_rmlStatSelected,ClanPermission(CP::BuySkill)))
                {
                    if(m_rmlStatConfirm==m_rmlStatSelected)
                    {cache.QueueBuy(m_rmlStatSelected,true);m_rmlStatConfirm=0;}
                    else m_rmlStatConfirm=m_rmlStatSelected;
                }
            }
            else if(hit==MissionAvailable||hit==MissionActive)
            {
                m_rmlMissionActive=hit==MissionActive;
                m_rmlMissionPage=0;
            }
            else if(hit>=MissionActivateFirst&&hit<MissionActivateFirst+MissionRows)
            {
                auto& cache=LunaClanMissionClient::State();
                auto& clan=CClan::GetInstance();
                const auto list=cache.List(clan.GetLevel(),m_rmlMissionActive);
                const int index=m_rmlMissionPage*MissionRows+hit-MissionActivateFirst;
                if(g_pNet&&index>=0&&index<(int)list.size()&&list[index]->id==m_rmlPressedMissionId)
                {
                    const auto* def=list[index];
                    if(m_rmlMissionActive)
                    {
                        const auto* e=cache.Find(def->id);
                        if(e&&e->cycleId==m_rmlPressedMissionCycle) OpenClanDonation(*def,*e);
                    }
                    else if(cache.CanActivate()&&ClanPermission(CP::StartMission)&&cache.QueueActivation(def->id))
                        SendClanMissionRequest(cache.BeginQueued(GetTickCount()));
                }
                m_rmlPressedMissionId=0;m_rmlPressedMissionCycle=0;
            }
            else if(hit==MissionPrev||hit==MissionNext)
            {
                const int count=(int)LunaClanMissionClient::State().List(CClan::GetInstance().GetLevel(),m_rmlMissionActive).size();
                m_rmlMissionPage=Clamp(m_rmlMissionPage+(hit==MissionPrev?-1:1),0,LastMissionPage(count));
            }
            else if(hit<Whisper||hit>Entrust||m_rmlSelected==m_rmlPressedName)RmlAction(hit);
        }
    }
    return msg;
}
void CClanDlg::RmlUpdate(POINT mouse)
{
    using namespace LC;
    RmlSync();RmlPositionEdits();
    const bool active=g_pCApp&&g_pCApp->IsActive();
    if(!active||!(GetAsyncKeyState(VK_LBUTTON)&0x8000))
    {if(m_rmlPressed!=None) RmlResetSkills();m_rmlPressed=None;}
    if(active&&m_rmlPressed==Drag)RmlMove(mouse.x-m_rmlDrag.x,mouse.y-m_rmlDrag.y);
    if(active&&(m_rmlPressed==ScrollDrag||m_rmlPressed==SkillScroll))RmlDragScroll(mouse.y-GetPosition().y);
    const CTDialog* top=CTDialog::GetProcessMouseOverDialog();m_rmlHover=None;
    if(active&&IsInside(mouse.x,mouse.y)&&(!top||top==this))
    {
        CTDialog::SetProcessMouseOverDialog(this);CWinCtrl::SetProcessMouseOver(true);
        m_rmlHover=RmlHit(mouse);
    }
    if(active&&m_rmlTab==Skills&&!m_rmlEditMode&&m_rmlClanId&&m_rmlStatMode==SV::Npc)
    {
        RmlPositionSkills();auto skills=RmlSkills();
        for(int i=0;i<SV::LegacyRows&&i+m_rmlSkillOffset<(int)skills.size();++i)
            skills[i+m_rmlSkillOffset]->Update(mouse);
    }
    if(active&&m_rmlTab==Skills&&!m_rmlEditMode&&(m_rmlStatMode==SV::Shop||m_rmlStatMode==SV::Owned))
    {
        const POINT p=GetPosition();
        const int row=m_rmlHover-SV::RowFirst;
        if(row>=0&&row<SV::Rows&&LC::Inside(SV::Icon(row),mouse.x-p.x,mouse.y-p.y))
        {
            auto list=LunaClanStatSkillClient::State().List(m_rmlStatMode==SV::Shop);
            const int index=m_rmlStatPage*SV::Rows+row;
            if(index<(int)list.size())if(const auto* d=SV::Definition(list[index],m_rmlStatMode==SV::Shop))
                SV::Tooltip(mouse,*d,m_rmlStatMode==SV::Shop);
        }
        else if(LC::Inside(SV::DetailIcon,mouse.x-p.x,mouse.y-p.y)&&m_rmlStatSelected)
        {if(const auto* d=SV::Definition(m_rmlStatSelected,m_rmlStatMode==SV::Shop))
            SV::Tooltip(mouse,*d,m_rmlStatMode==SV::Shop);}
    }
    if(CTCommand* command=GetTCommand())
    {if(command->Exec(this))delete command;else if(command->IsWaitExecSucceed())Push_Front_Cmd(command);else Push_Back_Cmd(command);}
}
void CClanDlg::Update(POINT mouse)
{
    if(!IsVision()) return;
    if(RmlPrepare()){RmlUpdate(mouse);return;}
    CTDialog::Update(mouse);
}
