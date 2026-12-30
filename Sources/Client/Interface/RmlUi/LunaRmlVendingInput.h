#pragma once
#include "LunaRmlVending.h"
#include "../../CApplication.h"
#include "TDialog.h"
#include "TEditBox.h"
#include "TCommand.h"

namespace LunaRmlVending
{
    inline void Move(CTDialog& d,int x,int y)
    {
        x=Clamp(x,0,int(::getScreenWidth())-d.GetWidth());y=Clamp(y,0,int(::getScreenHeight())-d.GetHeight());
        const POINT pos=d.GetPosition(),off=d.GetOffset();
        if(pos.x==x&&pos.y==y)return;
        POINT parent={x-off.x,y-off.y};d.MoveWindow(parent);
    }
    inline void Reposition(CTDialog& d)
    {const POINT pos=d.GetPosition(),off=d.GetOffset();POINT parent={pos.x-off.x,pos.y-off.y};d.MoveWindow(parent);Move(d,pos.x,pos.y);}
    inline void Apply(CTDialog& d,Chrome& c,Kind k)
    {if(c.active)return;c.oldW=d.GetWidth();c.oldH=d.GetHeight();c.active=true;c.ResetInput();d.SetWidth(Width(k));d.SetHeight(Height(k));Reposition(d);}
    inline void Restore(CTDialog& d,Chrome& c)
    {if(!c.active)return;c.active=false;c.ResetInput();d.SetWidth(c.oldW);d.SetHeight(c.oldH);Reposition(d);}
    inline bool CanUse(Kind k){View v;return Fits(k,::getScreenWidth(),::getScreenHeight())&&Current(k,v);}
    inline bool MouseMessage(UINT msg)
    {
        switch(msg){case WM_MOUSEMOVE:case WM_LBUTTONDOWN:case WM_LBUTTONUP:case WM_LBUTTONDBLCLK:
        case WM_RBUTTONDOWN:case WM_RBUTTONUP:case WM_RBUTTONDBLCLK:
        case WM_MBUTTONDOWN:case WM_MBUTTONUP:case WM_MBUTTONDBLCLK:case WM_MOUSEWHEEL:return true;
        default:return false;}
    }
    inline bool MousePoint(UINT msg,LPARAM lp,POINT& mouse)
    {mouse={static_cast<short>(LOWORD(lp)),static_cast<short>(HIWORD(lp))};return msg!=WM_MOUSEWHEEL||(g_pCApp&&ScreenToClient(g_pCApp->GetHWND(),&mouse));}
    inline bool KeyMessage(UINT msg){return msg==WM_KEYDOWN||msg==WM_CHAR||msg==WM_KEYUP||msg==WM_SYSKEYDOWN;}
    inline void BeginClick(CTDialog& d,Chrome& c,int hit,POINT mouse)
    {c.pressed=hit;if(hit==Drag){auto p=d.GetPosition();c.dx=mouse.x-p.x;c.dy=mouse.y-p.y;}}
    inline bool DragMessage(CTDialog& d,Chrome& c,UINT msg,WPARAM wp,POINT mouse)
    {if(msg!=WM_MOUSEMOVE||c.pressed!=Drag)return false;if(wp&MK_LBUTTON)Move(d,mouse.x-c.dx,mouse.y-c.dy);else c.pressed=None;return true;}
    inline bool Active(){return g_pCApp&&g_pCApp->IsActive();}
    inline bool Held(){return (GetAsyncKeyState(VK_LBUTTON)&0x8000)!=0;}
    inline void UpdatePointer(CTDialog& d,Chrome& c,POINT mouse)
    {
        const bool active=Active();
        if(!active||!Held())c.pressed=None;
        if(active&&c.pressed==Drag)Move(d,mouse.x-c.dx,mouse.y-c.dy);
        const auto* top=CTDialog::GetProcessMouseOverDialog();
        c.mx=mouse.x;c.my=mouse.y;c.over=active&&d.IsInside(mouse.x,mouse.y)&&(!top||top==&d);c.hover=None;
        if(c.over){CTDialog::SetProcessMouseOverDialog(&d);CWinCtrl::SetProcessMouseOver(true);}
    }
    inline void Commands(CTDialog& d)
    {
        if(CTCommand* command=d.GetTCommand())
        {if(command->Exec(&d))delete command;else if(command->IsWaitExecSucceed())d.Push_Front_Cmd(command);else d.Push_Back_Cmd(command);}
    }
    inline bool Render(const View& v)
    {
        const int sw=::getScreenWidth(),sh=::getScreenHeight();
        if(v.context->GetDimensions()!=Rml::Vector2i(sw,sh))v.context->SetDimensions(Rml::Vector2i(sw,sh));
        return ::flushSprite()&&LunaRmlDx9::RenderContext(v.context,sw,sh);
    }
    inline CTEditBox* Editor(CTDialog& d,unsigned id)
    {auto* ctrl=d.Find(id);return ctrl&&ctrl->GetControlType()==CTRL_EDITBOX?static_cast<CTEditBox*>(ctrl):nullptr;}
    // TEditBox exposes a color setter but no getter. Obtain a standard
    // pointer-to-member through a derived type, without casting or replacing
    // the existing control, so the exact original color can be restored.
    struct EditColorAccess:CTEditBox
    {static DWORD CTEditBox::* Color(){return &EditColorAccess::m_dwTextColor;}};
    inline void ApplyEdit(EditGeometry& g,CTEditBox& e,Box b)
    {
        if(!g.saved){const auto off=e.GetOffset();g.x=off.x;g.y=off.y;g.width=e.GetWidth();g.height=e.GetHeight();g.textColor=e.*EditColorAccess::Color();g.saved=true;}
        e.SetOffset(b.x+7,b.y+5);e.SetWidth(b.w-14);e.SetHeight(20);e.SetTextColor(0);
    }
    inline void RestoreEdit(EditGeometry& g,CTEditBox* e)
    {
        if(g.saved&&e){e->SetOffset(g.x,g.y);e->SetWidth(g.width);e->SetHeight(g.height);e->*EditColorAccess::Color()=static_cast<DWORD>(g.textColor);}
        g.saved=false;
    }
    inline void Blur(CTEditBox* e){if(e&&e->IsFocus())e->SetFocus(false);}
    inline void EditDown(CTEditBox* e,UINT msg,WPARAM wp,LPARAM lp)
    {if(e&&e->IsEnable()){e->SetFocus(true);e->Process(msg,wp,lp);}}
    inline bool EditKey(CTEditBox* e,UINT msg,WPARAM wp,LPARAM lp)
    {
        if(!e||!e->IsEnable()||!e->IsFocus()||!KeyMessage(msg))return false;
        if(msg==WM_KEYDOWN&&(wp==VK_ESCAPE||wp==VK_RETURN))e->SetFocus(false);
        else e->Process(msg,wp,lp);
        return true;
    }
}
