#include "stdafx.h"
#include ".\clanorganizedlg.h"
#include "JTable.h"
#include "subclass/ClanMark.h"
#include "../IO_ImageRes.h"
#include "../CTDrawImpl.h"
#include "../IT_MGR.h"
#include "../../Network/CNetwork.h"
#include "../../GameCommon/CFilterWord.h"

#include "TEditBox.h"
#include "TCommand.h"
#include "../../CApplication.h"
#include "../../OBJECT.h"
#include "../RmlUi/LunaRmlCreateClan.h"
CClanOrganizeDlg::CClanOrganizeDlg(void)
{
	m_iSelectedClanBack		= 0;
	m_iSelectedClanCenter	= 0;
}

CClanOrganizeDlg::~CClanOrganizeDlg(void)
{

}

unsigned CClanOrganizeDlg::Process( unsigned uiMsg, WPARAM wParam, LPARAM lParam )
{
	if( !IsVision() ) return 0;
    if(m_rml.active)
    {
        if(LunaRmlCreateClan::CanUse())return ProcessRml(uiMsg,wParam,lParam);
        RestoreRml();
    }
	if( unsigned uiProcID = CTDialog::Process( uiMsg, wParam,lParam ))
	{
		switch( uiMsg )
		{
		case WM_LBUTTONUP:
			{
				switch( uiProcID )
				{
				case IID_BTN_CONFIRM:
					OrganizeClan();
					break;
				case IID_BTN_CLOSE:
				case IID_BTN_CANCEL:
					Hide();
					break;
				default:
					break;
				}
			}
		case WM_LBUTTONDOWN:
			OnLButtonDown( uiProcID, wParam, lParam );
			break;
		default:
			break;
		}
		return uiMsg;
	}
	return 0;
}

bool CClanOrganizeDlg::Create( const char* IDD )
{
	bool bRet = false;
	if( bRet = CTDialog::Create( IDD ) )
	{
		CWinCtrl* pCtrl = Find( IID_TABLE_CLANCENTER );
		assert( pCtrl ); if( pCtrl == NULL ) return true;


		CJTable* pTable = (CJTable*)pCtrl;

		
		CClanMark* pMark = NULL;
		CImageRes* pRes = CImageResManager::GetSingleton().GetImageRes( IMAGE_RES_CLANCENTER );
		if( pRes )
		{
			for( int i = 1; i < pRes->GetSpriteCount(); ++i )
			{
				pMark = new CClanMark;
				pMark->SetModuleID( IMAGE_RES_CLANCENTER );
				pMark->SetGraphicID( i );
				pMark->SetControlID( i );
				pTable->Add( pMark );
			}

            m_rml.SetCounts(pRes->GetSpriteCount()-1,m_rml.count[LunaRmlCreateClan::Background]);
            if(m_rml.count[LunaRmlCreateClan::Symbol]>0)
                m_iSelectedClanCenter=rand()%m_rml.count[LunaRmlCreateClan::Symbol]+1;
		}

		pCtrl = Find( IID_TABLE_CLANBACK );
		assert( pCtrl ); if( pCtrl == NULL ) return true;


		pTable = (CJTable*)pCtrl;

		pMark = NULL;
		pRes = CImageResManager::GetSingleton().GetImageRes( IMAGE_RES_CLANBACK );
		if( pRes )
		{
			for( int i = 1; i < pRes->GetSpriteCount(); ++i )
			{
				pMark = new CClanMark;
				pMark->SetModuleID( IMAGE_RES_CLANBACK );
				pMark->SetControlID( i );
				pMark->SetGraphicID( i );
				pTable->Add( pMark );
			}

            m_rml.SetCounts(m_rml.count[LunaRmlCreateClan::Symbol],pRes->GetSpriteCount()-1);
            if(m_rml.count[LunaRmlCreateClan::Background]>0)
                m_iSelectedClanBack=rand()%m_rml.count[LunaRmlCreateClan::Background]+1;
		}


	}
	return bRet;
}

void CClanOrganizeDlg::Draw()
{
	if( !IsVision() ) return;
    if(DrawRml())return;
	CTDialog::Draw();

    if(LunaRmlCreateClan::Valid(m_rml.count[LunaRmlCreateClan::Background],m_iSelectedClanBack))
	    g_DrawImpl.Draw( (int)m_sPosition.x + 186, (int)m_sPosition.y + 162, IMAGE_RES_CLANBACK,   m_iSelectedClanBack );
    if(LunaRmlCreateClan::Valid(m_rml.count[LunaRmlCreateClan::Symbol],m_iSelectedClanCenter))
	    g_DrawImpl.Draw( (int)m_sPosition.x + 186, (int)m_sPosition.y + 162, IMAGE_RES_CLANCENTER, m_iSelectedClanCenter );
}

