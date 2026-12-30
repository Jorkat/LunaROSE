#include "stdafx.h"
#include "CSystemDLG.h"
#include "../../Network/CNetwork.h"
#include "../../System/CGame.h"
#include "../../GameData/CParty.h"
#include "../Command/CTCmdHotExec.h"
#include "../it_mgr.h"
#include "../RmlUi/LunaRmlSystemMenu.h"
#include "../RmlUi/LunaSystemExitMode.h"
using namespace LunaRmlSystemMenu;

CSystemDLG::CSystemDLG() {}
CSystemDLG::~CSystemDLG() {}

void CSystemDLG::RequestExit(int mode)
{
    Hide();
    if(!g_pAVATAR||!g_pNet||g_itMGR.GetState()==IT_MGR::STATE_WAITDISCONNECT) return;
    if(g_GameDATA.GetGameTime()-g_pAVATAR->GetLastBattleTime()<=10*1000)
    {
        g_itMGR.AppendChatMsg(STR_CANT_EXITGAME,IT_MGR::CHAT_TYPE_SYSTEM);
        return;
    }
    g_itMGR.SetWaitDisconnectType(mode);
    if(mode==LunaSystemExitMode::CharacterSelect) g_pNet->Send_cli_CHAR_CHANGE();
    else g_pNet->Send_cli_LOGOUT_REQ();
}

void CSystemDLG::Execute(Action action)
{
    switch(action)
    {
    case Close:case ReturnToGame:Hide();break;
    case Options:
        Hide();
        g_itMGR.OpenDialog(DLG_TYPE_OPTION,false);
        break;
    case CharacterSelect:RequestExit(LunaSystemExitMode::CharacterSelect);break;
    case LogOut:RequestExit(LunaSystemExitMode::LogOut);break;
    case ExitGame:RequestExit(LunaSystemExitMode::ExitGame);break;
    default:break;
    }
}

bool CSystemDLG::On_LButtonUP(unsigned id)
{
    switch(id)
    {
    case IID_BTN_EXIT:Execute(ExitGame);break;
    case IID_BTN_GOTO_SELECTAVT:Execute(CharacterSelect);break;
    case IID_BTN_CONTINUE:case IID_BTN_CLOSE:Execute(ReturnToGame);break;
    default:break;
    }
    return true;
}

void CSystemDLG::RmlMove(int x,int y)
{
    const POINT offset=GetOffset();
    POINT parent={Clamp(x,::getScreenWidth()-Width)-offset.x,
        Clamp(y,::getScreenHeight()-Height)-offset.y};
    CTDialog::MoveWindow(parent);
}

void CSystemDLG::RmlApply()
{
    if(!m_rmlActive)
    {
        m_oldWidth=GetWidth();m_oldHeight=GetHeight();
        SetWidth(Width);SetHeight(Height);
        m_rmlActive=true;
        m_hover=m_pressed=None;
        RmlMove((::getScreenWidth()-Width)/2,(::getScreenHeight()-Height)/2);
    }
    const POINT pos=GetPosition();
    if(pos.x<0||pos.y<0||pos.x+Width>::getScreenWidth()||pos.y+Height>::getScreenHeight())
        RmlMove(pos.x,pos.y);
}

void CSystemDLG::RmlRestore()
{
    if(!m_rmlActive) return;
    const POINT offset=GetOffset(),pos=GetPosition();
    SetWidth(m_oldWidth);SetHeight(m_oldHeight);
    m_rmlActive=false;
    m_hover=m_pressed=None;
    POINT parent={pos.x-offset.x,pos.y-offset.y};
    CTDialog::MoveWindow(parent);
}

void CSystemDLG::Show()
{
    CTDialog::Show();
    View v;
    if(LunaRmlSystemMenu::Ensure(::getScreenWidth(),::getScreenHeight(),v)) RmlApply();
}

void CSystemDLG::Hide()
{
    RmlRestore();
    CTDialog::Hide();
}

bool CSystemDLG::RmlDraw()
{
    View v;
    const int w=::getScreenWidth(),h=::getScreenHeight();
    if(!LunaRmlSystemMenu::Ensure(w,h,v)) { RmlRestore();return false; }
    RmlApply();
    const POINT pos=GetPosition();
    Style(v,pos.x,pos.y,m_hover,m_pressed);
    if(!::flushSprite()||!LunaRmlDx9::RenderContext(v.context,w,h))
    {
        RmlRestore();
        return false;
    }
    return true;
}

