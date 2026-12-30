#pragma once
#include "LunaRmlEventLayout.h"
#include "LunaRmlEventFallback.h"
#include "LunaRmlSkill.h"
#include "../../CApplication.h"
#include "TDialog.h"
#include "TCommand.h"
#include <cmath>

namespace LunaRmlEvent
{
    using LunaRmlSkill::View;
    using LunaRmlSkill::Px;
    using LunaRmlSkill::Text;
    using LunaRmlSkill::Escape;
    using LunaRmlSkill::Show;

    inline const char* Key(Kind kind)
    {return kind==Selection?"lunarose_event_selection":"lunarose_event_conversation";}
    inline bool Bind(const View& v)
    {
        if(!v.document)return false;
        for(const char* id:{"panel","heading","close","divider","viewport","content","up","track","thumb","down"})
            if(!v.Get(id))return false;
        return true;
    }
    inline bool Current(Kind kind,View& v)
    {
        v.context=nullptr;v.document=nullptr;
        if(!LunaRmlDx9::IsReady())return false;
        v.context=Rml::GetContext(Key(kind));
        if(!v.context)return false;
        v.document=v.context->GetDocument(0);
        return LunaRmlEvent::Bind(v);
    }
    inline bool HasFile(const char* name)
    {
        auto* file=Rml::GetFileInterface();if(!file)return false;
        const auto h=file->Open(name);if(!h)return false;file->Close(h);return true;
    }
    inline void Reset(View& v)
    {if(v.document){v.context->UnloadDocument(v.document);v.document=nullptr;v.context->Update();}}
    inline bool Ensure(Kind kind,int sw,int sh,View& v)
    {
        if(!Fits(sw,sh)||!LunaRmlDx9::IsReady())return false;
        if(Current(kind,v))return true;
        if(!v.context)v.context=Rml::CreateContext(Key(kind),Rml::Vector2i(sw,sh));
        if(!v.context)return false;
        static bool failed[2]={};static DWORD failedAt[2]={};
        if(failed[kind]&&GetTickCount()-failedAt[kind]<1500)return false;
        Reset(v);
        const char* path="3DDATA/UI/RML/event_dialog.rml";
        const bool theme=HasFile("3DDATA/UI/RCSS/theme.rcss");
        if(theme&&HasFile(path)&&HasFile("3DDATA/UI/RCSS/event_dialog.rcss"))
        {
            v.document=v.context->LoadDocument(path);
            if(LunaRmlEvent::Bind(v)){v.document->Show();failed[kind]=false;return true;}
        }
        Reset(v);
        std::string markup=FallbackDocument();
        if(!theme)
        {
            const std::string link="<link type=\"text/rcss\" href=\"../RCSS/theme.rcss\" />";
            const size_t i=markup.find(link);if(i!=std::string::npos)markup.erase(i,link.size());
        }
        v.document=v.context->LoadDocumentFromMemory(markup,path);
        if(LunaRmlEvent::Bind(v)){v.document->Show();failed[kind]=false;return true;}
        Reset(v);failed[kind]=true;failedAt[kind]=GetTickCount();return false;
    }
    inline bool CanUse(Kind kind)
    {View v;return Fits(::getScreenWidth(),::getScreenHeight())&&Current(kind,v);}
    inline std::string RowId(size_t i){return "choice_"+std::to_string(i);}
    inline std::string Formatted(const std::string& str){return FormatEscaped(Escape(str.c_str()));}
    inline std::string Content(const State& s,bool scrollTitle)
    {
        std::string html;
        if(scrollTitle)html+="<div class=\"event-full-title\">"+Formatted(s.title)+"</div>";
        if(!s.script.empty())html+="<div class=\"event-script\">"+Formatted(s.script)+"</div>";
        for(size_t i=0;i<s.choices.size();++i)
        {
            html+="<div id=\""+RowId(i)+"\" class=\"event-row";
            if(!s.choices[i].callback)html+=" is-disabled";
            html+="\"><span class=\"event-number\">"+std::to_string(i+1)+".</span> "+Formatted(s.choices[i].text)+"</div>";
        }
        return html;
    }
    inline void Place(Rml::Element* e,Box b,int border=0)
    {
        Px(e,"left",b.x-1);Px(e,"top",b.y-1);
        Px(e,"width",b.w-2*border);Px(e,"height",b.h-2*border);
    }
    inline void Button(Rml::Element* e,Box b,int action,const State& s)
    {
        Place(e,b,1);Px(e,"line-height",b.h-2);
        e->SetClass("is-hover",s.hover==action);
        e->SetClass("is-pressed",s.pressed==action&&s.hover==action);
    }
    inline int Measure(const View& v,State& s,Kind kind,int sw,int sh)
    {
        if(v.context->GetDimensions()!=Rml::Vector2i(sw,sh))v.context->SetDimensions(Rml::Vector2i(sw,sh));
        s.w=Width(sw);
        Px(v.Get("panel"),"width",s.w-2);
        auto* title=v.Get("heading");
        Px(title,"width",s.w-62);
        const char* generic=kind==Selection?"Destinations":"Event";
        Text(title,s.title.empty()?generic:Formatted(s.title));
        v.context->Update();
        int titleHeight=static_cast<int>(std::ceil(title->GetOffsetHeight()));
        // Longer-than-header titles go into the scrolling body, in full.
        const bool scrollTitle=!s.title.empty()&&titleHeight+24>HeaderLimit(sh);
        if(scrollTitle)
        {
            Text(title,generic);
            v.context->Update();
            titleHeight=static_cast<int>(std::ceil(title->GetOffsetHeight()));
        }
        s.header=Clamp(Header(titleHeight),MinHeader,HeaderLimit(sh));
        Place(v.Get("divider"),{12,s.header-7,s.w-24,1});
        Place(v.Get("viewport"),ViewBox(s.w,s.header,MinView));
        Text(v.Get("content"),Content(s,scrollTitle));
        v.context->Update();
        return ViewHeight(static_cast<int>(std::ceil(v.Get("content")->GetOffsetHeight())),s.header,sh);
    }
    inline void Position(const View& v,const State& s,POINT pos)
    {
        Px(v.Get("panel"),"left",pos.x);Px(v.Get("panel"),"top",pos.y);
        Px(v.Get("panel"),"width",s.w-2);Px(v.Get("panel"),"height",s.header+s.visible+Bottom-2);
        Place(v.Get("viewport"),ViewBox(s.w,s.header,s.visible));
    }
    inline int MaxScroll(const View& v)
    {
        const float delta=v.Get("viewport")->GetScrollHeight()-v.Get("viewport")->GetClientHeight();
        return delta>0?static_cast<int>(std::ceil(delta)):0;
    }
    inline void Style(const View& v,const State& s)
    {
        Button(v.Get("close"),CloseBox(s.w),Close,s);
        v.Get("viewport")->SetScrollTop(static_cast<float>(s.scroll));
        for(const char* id:{"up","down","track","thumb"})LunaRmlEvent::Show(v.Get(id),s.maxScroll>0);
        if(s.maxScroll>0)
        {
            Button(v.Get("up"),UpBox(s.w,s.header),Up,s);
            Button(v.Get("down"),DownBox(s.w,s.header,s.visible),Down,s);
            Place(v.Get("track"),TrackBox(s.w,s.header,s.visible),1);
            auto* thumb=v.Get("thumb");
            Place(thumb,ThumbBox(s.w,s.header,s.visible,s.scroll,s.maxScroll),1);
            thumb->SetClass("is-hover",s.hover==Thumb);
            thumb->SetClass("is-pressed",s.pressed==Thumb);
        }
        for(size_t i=0;i<s.choices.size();++i)if(auto* row=v.Get(RowId(i)))
        {
            const int action=ChoiceFirst+static_cast<int>(i);
            row->SetClass("is-hover",s.choices[i].callback&&s.hover==action);
            row->SetClass("is-pressed",s.choices[i].callback&&s.pressed==action&&s.hover==action);
        }
    }
    inline void Move(CTDialog& d,State& s,Kind kind,int x,int y)
    {
        x=Clamp(x,0,::getScreenWidth()-d.GetWidth());y=Clamp(y,0,::getScreenHeight()-d.GetHeight());
        const POINT off=d.GetOffset();POINT parent={x-off.x,y-off.y};d.MoveWindow(parent);
        s.lastX=x;s.lastY=y;
        View v;
        if(Current(kind,v)){Position(v,s,d.GetPosition());v.context->Update();}
    }
    inline void Restore(CTDialog& d,State& s)
    {
        if(!s.active)return;
        const POINT pos=d.GetPosition(),off=d.GetOffset();
        s.lastX=pos.x;s.lastY=pos.y;
        d.SetWidth(s.oldW);d.SetHeight(s.oldH);
        POINT parent={Clamp(s.oldX,0,::getScreenWidth()-s.oldW)-off.x,
                      Clamp(s.oldY,0,::getScreenHeight()-s.oldH)-off.y};
        d.MoveWindow(parent);
        s.active=false;s.Changed();
    }
    inline bool Draw(CTDialog& d,State& s,Kind kind)
    {
        View v;const int sw=::getScreenWidth(),sh=::getScreenHeight();
        if(!Ensure(kind,sw,sh,v)){Restore(d,s);return false;}
        const bool wasActive=s.active;
        if(!wasActive)
        {
            const POINT pos=d.GetPosition();s.oldX=pos.x;s.oldY=pos.y;
            s.oldW=d.GetWidth();s.oldH=d.GetHeight();
            s.active=true;s.Changed();
        }
        if(s.dirty||s.sw!=sw||s.sh!=sh||!v.Get("content")->GetAttribute("data-lr-text"))
        {
            s.visible=Measure(v,s,kind,sw,sh);
            d.SetWidth(s.w);d.SetHeight(s.header+s.visible+Bottom);
            const POINT pos=d.GetPosition();
            if(!s.placed)
            {
                s.placed=true;
                Move(d,s,kind,(sw-d.GetWidth())/2,(sh-d.GetHeight())/2);
            }
            else if(!wasActive)Move(d,s,kind,s.lastX,s.lastY);
            else Move(d,s,kind,pos.x,pos.y);
            Position(v,s,d.GetPosition());v.context->Update();
            s.maxScroll=MaxScroll(v);
            s.scroll=s.resetScroll?0:Clamp(s.scroll,0,s.maxScroll);
            s.resetScroll=false;s.dirty=false;s.sw=sw;s.sh=sh;
            s.pressed=s.hover=None;
        }
        Position(v,s,d.GetPosition());Style(v,s);
        if(!::flushSprite()||!LunaRmlDx9::RenderContext(v.context,sw,sh))
        {Restore(d,s);return false;}
        return true;
    }
    inline void Scroll(State& s,Kind kind,int next)
    {
        s.scroll=Clamp(next,0,s.maxScroll);
        View v;if(Current(kind,v)){v.Get("viewport")->SetScrollTop(static_cast<float>(s.scroll));v.context->Update();}
    }
    inline int Action(const View& v,const State& s,POINT pos,POINT mouse)
    {
        const int x=mouse.x-pos.x,y=mouse.y-pos.y;
        if(Inside(CloseBox(s.w),x,y))return Close;
        if(Inside({0,0,s.w,s.header},x,y))return Drag;
        if(s.maxScroll>0)
        {
            if(Inside(UpBox(s.w,s.header),x,y))return Up;
            if(Inside(DownBox(s.w,s.header,s.visible),x,y))return Down;
            if(Inside(ThumbBox(s.w,s.header,s.visible,s.scroll,s.maxScroll),x,y))return Thumb;
            if(Inside(TrackBox(s.w,s.header,s.visible),x,y))return Track;
        }
        if(Inside(ViewBox(s.w,s.header,s.visible),x,y))
        {
            // Use each actual Rml row's wrapped bounds, clipped by the viewport.
            for(size_t i=0;i<s.choices.size();++i)if(s.choices[i].callback)
                if(auto* row=v.Get(RowId(i)))
                {
                    const auto p=row->GetAbsoluteOffset(Rml::BoxArea::Border);
                    if(mouse.x>=p.x&&mouse.x<p.x+row->GetOffsetWidth()&&mouse.y>=p.y&&mouse.y<p.y+row->GetOffsetHeight())
                        return ChoiceFirst+static_cast<int>(i);
                }
        }
        return None;
    }
    inline int HitTest(CTDialog& d,const State& s,Kind kind,POINT mouse)
    {
        View v;
        if(s.dirty||s.sw!=::getScreenWidth()||s.sh!=::getScreenHeight()||
           !d.IsInside(mouse.x,mouse.y)||!Current(kind,v))return None;
        return Action(v,s,d.GetPosition(),mouse);
    }
    inline unsigned Process(CTDialog& d,State& s,Kind kind,UINT msg,WPARAM wp,LPARAM lp)
    {
        switch(msg)
        {
        case WM_MOUSEMOVE:case WM_LBUTTONDOWN:case WM_LBUTTONUP:case WM_LBUTTONDBLCLK:
        case WM_RBUTTONDOWN:case WM_RBUTTONUP:case WM_RBUTTONDBLCLK:
        case WM_MBUTTONDOWN:case WM_MBUTTONUP:case WM_MBUTTONDBLCLK:case WM_MOUSEWHEEL:break;
        default:return 0;
        }
        POINT mouse={static_cast<short>(LOWORD(lp)),static_cast<short>(HIWORD(lp))};
        if(msg==WM_MOUSEWHEEL&&(!g_pCApp||!ScreenToClient(g_pCApp->GetHWND(),&mouse)))return 0;
        const bool inside=d.IsInside(mouse.x,mouse.y),drag=s.pressed==Drag||s.pressed==Thumb;
        if(!inside&&!drag){if(msg==WM_LBUTTONUP)s.pressed=None;s.hover=None;return 0;}
        const POINT pos=d.GetPosition();const int y=mouse.y-pos.y;
        const int hit=inside?HitTest(d,s,kind,mouse):None;s.hover=hit;
        if(msg==WM_MOUSEWHEEL)
        {
            s.wheel+=static_cast<short>(HIWORD(wp));const int steps=s.wheel/WHEEL_DELTA;s.wheel%=WHEEL_DELTA;
            if(steps){s.pressed=None;Scroll(s,kind,s.scroll-steps*63);}
        }
        else if(msg==WM_LBUTTONDOWN)
        {
            s.pressed=hit;
            if(hit==Drag){s.dx=mouse.x-pos.x;s.dy=y;}
            else if(hit==Thumb)s.grab=y-ThumbBox(s.w,s.header,s.visible,s.scroll,s.maxScroll).y;
            else if(hit==Track)
            {
                Scroll(s,kind,s.scroll+(y<ThumbBox(s.w,s.header,s.visible,s.scroll,s.maxScroll).y?-s.visible:s.visible));
                s.pressed=None;
            }
        }
        else if(msg==WM_MOUSEMOVE&&drag)
        {
            if(!(wp&MK_LBUTTON))s.pressed=None;
            else if(s.pressed==Drag)Move(d,s,kind,mouse.x-s.dx,mouse.y-s.dy);
            else Scroll(s,kind,DragValue(s.w,s.header,s.visible,s.scroll,s.maxScroll,y,s.grab));
        }
        else if(msg==WM_LBUTTONUP)
        {
            const int down=s.pressed;s.pressed=None;
            if(down==hit)
            {
                if(hit==Close){d.Hide();return msg;}
                if(hit==Up)Scroll(s,kind,s.scroll-42);
                else if(hit==Down)Scroll(s,kind,s.scroll+42);
                else if(hit>=ChoiceFirst){s.Activate(down,hit);return msg;}
            }
        }
        return msg;
    }
    inline void Update(CTDialog& d,State& s,Kind kind,POINT mouse)
    {
        const bool active=g_pCApp&&g_pCApp->IsActive();
        if(!active||!(GetAsyncKeyState(VK_LBUTTON)&0x8000))s.pressed=None;
        if(active&&s.pressed==Drag)Move(d,s,kind,mouse.x-s.dx,mouse.y-s.dy);
        else if(active&&s.pressed==Thumb)
            Scroll(s,kind,DragValue(s.w,s.header,s.visible,s.scroll,s.maxScroll,mouse.y-d.GetPosition().y,s.grab));
        s.hover=None;
        const auto* top=CTDialog::GetProcessMouseOverDialog();
        if(active&&d.IsInside(mouse.x,mouse.y)&&(!top||top==&d))
        {
            CTDialog::SetProcessMouseOverDialog(&d);CWinCtrl::SetProcessMouseOver(true);
            s.hover=HitTest(d,s,kind,mouse);
        }
        if(CTCommand* cmd=d.GetTCommand())
        {
            if(cmd->Exec(&d))delete cmd;
            else if(cmd->IsWaitExecSucceed())d.Push_Front_Cmd(cmd);
            else d.Push_Back_Cmd(cmd);
        }
    }
}