void CClanOrganizeDlg::OnLButtonDown( unsigned uiMsg, WPARAM wParam, LPARAM lParam )
{
	switch( uiMsg )
	{
	case IID_TABLE_CLANCENTER:
		{
			CWinCtrl* pCtrl = Find( IID_TABLE_CLANCENTER );
			assert( pCtrl ); if( pCtrl == NULL ) return;

			CJTable* pTable = (CJTable*)pCtrl;
			m_iSelectedClanCenter = pTable->GetSelectedItemID();
			break;
		}
	case IID_TABLE_CLANBACK:
		{
			CWinCtrl* pCtrl = Find( IID_TABLE_CLANBACK );
			assert( pCtrl ); if( pCtrl == NULL ) return;

			CJTable* pTable = (CJTable*)pCtrl;
			m_iSelectedClanBack = pTable->GetSelectedItemID();
		}
		break;
	default:
		break;
	}
}

void CClanOrganizeDlg::OrganizeClan()
{
	//조건 체크
	//1. 내가 다른 클랜에 가입하지 않았다.
	//2. 돈이나..레벨등의 조건에 만족한다.
	
    if(!g_pAVATAR)return;
    if(!LunaRmlCreateClan::Valid(m_rml.count[LunaRmlCreateClan::Symbol],m_iSelectedClanCenter)||
        !LunaRmlCreateClan::Valid(m_rml.count[LunaRmlCreateClan::Background],m_iSelectedClanBack))
    {
        g_itMGR.OpenMsgBox("Select a valid clan emblem.");
        return;
    }
	if( g_pAVATAR->Get_LEVEL() >= LunaRmlCreateClan::RequiredLevel &&
        g_pAVATAR->Get_MONEY() >= LunaRmlCreateClan::RequiredZulie )
	{
		CWinCtrl* pCtrl = Find( IID_EDIT_TITLE );
		assert( pCtrl && pCtrl->GetControlType() == CTRL_EDITBOX );
		if( pCtrl == NULL ) return;
		if( pCtrl->GetControlType() != CTRL_EDITBOX ) return;

		CTEditBox* pEditBox = (CTEditBox*)pCtrl;
		char* pszTitle = pEditBox->get_text();
		if(!pszTitle||!*pszTitle)
        {
            g_itMGR.OpenMsgBox("Please enter a clan name.");
            return;
        }

		if( !CFilterWord::GetInstance().IsValidName( pszTitle ) )
		{
			g_itMGR.OpenMsgBox(STR_INVALID_CHARACTER_NAME );
			pEditBox->clear_text();
			return;
		}



		pCtrl = Find( IID_EDIT_SLOGAN );
		if( pCtrl == NULL ) return;
		if( pCtrl->GetControlType() != CTRL_EDITBOX ) return;

		pEditBox = (CTEditBox*)pCtrl;
		char* pszSlogan = pEditBox->get_text();

		if( pszSlogan == NULL )
		{
			g_itMGR.OpenMsgBox( STR_CLAN_INPUT_SLOGAN );
			return;
		}

		if( !pszSlogan[0] )
		{
			g_itMGR.OpenMsgBox( STR_CLAN_INPUT_SLOGAN );
			return;
		}

		g_pNet->Send_cli_CLAN_CREATE( (WORD)m_iSelectedClanBack,(WORD)m_iSelectedClanCenter, pszTitle, pszSlogan );

	}
	else
	{
		std::string strMsg = STR_CLAN_RESULT_CLAN_CREATE_NO_CONDITION;
		strMsg.append(", ");
		strMsg.append( STR_CLAN_CREATE_CONDITION );
		g_itMGR.OpenMsgBox( strMsg.c_str() );
	}
}

