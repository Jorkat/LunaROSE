#include "stdafx.h"
#include ".\partyoptiondlg.h"
#include "../../GameData/CParty.h"
#include "../../GameData/Event/CTEventParty.h"
#include "../interface/it_mgr.h"
#include "../interface/TypeResource.h"
#include "../../GameCommon/StringManager.h"
#include "../../CClientStorage.h"



#include "TButton.h"
#include "TRadioBox.h"
#include "TCheckBox.h"
#include "../RmlUi/LunaRmlSocialInput.h"
#include "../../Object.h"
CPartyOptionDlg::CPartyOptionDlg(void)
{
	m_party_rule = 0;
}

CPartyOptionDlg::~CPartyOptionDlg(void)
{
}

unsigned CPartyOptionDlg::Process( unsigned uiMsg, WPARAM wParam, LPARAM lParam )
{
	if(!IsVision())return 0;
    if(m_social.active)
    {
        if(LunaRmlSocial::CanUse(LunaRmlSocial::Settings))return ProcessModern(uiMsg,wParam,lParam);
        LunaRmlSocial::Restore(*this,m_social);
    }

	if( unsigned uiProcID = CTDialog::Process( uiMsg, wParam, lParam ) )
	{
		switch( uiMsg )
		{
		case WM_LBUTTONUP:
			OnLButtonUp( uiProcID );
			break;
		default:
			break;
		}
		return uiMsg;
	}
	return 0;
}

