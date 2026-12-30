#pragma once
#include "LunaRmlSocial.h"
#include "../../CApplication.h"
#include "TDialog.h"
#include "TCommand.h"

namespace LunaRmlSocial
{
    inline void Move(CTDialog& d,int x,int y)
    {
        x=Clamp(x,0,int(::getScreenWidth())-d.GetWidth());y=Clamp(y,0,int(::getScreenHeight())-d.GetHeight());
        const POINT pos=d.GetPosition(),off=d.GetOffset();
        if(pos.x==x&&pos.y==y)return;
        POINT parent={x-off.x,y-off.y};d.MoveWindow(parent);
    }
    inline void Reposition(CTDialog& d){const POINT pos=d.GetPosition(),off=d.GetOffset();POINT parent={pos.x-off.x,pos.y-off.y};d.MoveWindow(parent);Move(d,pos.x,pos.y);}
    inline void Apply(CTDialog& d,Chrome& c,int w,int h)
    {
        if(!c.active){c.oldW=d.GetWidth();c.oldH=d.GetHeight();c.active=true;c.ResetInput();}
        else if(d.GetWidth()==w&&d.GetHeight()==h)return;
        else c.ResetInput();
        d.SetWidth(w);d.SetHeight(h);Reposition(d);
    }
    inline void Restore(CTDialog& d,Chrome& c)
    {
        if(!c.active)return;
        c.active=false;c.ResetInput();d.SetWidth(c.oldW);d.SetHeight(c.oldH);Reposition(d);
    }
    inline bool CanUse(Kind kind){return LunaRmlDx9::IsReady()&&Fits(kind,::getScreenWidth(),::getScreenHeight());}
    inline bool MouseMessage(UINT msg)
    {
        switch(msg){
        case WM_MOUSEMOVE:case WM_LBUTTONDOWN:case WM_LBUTTONUP:case WM_LBUTTONDBLCLK:
        case WM_RBUTTONDOWN:case WM_RBUTTONUP:case WM_RBUTTONDBLCLK:
        case WM_MBUTTONDOWN:case WM_MBUTTONUP:case WM_MBUTTONDBLCLK:case WM_MOUSEWHEEL:return true;
        default:return false;
        }
    }
    inline bool MousePoint(UINT msg,LPARAM lp,POINT& mouse)
    {
        mouse={static_cast<short>(LOWORD(lp)),static_cast<short>(HIWORD(lp))};
        return msg!=WM_MOUSEWHEEL||(g_pCApp&&ScreenToClient(g_pCApp->GetHWND(),&mouse));
    }
    inline void BeginClick(CTDialog& d,Chrome& c,int action,POINT mouse)
    {c.pressed=action;if(action==Drag){auto p=d.GetPosition();c.dx=mouse.x-p.x;c.dy=mouse.y-p.y;}}
    inline bool DragMessage(CTDialog& d,Chrome& c,UINT msg,WPARAM wp,POINT mouse)
    {
        if(msg!=WM_MOUSEMOVE||c.pressed!=Drag)return false;
        if(wp&MK_LBUTTON)Move(d,mouse.x-c.dx,mouse.y-c.dy);else c.pressed=None;
        return true;
    }
    inline void UpdatePointer(CTDialog& d,Chrome& c,POINT mouse)
    {
        const bool active=g_pCApp&&g_pCApp->IsActive();
        if(!active||!(GetAsyncKeyState(VK_LBUTTON)&0x8000))c.pressed=None;
        if(active&&c.pressed==Drag)Move(d,mouse.x-c.dx,mouse.y-c.dy);
        const auto* top=CTDialog::GetProcessMouseOverDialog();
        c.mx=mouse.x;c.my=mouse.y;c.over=active&&d.IsInside(mouse.x,mouse.y)&&(!top||top==&d);
        c.hover=None;
        if(c.over){CTDialog::SetProcessMouseOverDialog(&d);CWinCtrl::SetProcessMouseOver(true);}
    }
    inline void Commands(CTDialog& d)
    {
        if(CTCommand* command=d.GetTCommand()){
            if(command->Exec(&d))delete command;
            else if(command->IsWaitExecSucceed())d.Push_Front_Cmd(command);
            else d.Push_Back_Cmd(command);
        }
    }
    inline bool Render(const View& v){return ::flushSprite()&&LunaRmlDx9::RenderContext(v.context,::getScreenWidth(),::getScreenHeight());}
}