namespace
{
    CTEditBox* ClanEdit(CTDialog& d,int id)
    {
        CWinCtrl* ctrl=d.Find(id);
        return ctrl&&ctrl->GetControlType()==CTRL_EDITBOX?static_cast<CTEditBox*>(ctrl):nullptr;
    }
    struct ClanEditAccess:CTEditBox
    {
        static DWORD CTEditBox::* Color(){return &ClanEditAccess::m_dwTextColor;}
        static bool CTEditBox::* Multiline(){return &ClanEditAccess::m_bMultiline;}
    };
    void ApplyClanEdit(LunaRmlCreateClan::EditGeometry& g,CTEditBox& e,
        LunaRmlCreateClan::Box b,bool multiline)
    {
        if(!g.saved)
        {
            const POINT p=e.GetOffset();g.x=p.x;g.y=p.y;g.w=e.GetWidth();g.h=e.GetHeight();
            g.color=e.*ClanEditAccess::Color();g.multiline=e.*ClanEditAccess::Multiline();g.saved=true;
        }
        e.SetOffset(b.x+8,b.y+6);e.SetWidth(b.w-16);e.SetHeight(b.h-12);
        e.SetTextColor(0);e.SetMultiline(multiline);
    }
    void RestoreClanEdit(LunaRmlCreateClan::EditGeometry& g,CTEditBox* e)
    {
        if(g.saved&&e)
        {
            e->SetOffset(g.x,g.y);e->SetWidth(g.w);e->SetHeight(g.h);
            e->*ClanEditAccess::Color()=static_cast<DWORD>(g.color);
            e->SetMultiline(g.multiline);
        }
        g.saved=false;
    }
    void BlurClanEdit(CTEditBox* e){if(e&&e->IsFocus())e->SetFocus(false);}
    bool EmptyClanEdit(CTEditBox* e)
    {const char* text=e?e->get_text():nullptr;return !text||!*text;}
    bool ClanMouseMessage(UINT msg)
    {
        switch(msg)
        {
        case WM_MOUSEMOVE:case WM_LBUTTONDOWN:case WM_LBUTTONUP:case WM_LBUTTONDBLCLK:
        case WM_RBUTTONDOWN:case WM_RBUTTONUP:case WM_RBUTTONDBLCLK:
        case WM_MBUTTONDOWN:case WM_MBUTTONUP:case WM_MBUTTONDBLCLK:case WM_MOUSEWHEEL:return true;
        default:return false;
        }
    }
    bool ClanKeyMessage(UINT msg)
    {return msg==WM_KEYDOWN||msg==WM_CHAR||msg==WM_KEYUP||msg==WM_SYSKEYDOWN;}
    void DrawClanMark(int module,int id,POINT pos,LunaRmlCreateClan::Box box,int inset)
    {
        CImageRes* res=CImageResManager::GetSingleton().GetImageRes(module);
        if(!res||id<=0||id>=res->GetSpriteCount())return;
        stSprite* sprite=res->GetSprite(id);
        stTexture* texture=res->GetTexture(id);
        if(!sprite||!texture||!texture->m_Texture||sprite->m_Rect.right<=sprite->m_Rect.left||
            sprite->m_Rect.bottom<=sprite->m_Rect.top)return;
        g_DrawImpl.DrawFit(int(pos.x)+box.x+inset,int(pos.y)+box.y+inset,module,id,
            box.w-2*inset,box.h-2*inset,D3DCOLOR_RGBA(255,255,255,255));
    }
}

void CClanOrganizeDlg::Show()
{
    CTDialog::Show();
    m_rml.firstOpen=true;m_rml.ResetInput();
    m_rml.ShowSelections(m_iSelectedClanCenter,m_iSelectedClanBack);
}

void CClanOrganizeDlg::Hide()
{
    RestoreRml();
    m_rml.ResetInput();CTDialog::Hide();
}

void CClanOrganizeDlg::MoveWindow(POINT pt)
{
    CTDialog::MoveWindow(pt);
    if(m_rml.active)
    {
        const POINT pos=GetPosition();
        if(auto* edit=ClanEdit(*this,IID_EDIT_TITLE))edit->MoveWindow(pos);
        if(auto* edit=ClanEdit(*this,IID_EDIT_SLOGAN))edit->MoveWindow(pos);
    }
}

void CClanOrganizeDlg::MoveRml(int x,int y,bool force)
{
    using namespace LunaRmlCreateClan;
    x=Clamp(x,0,int(::getScreenWidth())-GetWidth());y=Clamp(y,0,int(::getScreenHeight())-GetHeight());
    const POINT pos=GetPosition(),off=GetOffset();
    if(force||pos.x!=x||pos.y!=y)
    {
        POINT parent={x-off.x,y-off.y};MoveWindow(parent);
    }
}