void CPartyOptionDlg::OnLButtonUp( unsigned uiProcID )
{
	switch( uiProcID )
	{
	case IID_BTN_CLOSE:
		Hide();
		break;
	case IID_BTN_CONFIRM:
		{
			CWinCtrl* pCtrl = Find( IID_CHECKBOX_SHOW_PARTYMEMBER_HPGUAGE );
			if( pCtrl && pCtrl->GetControlType() == CTRL_CHECKBOX )
			{
				CTCheckBox* p =(CTCheckBox*)pCtrl;
				if( p->IsCheck() )
					g_ClientStorage.SetShowPartyMemberHpGuage( true );
				else
					g_ClientStorage.SetShowPartyMemberHpGuage( false );
			}

			if( !CanEdit() )///파티장이 아닐경우에는 다른 옵션 변경은 무시( 정상적으로는 변하지도 않는다. );
			{
				Hide();			
				break;
			}

			BYTE btPartyRule = m_party_rule & ~(BIT_PARTY_RULE_ITEM_TO_ORDER|BIT_PARTY_RULE_EXP_PER_PLAYER);
			pCtrl = Find( IID_RADIOBOX_ITEM );
			assert( pCtrl );
			if( pCtrl == NULL ) break;
			if( pCtrl->GetControlType() != CTRL_RADIOBOX ) break;

			CTRadioBox* pRadioBox = (CTRadioBox*)pCtrl;
			UINT uiPressedBtn = pRadioBox->GetPressedButtonID();
			switch( uiPressedBtn )
			{
			case IID_RADIOBUTTON_ITEM_PICK:
				break;
			case IID_RADIOBUTTON_ITEM_SEQUENCE:
				btPartyRule |= BIT_PARTY_RULE_ITEM_TO_ORDER;
				break;
			default:
				assert( 0 && "Invalid Selected RadioButton" );
				break;
			}

			///유저가 입력한 값을 이전 값으로 돌리고 갱신이 될경우에는 서버에서 받아서 바꾸도록한다.
			if( m_party_rule & BIT_PARTY_RULE_ITEM_TO_ORDER )
				pRadioBox->SetPressedButton( IID_RADIOBUTTON_ITEM_SEQUENCE );
			else
				pRadioBox->SetPressedButton( IID_RADIOBUTTON_ITEM_PICK );


			
			pCtrl = Find( IID_RADIOBOX_EXP );
			assert( pCtrl );
			if( pCtrl == NULL ) break;
			if( pCtrl->GetControlType() != CTRL_RADIOBOX ) break;

			pRadioBox = (CTRadioBox*)pCtrl;
			uiPressedBtn = pRadioBox->GetPressedButtonID();
			switch( uiPressedBtn )
			{
			case IID_RADIOBOX_EXP_EQUALITY:
				break;
			case IID_RADIOBOX_EXP_RATIO_LEVEL:
				btPartyRule |= BIT_PARTY_RULE_EXP_PER_PLAYER;
				break;
			default:
				assert( 0 && "Invalid Selected RadioButton" );
				break;
			}

			///유저가 입력한 값을 이전 값으로 돌리고 갱신이 될경우에는 서버에서 받아서 바꾸도록한다.
			if( m_party_rule & BIT_PARTY_RULE_EXP_PER_PLAYER )
				pRadioBox->SetPressedButton( IID_RADIOBOX_EXP_RATIO_LEVEL );
			else
				pRadioBox->SetPressedButton( IID_RADIOBOX_EXP_EQUALITY );


			CParty::GetInstance().SendChangePartyRule( btPartyRule );
			Hide();
		}
		break;
	default:
		break;
	}
}
void CPartyOptionDlg::Update( CObservable* pObservable, CTObject* pObj )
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
	case CTEventParty::EID_CHANGE_RULE:
		{
            m_social.pressed=LunaRmlSocial::None;
			BYTE btRule		= pEvent->GetRule();
			m_party_rule	= btRule;
			g_itMGR.AppendChatMsg( STR_CHANGED_PARTY_CONFIG, IT_MGR::CHAT_TYPE_SYSTEM );

			CWinCtrl* pCtrl = Find( IID_RADIOBOX_ITEM );
			assert( pCtrl );
			if( pCtrl == NULL ) break;
			if( pCtrl->GetControlType() != CTRL_RADIOBOX ) break;

			CTRadioBox* pRadioBox = (CTRadioBox*)pCtrl;
			
			if( btRule & BIT_PARTY_RULE_ITEM_TO_ORDER )
			{
				g_itMGR.AppendChatMsg(CStr::Printf("%s: %s", STR_ITEM_PICKUP_RIGHT, STR_PARTY_ITEM_PICKUP_SEQENCE) , IT_MGR::CHAT_TYPE_SYSTEM  );
				pRadioBox->SetPressedButton( IID_RADIOBUTTON_ITEM_SEQUENCE );
			}
			else
			{
				g_itMGR.AppendChatMsg(CStr::Printf( "%s: %s",STR_ITEM_PICKUP_RIGHT, STR_PARTY_ITEM_PICKUP_RIGHT_ALL), IT_MGR::CHAT_TYPE_SYSTEM );
				pRadioBox->SetPressedButton( IID_RADIOBUTTON_ITEM_PICK );
			}

			pCtrl = Find( IID_RADIOBOX_EXP );
			assert( pCtrl );
			if( pCtrl == NULL ) break;
			if( pCtrl->GetControlType() != CTRL_RADIOBOX ) break;
			pRadioBox = (CTRadioBox*)pCtrl;

			if( btRule & BIT_PARTY_RULE_EXP_PER_PLAYER )
			{
				g_itMGR.AppendChatMsg(CStr::Printf("%s: %s", CStringManager::GetSingleton().GetAbility( AT_EXP ), STR_PARTY_EXP_LEVELRATE), IT_MGR::CHAT_TYPE_SYSTEM );
				pRadioBox->SetPressedButton( IID_RADIOBOX_EXP_RATIO_LEVEL );
			}
			else
			{
				g_itMGR.AppendChatMsg(CStr::Printf("%s: %s", 
						CStringManager::GetSingleton().GetAbility( AT_EXP ),
						STR_PARTY_EXP_EQUALITY), 
						IT_MGR::CHAT_TYPE_SYSTEM 
				);
				pRadioBox->SetPressedButton( IID_RADIOBOX_EXP_EQUALITY );
			}
		}
		break;
    case CTEventParty::EID_CHANGE_LEADER:
        m_social.pressed=LunaRmlSocial::None;
        SetRuleControls();
        break;
    case CTEventParty::EID_CLEAR:
        if(IsVision())Hide();
        break;

	default:
		break;
	}

}

void CPartyOptionDlg::Draw()
{
	if(!IsVision())return;
    if(DrawModern())return;
	CTDialog::Draw();

	D3DXMATRIX mat;	
	D3DXMatrixTranslation( &mat, (float)m_sPosition.x, (float)m_sPosition.y,0.0f);
	::setTransformSprite( mat );

	::drawFont( g_GameDATA.m_hFONT[ FONT_NORMAL ], true, 20,  38, g_dwBLACK, STR_PARTYEXP_DISTRIBUTE_FORM );

	::drawFont( g_GameDATA.m_hFONT[ FONT_NORMAL ], true, 38,  55, g_dwBLACK, STR_PARTY_EXP_EQUALITY);

	::drawFont( g_GameDATA.m_hFONT[ FONT_NORMAL ], true, 38,  77, g_dwBLACK, STR_PARTY_EXP_LEVELRATE);

	::drawFont( g_GameDATA.m_hFONT[ FONT_NORMAL ], true, 20, 104, g_dwBLACK, STR_ITEM_PICKUP_RIGHT);

	::drawFont( g_GameDATA.m_hFONT[ FONT_NORMAL ], true, 38, 122, g_dwBLACK, STR_PARTY_ITEM_PICKUP_RIGHT_ALL);

	::drawFont( g_GameDATA.m_hFONT[ FONT_NORMAL ], true, 38, 144, g_dwBLACK, STR_PARTY_ITEM_PICKUP_SEQENCE);

	::drawFont( g_GameDATA.m_hFONT[ FONT_NORMAL ], true, 38, 182, g_dwBLACK, STR_SHOW_PARTYMEMBER_HPGUAGE);
}