void CSystemDLG::Draw()
{
    if(!IsVision()) return;
    if(!RmlDraw()) CTDialog::Draw();
}

unsigned CSystemDLG::Process(UINT msg,WPARAM wParam,LPARAM lParam)
{
    if(!IsVision()) return 0;
    if(m_rmlActive)
    {
        if(LunaRmlDx9::IsReady()&&Fits(::getScreenWidth(),::getScreenHeight()))
            return RmlProcess(msg,wParam,lParam);
        RmlRestore();
    }
    if(unsigned id=CTDialog::Process(msg,wParam,lParam))
    {
        if(msg==WM_LBUTTONUP) On_LButtonUP(id);
        return msg;
    }
    return 0;
}

unsigned CSystemDLG::RmlProcess(UINT msg,WPARAM,LPARAM lParam)
{
    switch(msg)
    {
    case WM_MOUSEMOVE:case WM_LBUTTONDOWN:case WM_LBUTTONUP:case WM_LBUTTONDBLCLK:
    case WM_RBUTTONDOWN:case WM_RBUTTONUP:case WM_RBUTTONDBLCLK:
    case WM_MBUTTONDOWN:case WM_MBUTTONUP:case WM_MBUTTONDBLCLK:case WM_MOUSEWHEEL:break;
    default:return 0;
    }
    POINT mouse={static_cast<short>(LOWORD(lParam)),static_cast<short>(HIWORD(lParam))};
    if(msg==WM_MOUSEWHEEL&&(!g_pCApp||!ScreenToClient(g_pCApp->GetHWND(),&mouse))) return 0;
    const bool inside=IsInside(mouse.x,mouse.y);
    const bool dragging=m_pressed==Drag;
    if(!inside&&!dragging)
    {
        m_hover=None;
        if(msg==WM_LBUTTONUP) m_pressed=None;
        return 0;
    }
    const POINT pos=GetPosition();
    const Action hit=inside?Hit(mouse.x-pos.x,mouse.y-pos.y):None;
    m_hover=hit;
    if(msg==WM_LBUTTONDOWN)
    {
        m_pressed=hit;
        if(hit==Drag)
        {
            m_dragOffset.x=mouse.x-pos.x;
            m_dragOffset.y=mouse.y-pos.y;
        }
    }
    else if(msg==WM_MOUSEMOVE&&dragging)
        RmlMove(mouse.x-m_dragOffset.x,mouse.y-m_dragOffset.y);
    else if(msg==WM_LBUTTONUP)
    {
        const Action pressed=m_pressed;
        m_pressed=None;
        if(hit==pressed) Execute(hit);
    }
    return msg;
}

void CSystemDLG::Update(POINT mouse)
{
    if(!IsVision()) return;
    if(!m_rmlActive||!LunaRmlDx9::IsReady()||!Fits(::getScreenWidth(),::getScreenHeight()))
    {
        RmlRestore();
        CTDialog::Update(mouse);
        return;
    }
    RmlApply();
    const bool active=g_pCApp&&g_pCApp->IsActive();
    if(!active||!(GetAsyncKeyState(VK_LBUTTON)&0x8000)) m_pressed=None;
    if(active&&m_pressed==Drag) RmlMove(mouse.x-m_dragOffset.x,mouse.y-m_dragOffset.y);
    const CTDialog* top=CTDialog::GetProcessMouseOverDialog();
    m_hover=None;
    if(active&&IsInside(mouse.x,mouse.y)&&(!top||top==this))
    {
        CTDialog::SetProcessMouseOverDialog(this);
        CWinCtrl::SetProcessMouseOver(true);
        const POINT pos=GetPosition();
        m_hover=Hit(mouse.x-pos.x,mouse.y-pos.y);
    }
    if(CTCommand* command=GetTCommand())
    {
        if(command->Exec(this)) delete command;
        else if(command->IsWaitExecSucceed()) Push_Front_Cmd(command);
        else Push_Back_Cmd(command);
    }
}