void CClanOrganizeDlg::ApplyRml()
{
    using namespace LunaRmlCreateClan;
    if(m_rml.active)return;
    auto* name=ClanEdit(*this,IID_EDIT_TITLE);auto* slogan=ClanEdit(*this,IID_EDIT_SLOGAN);
    if(!name||!slogan)return;
    const POINT pos=GetPosition();
    m_rml.oldW=GetWidth();m_rml.oldH=GetHeight();m_rml.active=true;m_rml.ResetInput();
    m_rml.ShowSelections(m_iSelectedClanCenter,m_iSelectedClanBack);
    SetWidth(Width);SetHeight(Height);
    ApplyClanEdit(m_rml.edits[0],*name,NameBox,false);
    ApplyClanEdit(m_rml.edits[1],*slogan,SloganBox,true);
    MoveRml(pos.x+(m_rml.oldW-Width)/2,pos.y+(m_rml.oldH-Height)/2,true);
    if(m_rml.firstOpen)
    {
        BlurClanEdit(slogan);
        if(name->IsEnable())name->SetFocus(true);
        m_rml.firstOpen=false;
    }
}

void CClanOrganizeDlg::RestoreRml()
{
    using namespace LunaRmlCreateClan;
    if(!m_rml.active)return;
    const POINT pos=GetPosition();
    auto* name=ClanEdit(*this,IID_EDIT_TITLE);auto* slogan=ClanEdit(*this,IID_EDIT_SLOGAN);
    m_rml.active=false;m_rml.ResetInput();
    RestoreClanEdit(m_rml.edits[0],name);RestoreClanEdit(m_rml.edits[1],slogan);
    SetWidth(m_rml.oldW);SetHeight(m_rml.oldH);
    MoveRml(pos.x+(Width-m_rml.oldW)/2,pos.y+(Height-m_rml.oldH)/2,true);
}

bool CClanOrganizeDlg::DrawRml()
{
    using namespace LunaRmlCreateClan;
    View v;
    auto* name=ClanEdit(*this,IID_EDIT_TITLE);auto* slogan=ClanEdit(*this,IID_EDIT_SLOGAN);
    if(!name||!slogan||!LunaRmlCreateClan::Ensure(::getScreenWidth(),::getScreenHeight(),v)){RestoreRml();return false;}
    ApplyRml();if(!m_rml.active)return false;
    auto pos=GetPosition();MoveRml(pos.x,pos.y);pos=GetPosition();
    DrawView(v,m_rml,pos,m_iSelectedClanCenter,m_iSelectedClanBack,
        name->IsFocus(),slogan->IsFocus(),EmptyClanEdit(name),EmptyClanEdit(slogan),
        g_pAVATAR&&g_pAVATAR->Get_LEVEL()>=RequiredLevel,
        g_pAVATAR&&g_pAVATAR->Get_MONEY()>=RequiredZulie);
    const int sw=::getScreenWidth(),sh=::getScreenHeight();
    if(v.context->GetDimensions()!=Rml::Vector2i(sw,sh))v.context->SetDimensions(Rml::Vector2i(sw,sh));
    if(!::flushSprite()||!LunaRmlDx9::RenderContext(v.context,sw,sh)){RestoreRml();return false;}

    // Preserve native edit controls, text/IME and all original mark textures.
    name->Draw();slogan->Draw();
    for(int layer=0;layer<2;++layer)
    {
        const int module=layer==Symbol?IMAGE_RES_CLANCENTER:IMAGE_RES_CLANBACK;
        for(int cell=0;cell<PerPage;++cell)
        {
            const int id=IdAt(m_rml.count[layer],m_rml.page[layer],cell);
            if(id)DrawClanMark(module,id,pos,TileBox(layer,cell),3);
        }
    }
    // The existing emblem is a background, then a transparent center mark.
    DrawClanMark(IMAGE_RES_CLANBACK,m_iSelectedClanBack,pos,PreviewBox,2);
    DrawClanMark(IMAGE_RES_CLANCENTER,m_iSelectedClanCenter,pos,PreviewBox,2);
    return true;
}