void CPartyOptionDlg::Show()
{
    if(!CParty::GetInstance().HasParty())return;
    if(IsVision())return;
    CTDialog::Show();
    SetRuleControls();
	if( CWinCtrl* pCtrl = Find( IID_CHECKBOX_SHOW_PARTYMEMBER_HPGUAGE ) )
	{
		if( pCtrl->GetControlType() == CTRL_CHECKBOX )
		{
			CTCheckBox* p =(CTCheckBox*)pCtrl;
			if( g_ClientStorage.IsShowPartyMemberHpGuage() )
				p->SetCheck();
			else
				p->SetUncheck();
		}
	}
    LunaRmlSocial::View view;
    if(LunaRmlSocial::Ensure(LunaRmlSocial::Settings,::getScreenWidth(),::getScreenHeight(),view))
        LunaRmlSocial::Apply(*this,m_social,LunaRmlSocial::SettingsW,LunaRmlSocial::SettingsH);
}
	
bool CPartyOptionDlg::Create( const char* IDD )
{
	if( CTDialog::Create( IDD ) )
	{
		CWinCtrl* pCtrl = Find( IID_BTN_CONFIRM );
		if( pCtrl && pCtrl->GetControlType() == CTRL_BUTTON )
		{
			CTButton* p = (CTButton*)pCtrl;
			p->SetText( STR_OK );
		}
		return true;
	}
	return false;
}

bool CPartyOptionDlg::CanEdit()
{
    return g_pAVATAR&&CParty::GetInstance().HasParty()&&CParty::GetInstance().IsPartyLeader();
}

void CPartyOptionDlg::SetRuleControls()
{
    const bool leader=CanEdit();
    const unsigned ids[]={IID_RADIOBUTTON_ITEM_PICK,IID_RADIOBUTTON_ITEM_SEQUENCE,IID_RADIOBOX_EXP_EQUALITY,IID_RADIOBOX_EXP_RATIO_LEVEL};
    for(auto id:ids)SetEnableChild(id,leader);
    if(auto* ctrl=Find(IID_RADIOBOX_ITEM))
        if(ctrl->GetControlType()==CTRL_RADIOBOX)static_cast<CTRadioBox*>(ctrl)->SetPressedButton((m_party_rule&BIT_PARTY_RULE_ITEM_TO_ORDER)?IID_RADIOBUTTON_ITEM_SEQUENCE:IID_RADIOBUTTON_ITEM_PICK);
    if(auto* ctrl=Find(IID_RADIOBOX_EXP))
        if(ctrl->GetControlType()==CTRL_RADIOBOX)static_cast<CTRadioBox*>(ctrl)->SetPressedButton((m_party_rule&BIT_PARTY_RULE_EXP_PER_PLAYER)?IID_RADIOBOX_EXP_RATIO_LEVEL:IID_RADIOBOX_EXP_EQUALITY);
}

void CPartyOptionDlg::Hide()
{
    LunaRmlSocial::Restore(*this,m_social);
    CTDialog::Hide();
}

bool CPartyOptionDlg::DrawModern()
{
    using namespace LunaRmlSocial;
    View view;
    auto* exp=Find(IID_RADIOBOX_EXP);auto* loot=Find(IID_RADIOBOX_ITEM);auto* hp=Find(IID_CHECKBOX_SHOW_PARTYMEMBER_HPGUAGE);
    if(!exp||exp->GetControlType()!=CTRL_RADIOBOX||!loot||loot->GetControlType()!=CTRL_RADIOBOX||!hp||hp->GetControlType()!=CTRL_CHECKBOX||
       !LunaRmlSocial::Ensure(Settings,::getScreenWidth(),::getScreenHeight(),view))
    {Restore(*this,m_social);return false;}
    Apply(*this,m_social,SettingsW,SettingsH);
    const POINT pos=GetPosition();Panel(view,pos.x,pos.y,SettingsW,SettingsH);
    const bool leader=CanEdit();
    const bool expLevel=static_cast<CTRadioBox*>(exp)->GetPressedButtonID()==IID_RADIOBOX_EXP_RATIO_LEVEL;
    const bool lootOrder=static_cast<CTRadioBox*>(loot)->GetPressedButtonID()==IID_RADIOBUTTON_ITEM_SEQUENCE;
    const bool showHp=static_cast<CTCheckBox*>(hp)->IsCheck();
    Text(view.Get("rights"),leader?"You are the party leader.":"Only the party leader can edit distribution.");
    Button(view.Get("close"),SettingsClose,Close,m_social);
    Choice(view,"exp_equal",SettingsExpEqual,ExpEqual,m_social,!expLevel,leader);
    Choice(view,"exp_level",SettingsExpLevel,ExpLevel,m_social,expLevel,leader);
    Choice(view,"loot_share",SettingsLootShare,LootShare,m_social,!lootOrder,leader);
    Choice(view,"loot_order",SettingsLootOrder,LootOrder,m_social,lootOrder,leader);
    Choice(view,"hp",SettingsHp,HpToggle,m_social,showHp,true);
    Button(view.Get("cancel"),SettingsCancel,Close,m_social);
    Button(view.Get("save"),SettingsSave,Save,m_social);
    if(!Render(view)){Restore(*this,m_social);return false;}
    return true;
}

unsigned CPartyOptionDlg::ProcessModern(unsigned msg,WPARAM wp,LPARAM lp)
{
    using namespace LunaRmlSocial;
    POINT mouse;
    if(!MouseMessage(msg)||!MousePoint(msg,lp,mouse))return 0;
    const bool inside=IsInside(mouse.x,mouse.y);const POINT pos=GetPosition();
    const int action=inside?SettingsAction(mouse.x-pos.x,mouse.y-pos.y):None;
    if(DragMessage(*this,m_social,msg,wp,mouse))return msg;
    if(msg==WM_LBUTTONDOWN)
    {
        m_social.pressed=None;
        if(!inside)return 0;
        BeginClick(*this,m_social,action,mouse);return msg;
    }
    if(msg==WM_LBUTTONUP)
    {
        const int pressed=m_social.pressed;m_social.pressed=None;
        if(inside&&pressed==action)
        {
            if(action==Close)OnLButtonUp(IID_BTN_CLOSE);
            else if(action==Save)OnLButtonUp(IID_BTN_CONFIRM);
            else if(action==HpToggle)
            {
                auto* ctrl=Find(IID_CHECKBOX_SHOW_PARTYMEMBER_HPGUAGE);
                if(ctrl&&ctrl->GetControlType()==CTRL_CHECKBOX){auto* check=static_cast<CTCheckBox*>(ctrl);if(check->IsCheck())check->SetUncheck();else check->SetCheck();}
            }
            else if(CanEdit())
            {
                if(action==ExpEqual||action==ExpLevel)
                {
                    auto* ctrl=Find(IID_RADIOBOX_EXP);
                    if(ctrl&&ctrl->GetControlType()==CTRL_RADIOBOX)static_cast<CTRadioBox*>(ctrl)->SetPressedButton(action==ExpLevel?IID_RADIOBOX_EXP_RATIO_LEVEL:IID_RADIOBOX_EXP_EQUALITY);
                }
                else if(action==LootShare||action==LootOrder)
                {
                    auto* ctrl=Find(IID_RADIOBOX_ITEM);
                    if(ctrl&&ctrl->GetControlType()==CTRL_RADIOBOX)static_cast<CTRadioBox*>(ctrl)->SetPressedButton(action==LootOrder?IID_RADIOBUTTON_ITEM_SEQUENCE:IID_RADIOBUTTON_ITEM_PICK);
                }
            }
        }
        return inside||pressed!=None?msg:0;
    }
    return inside?msg:0;
}

void CPartyOptionDlg::Update(POINT mouse)
{
    using namespace LunaRmlSocial;
    if(!IsVision())return;
    if(!CParty::GetInstance().HasParty()){Hide();return;}
    if(m_social.active&&!CanUse(Settings))Restore(*this,m_social);
    if(!m_social.active){CTDialog::Update(mouse);return;}
    UpdatePointer(*this,m_social,mouse);
    if(m_social.over){const POINT pos=GetPosition();m_social.hover=SettingsAction(mouse.x-pos.x,mouse.y-pos.y);}
    Commands(*this);
}