unsigned CClanOrganizeDlg::ProcessRml(UINT msg,WPARAM wp,LPARAM lp)
{
    using namespace LunaRmlCreateClan;
    auto* name=ClanEdit(*this,IID_EDIT_TITLE);auto* slogan=ClanEdit(*this,IID_EDIT_SLOGAN);
    if(ClanKeyMessage(msg))
    {
        auto* focus=name&&name->IsFocus()?name:slogan&&slogan->IsFocus()?slogan:nullptr;
        if(!focus||!focus->IsEnable())return 0;
        if(msg==WM_KEYDOWN&&wp==VK_TAB)
        {
            auto* next=focus==name?slogan:name;
            if(next&&next->IsEnable())next->SetFocus(true);
        }
        else if(msg==WM_KEYDOWN&&(wp==VK_ESCAPE||wp==VK_RETURN))focus->SetFocus(false);
        else focus->Process(msg,wp,lp);
        return msg;
    }
    if(!ClanMouseMessage(msg))return 0;
    POINT mouse={static_cast<short>(LOWORD(lp)),static_cast<short>(HIWORD(lp))};
    if(msg==WM_MOUSEWHEEL&&(!g_pCApp||!ScreenToClient(g_pCApp->GetHWND(),&mouse)))return 0;
    const POINT pos=GetPosition();
    const int x=mouse.x-pos.x,y=mouse.y-pos.y;
    const bool inside=IsInside(mouse.x,mouse.y);
    const int hit=inside?Hit(m_rml,x,y):None;
    if(msg==WM_MOUSEMOVE&&m_rml.pressed==Drag)
    {
        if(wp&MK_LBUTTON)MoveRml(mouse.x-m_rml.dx,mouse.y-m_rml.dy);
        else m_rml.pressed=None;
        return msg;
    }
    if(msg==WM_MOUSEWHEEL)
    {
        if(!inside)return 0;
        const int layer=GridLayer(x,y);
        if(layer>=0)m_rml.Wheel(layer,static_cast<short>(HIWORD(wp)));
        return msg;
    }
    if(msg==WM_LBUTTONDOWN)
    {
        m_rml.pressed=inside&&Enabled(m_rml,hit)?hit:None;
        if(hit!=Name)BlurClanEdit(name);
        if(hit!=Slogan)BlurClanEdit(slogan);
        if(!inside)return 0;
        if(hit==Name&&name&&name->IsEnable()){name->SetFocus(true);name->Process(msg,wp,lp);}
        else if(hit==Slogan&&slogan&&slogan->IsEnable()){slogan->SetFocus(true);slogan->Process(msg,wp,lp);}
        else if(hit==Drag){m_rml.dx=x;m_rml.dy=y;}
        return msg;
    }
    if(msg==WM_LBUTTONUP)
    {
        const int down=m_rml.pressed;m_rml.pressed=None;
        if(inside&&down==hit&&Enabled(m_rml,hit))
        {
            switch(hit)
            {
            case Close:case Cancel:Hide();break;
            case Confirm:OrganizeClan();break;
            case Randomize:
                m_iSelectedClanCenter=rand()%m_rml.count[Symbol]+1;
                m_iSelectedClanBack=rand()%m_rml.count[Background]+1;
                m_rml.ShowSelections(m_iSelectedClanCenter,m_iSelectedClanBack);
                break;
            case SymbolPrev:m_rml.Step(Symbol,-1);break;
            case SymbolNext:m_rml.Step(Symbol,1);break;
            case BackPrev:m_rml.Step(Background,-1);break;
            case BackNext:m_rml.Step(Background,1);break;
            default:Select(m_rml,hit,m_iSelectedClanCenter,m_iSelectedClanBack);break;
            }
        }
        // Do not steal a mouse-up from a different dialog.
        return inside?msg:0;
    }
    return inside?msg:0;
}

void CClanOrganizeDlg::Update(POINT mouse)
{
    using namespace LunaRmlCreateClan;
    if(!IsVision())return;
    if(m_rml.active&&!CanUse())RestoreRml();
    if(!m_rml.active){CTDialog::Update(mouse);return;}
    const bool active=g_pCApp&&g_pCApp->IsActive();
    const bool held=(GetAsyncKeyState(VK_LBUTTON)&0x8000)!=0;
    if(!active||!held)m_rml.pressed=None;
    if(active&&m_rml.pressed==Drag)MoveRml(mouse.x-m_rml.dx,mouse.y-m_rml.dy);
    auto pos=GetPosition();MoveRml(pos.x,pos.y);pos=GetPosition();
    const auto* top=CTDialog::GetProcessMouseOverDialog();
    m_rml.over=active&&IsInside(mouse.x,mouse.y)&&(!top||top==this);
    m_rml.hover=m_rml.over?Hit(m_rml,mouse.x-pos.x,mouse.y-pos.y):None;
    if(m_rml.over)
    {
        CTDialog::SetProcessMouseOverDialog(this);CWinCtrl::SetProcessMouseOver(true);
    }
    if(!active||(held&&!m_rml.over&&m_rml.pressed==None))
    {
        BlurClanEdit(ClanEdit(*this,IID_EDIT_TITLE));BlurClanEdit(ClanEdit(*this,IID_EDIT_SLOGAN));
    }
    // Keep the native dialog's queued commands active even when XML drawing
    // and hit-testing are replaced by the RmlUi layout.
    if(CTCommand* command=GetTCommand())
    {
        if(command->Exec(this))delete command;
        else if(command->IsWaitExecSucceed())Push_Front_Cmd(command);
        else Push_Back_Cmd(command);
    }
}
