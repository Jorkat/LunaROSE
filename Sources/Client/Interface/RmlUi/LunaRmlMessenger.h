#pragma once
#include "LunaRmlMessengerState.h"
#include "LunaRmlSkill.h"
#include "LunaRmlMessengerFallback.h"
#include "TEditBox.h"
#include "../it_mgr.h"
#include "TCommand.h"
#include "../../CApplication.h"
#include <cmath>

namespace LunaRmlMessenger
{
    using LunaRmlSkill::View;
    using LunaRmlSkill::Px;
    using LunaRmlSkill::Text;
    using LunaRmlSkill::Escape;
    using LunaRmlSkill::Id;
    using LunaRmlSkill::Show;

    inline const char* ContextName() { return "lunarose_messenger"; }
    inline std::string& LastError()
    {
        static std::string value;
        return value;
    }
    inline void SetError(const std::string& reason)
    {
        if(LastError()==reason) return;
        LastError()=reason;
        if(!reason.empty())
            OutputDebugStringA(("[LunaROSE Messenger] "+reason+"\n").c_str());
    }
    inline bool HasFile(const char* path)
    {
        Rml::FileInterface* file=Rml::GetFileInterface();
        if(!file) return false;
        const Rml::FileHandle handle=file->Open(path);
        if(!handle) return false;
        file->Close(handle);
        return true;
    }
    inline bool Bind(const View& v,std::string& missing)
    {
        if(!v.document) { missing="document could not be loaded";return false; }
        for(const char* id:{"panel","caption","line","close","label","entry","options","subject_label",
            "subject","capacity_label","less","capacity","more","make","room_notice","log","messages",
            "empty","scroll_up","scroll_track","scroll_thumb","scroll_down","edit","submit","cancel"})
            if(!v.Get(id)) { missing=std::string("missing element ")+id;return false; }
        for(int i=0;i<8;++i)
            if(!v.Get(Id("member_",i))) { missing="missing member row";return false; }
        missing.clear();
        return true;
    }
    inline bool Ensure(int w,int h,View& v)
    {
        if(!LunaRmlDx9::IsReady())
        { SetError("RmlUi DX9 is not ready.");return false; }

        v.context=Rml::GetContext(ContextName());
        if(!v.context)
        {
            v.context=Rml::CreateContext(ContextName(),Rml::Vector2i(w,h));
            if(!v.context) { SetError("Could not create messenger context.");return false; }
        }
        v.document=v.context->GetDocument(0);
        std::string missing;
        if(Bind(v,missing)) return true;

        // A context can exist without a document after a failed VFS read.
        // Retry on a bounded interval rather than returning false forever.
        static DWORD failedAt=0;
        static bool failedBefore=false;
        if(failedBefore&&GetTickCount()-failedAt<1500) return false;
        if(v.document)
        {
            v.context->UnloadDocument(v.document);
            v.document=nullptr;
            v.context->Update();
        }

        const char* rml="3DDATA/UI/RML/messenger.rml";
        const bool haveRml=HasFile(rml);
        const bool haveCss=HasFile("3DDATA/UI/RCSS/messenger.rcss");
        const bool haveTheme=HasFile("3DDATA/UI/RCSS/theme.rcss");
        const bool assets=haveRml&&haveCss&&haveTheme;
        std::string externalError;
        if(assets)
        {
            v.document=v.context->LoadDocument(rml);
            if(Bind(v,externalError))
            {
                v.document->Show();
                failedBefore=false;
                SetError("");
                OutputDebugStringA("[LunaROSE Messenger] Loaded editable messenger.rml.\n");
                return true;
            }
        }
        else
        {
            externalError="could not open";
            if(!haveRml) externalError+=" messenger.rml";
            if(!haveCss) externalError+=" messenger.rcss";
            if(!haveTheme) externalError+=" theme.rcss";
        }
        if(v.document)
        {
            v.context->UnloadDocument(v.document);
            v.document=nullptr;
            v.context->Update();
        }
        // Keep the theme URL relative to the normal asset path so shared
        // theme customizations continue to apply if the file is available.
        std::string embedded=FallbackDocument();
        if(!haveTheme)
        {
            const std::string link="<link type=\"text/rcss\" href=\"../RCSS/theme.rcss\" />";
            const size_t at=embedded.find(link);
            if(at!=std::string::npos) embedded.erase(at,link.size());
        }
        v.document=v.context->LoadDocumentFromMemory(embedded,rml);
        if(Bind(v,missing))
        {
            v.document->Show();
            failedBefore=false;
            SetError("");
            OutputDebugStringA(("[LunaROSE Messenger] Embedded messenger loaded; external: "+externalError+"\n").c_str());
            return true;
        }
        if(v.document)
        {
            v.context->UnloadDocument(v.document);
            v.document=nullptr;
            v.context->Update();
        }
        failedAt=GetTickCount();
        failedBefore=true;
        SetError("External messenger: "+externalError+"; embedded messenger: "+missing+".");
        return false;
    }
    inline void Place(Rml::Element* e,Box b,int border=0)
    { LunaRmlSkill::Place(e,{b.x,b.y,b.w,b.h},border); }
    inline void Button(Rml::Element* e,Box b,int action,int hover,int pressed,bool selected=false,bool enabled=true)
    { LunaRmlSkill::Button(e,{b.x,b.y,b.w,b.h},action,hover,pressed,selected,enabled); }
    inline bool HasText(CTEditBox* edit)
    {
        const char* text=edit?edit->get_text():nullptr;
        return text&&*text&&std::string(text).find_first_not_of(" \t\r\n")!=std::string::npos;
    }
    inline bool CanSubmit(const Data& d)
    { return d.sendEnabled&&HasText(d.editor)&&(d.mode!=ChatRoom||d.roomActive); }
    inline bool CanCreate(const Data& d)
    { return d.mode==ChatRoom&&!d.entry&&!d.roomActive&&!d.roomWaiting&&HasText(d.subjectEditor); }
    inline void Report(State& s,const std::string& reason)
    {
        if(reason.empty()||reason==s.lastWarning) return;
        s.lastWarning=reason;
        const std::string message="[Messenger UI] "+reason;
        g_itMGR.AppendChatMsg(message.c_str(),IT_MGR::CHAT_TYPE_SYSTEM);
    }
    inline void Move(CTDialog& dlg,const Layout& l,int x,int y)
    {
        const POINT offset=dlg.GetOffset();
        POINT parent={Clamp(x,0,::getScreenWidth()>l.w?::getScreenWidth()-l.w:0)-offset.x,
            Clamp(y,0,::getScreenHeight()>l.h?::getScreenHeight()-l.h:0)-offset.y};
        dlg.CTDialog::MoveWindow(parent);
    }
    inline void Save(SavedEdit& out,CTEditBox* edit)
    {
        out.edit=edit;
        if(edit) { out.w=edit->GetWidth();out.h=edit->GetHeight(); }
    }
    inline void Restore(CTDialog& dlg,State& s,Mode mode)
    {
        if(!s.active) return;
        const POINT pos=dlg.GetPosition(),offset=dlg.GetOffset();
        dlg.SetWidth(s.oldW);dlg.SetHeight(s.oldH);
        for(auto& e:s.edits)
        {
            if(e.edit)
            {
                e.edit->SetWidth(e.w);e.edit->SetHeight(e.h);
                e.edit->SetTextColor(mode==SendMail?1:0);
            }
            e=SavedEdit{};
        }
        POINT parent={pos.x-offset.x,pos.y-offset.y};dlg.CTDialog::MoveWindow(parent);
        s.active=false;s.pressed=s.hover=None;s.lastWarning.clear();
    }
    inline void PositionEdit(CTDialog& dlg,CTEditBox* edit,Box box,bool enabled,bool multiline=false)
    {
        if(!edit) return;
        if(!enabled)
        {
            if(edit->IsFocus()) edit->SetFocus(false);
            return;
        }
        const POINT pos=dlg.GetPosition();
        const int y=multiline?6:(box.h-18)/2;
        edit->SetPosition(pos.x+box.x+6,pos.y+box.y+y);
        edit->SetWidth(box.w-12);edit->SetHeight(multiline?box.h-12:18);
        edit->SetTextColor(0);
    }
    inline void PositionInputs(CTDialog& dlg,const Data& d)
    {
        const Layout l=Geometry(d.mode);
        const bool message=d.mode!=ChatRoom||d.roomActive;
        PositionEdit(dlg,d.editor,l.edit,message,d.mode==SendMail);
        if(d.mode==ChatRoom)
            PositionEdit(dlg,d.subjectEditor,l.subject,!d.entry&&!d.roomActive&&!d.roomWaiting);
    }
    inline bool Prepare(CTDialog& dlg,State& s,const Data& d,View& v)
    {
        const Layout l=Geometry(d.mode);
        const int sw=::getScreenWidth(),sh=::getScreenHeight();
        if(!d.editor||(d.mode==ChatRoom&&!d.subjectEditor)||sw<l.w||sh<l.h)
        {
            Restore(dlg,s,d.mode);
            return false;
        }
        if(!LunaRmlMessenger::Ensure(sw,sh,v))
        { Restore(dlg,s,d.mode);Report(s,LastError());return false; }
        if(!s.active)
        {
            s.oldW=dlg.GetWidth();s.oldH=dlg.GetHeight();
            Save(s.edits[0],d.editor);Save(s.edits[1],d.subjectEditor);
            dlg.SetWidth(l.w);dlg.SetHeight(l.h);
            s.active=true;s.pressed=s.hover=None;s.wheel=0;
        }
        const POINT pos=dlg.GetPosition();
        if(pos.x<0||pos.y<0||pos.x+l.w>sw||pos.y+l.h>sh)
            Move(dlg,l,pos.x,pos.y);
        PositionInputs(dlg,d);
        return true;
    }
    inline CTEditBox* Focused(const Data& d)
    {
        if(d.editor&&(d.mode!=ChatRoom||d.roomActive)&&d.editor->IsFocus()) return d.editor;
        if(d.subjectEditor&&!d.entry&&!d.roomActive&&!d.roomWaiting&&d.subjectEditor->IsFocus()) return d.subjectEditor;
        return nullptr;
    }
    inline void Scroll(State& s,int next)
    { s.scroll=Clamp(next,0,s.maximum);s.follow=s.scroll>=s.maximum; }
    inline int Hit(const Data& d,const State& s,int x,int y)
    {
        const Layout l=Geometry(d.mode);
        if(Inside({l.w-34,7,24,24},x,y)) return Close;
        if(Inside({0,0,l.w-38,37},x,y)) return Drag;
        if(Inside(l.cancel,x,y)) return Cancel;
        if(Inside(l.submit,x,y)&&CanSubmit(d)) return Submit;
        if(Inside(l.edit,x,y)&&(d.mode!=ChatRoom||d.roomActive)) return Edit;
        if(d.mode==ChatRoom)
        {
            if(Inside(l.entry,x,y)) return Entry;
            if(Inside(l.options,x,y)) return Options;
            if(!d.entry&&!d.roomActive&&!d.roomWaiting)
            {
                if(Inside(l.subject,x,y)) return Edit;
                if(Inside(l.less,x,y)&&d.capacity>2) return Less;
                if(Inside(l.more,x,y)&&d.capacity<8) return More;
                if(Inside(l.make,x,y)&&CanCreate(d)) return Create;
            }
        }
        if(s.scroll>0&&Inside(l.up,x,y)) return ScrollUp;
        if(s.scroll<s.maximum&&Inside(l.down,x,y)) return ScrollDown;
        if(s.maximum>0&&Inside(l.track,x,y)) return ScrollDrag;
        return None;
    }
    inline void ScrollToMouse(State& s,const Layout& l,int y)
    { Scroll(s,DragValue(l.track,Thumb(l.track,s.scroll,s.maximum,s.visible),y,s.grab,s.maximum)); }

    inline Input Process(CTDialog& dlg,State& s,const Data& d,UINT msg,WPARAM wp,LPARAM lp)
    {
        View v;
        if(!Prepare(dlg,s,d,v)) return {};
        const Layout l=Geometry(d.mode);
        if(msg==WM_KEYDOWN||msg==WM_CHAR||msg==WM_KEYUP||msg==WM_SYSKEYDOWN||msg==WM_SYSCHAR)
        {
            CTEditBox* edit=Focused(d);
            if(!edit) return {};
            if(msg==WM_KEYDOWN&&wp==VK_RETURN)
            {
                // Keep the original IME text buffer. Do not dispatch Enter
                // to the native listener a second time.
                if(d.mode==SendMail) return {msg,None};
                if(edit==d.subjectEditor) return {msg,CanCreate(d)?Create:None};
                return {msg,CanSubmit(d)?Submit:None};
            }
            if(msg==WM_KEYDOWN&&wp==VK_ESCAPE)
            { edit->SetFocus(false);return {msg,None}; }
            if(msg==WM_CHAR&&(wp==VK_RETURN||wp==VK_ESCAPE)) return {msg,None};
            const unsigned handled=edit->Process(msg,wp,lp);
            // The game implements copy/paste using CTEditBox::s_pFocusEdit.
            if(msg==WM_KEYDOWN&&(wp=='C'||wp=='V')&&GetAsyncKeyState(VK_CONTROL)<0)
                return {handled,None};
            return {handled?handled:msg,None};
        }
        switch(msg)
        {
        case WM_MOUSEMOVE:case WM_LBUTTONDOWN:case WM_LBUTTONUP:case WM_LBUTTONDBLCLK:
        case WM_RBUTTONDOWN:case WM_RBUTTONUP:case WM_RBUTTONDBLCLK:
        case WM_MBUTTONDOWN:case WM_MBUTTONUP:case WM_MBUTTONDBLCLK:case WM_MOUSEWHEEL:break;
        default:return {};
        }
        POINT mouse={static_cast<short>(LOWORD(lp)),static_cast<short>(HIWORD(lp))};
        if(msg==WM_MOUSEWHEEL&&(!g_pCApp||!ScreenToClient(g_pCApp->GetHWND(),&mouse))) return {};
        const bool inside=dlg.IsInside(mouse.x,mouse.y);
        const bool capture=s.pressed==Drag||s.pressed==ScrollDrag;
        if(!inside&&!capture)
        {
            if(msg==WM_LBUTTONUP) s.pressed=None;
            return {};
        }
        const POINT pos=dlg.GetPosition();
        const int x=mouse.x-pos.x,y=mouse.y-pos.y,hit=inside?Hit(d,s,x,y):None;
        s.hover=hit;
        if(msg==WM_MOUSEWHEEL&&inside&&Inside(l.log,x,y))
        {
            s.wheel+=static_cast<short>(HIWORD(wp));
            Scroll(s,s.scroll-(s.wheel/WHEEL_DELTA)*54);s.wheel%=WHEEL_DELTA;
        }
        else if(msg==WM_LBUTTONDOWN&&inside)
        {
            s.pressed=hit;
            if(hit==Edit)
            {
                CTEditBox* edit=d.mode==ChatRoom&&Inside(l.subject,x,y)?d.subjectEditor:d.editor;
                if(edit) edit->SetFocus(true);
                s.pressed=None;
            }
            else if(hit==Drag) s.drag={x,y};
            else if(hit==ScrollDrag)
            {
                const Box b=Thumb(l.track,s.scroll,s.maximum,s.visible);
                s.grab=Inside(b,x,y)?y-b.y:b.h/2;ScrollToMouse(s,l,y);
            }
        }
        else if(msg==WM_MOUSEMOVE&&capture)
        {
            if(s.pressed==Drag)
            { Move(dlg,l,mouse.x-s.drag.x,mouse.y-s.drag.y);PositionInputs(dlg,d); }
            else ScrollToMouse(s,l,y);
        }
        else if(msg==WM_LBUTTONUP)
        {
            const int previous=s.pressed;s.pressed=None;
            if(previous==hit)
            {
                if(hit==ScrollUp) Scroll(s,s.scroll-54);
                else if(hit==ScrollDown) Scroll(s,s.scroll+54);
                else if(hit==Close||hit==Cancel||hit==Submit||hit==Entry||hit==Options||
                    hit==Less||hit==More||hit==Create) return {msg,hit};
            }
        }
        return {msg,None};
    }
    inline bool Update(CTDialog& dlg,State& s,const Data& d,POINT mouse)
    {
        View v;
        if(!Prepare(dlg,s,d,v)) return false;
        const Layout l=Geometry(d.mode);
        const bool active=g_pCApp&&g_pCApp->IsActive();
        if(!active||!(GetAsyncKeyState(VK_LBUTTON)&0x8000)) s.pressed=None;
        if(active&&s.pressed==Drag)
        { Move(dlg,l,mouse.x-s.drag.x,mouse.y-s.drag.y);PositionInputs(dlg,d); }
        if(active&&s.pressed==ScrollDrag) ScrollToMouse(s,l,mouse.y-dlg.GetPosition().y);
        s.hover=None;
        const CTDialog* top=CTDialog::GetProcessMouseOverDialog();
        if(active&&dlg.IsInside(mouse.x,mouse.y)&&(!top||top==&dlg))
        {
            CTDialog::SetProcessMouseOverDialog(&dlg);CWinCtrl::SetProcessMouseOver(true);
            const POINT pos=dlg.GetPosition();s.hover=Hit(d,s,mouse.x-pos.x,mouse.y-pos.y);
        }
        if(CTCommand* command=dlg.GetTCommand())
        {
            if(command->Exec(&dlg)) delete command;
            else if(command->IsWaitExecSucceed()) dlg.Push_Front_Cmd(command);
            else dlg.Push_Back_Cmd(command);
        }
        return true;
    }
    inline void Field(const View& v,const char* id,Box b,CTEditBox* edit,bool enabled)
    {
        auto* e=v.Get(id);Place(e,b,1);
        e->SetClass("focus",enabled&&edit&&edit->IsFocus());
        e->SetClass("disabled",!enabled);
    }
    inline void Label(const View& v,const char* id,Box b,const std::string& value)
    { Place(v.Get(id),b);Text(v.Get(id),value); }
    inline bool Draw(CTDialog& dlg,State& s,const Data& d)
    {
        View v;
        if(!Prepare(dlg,s,d,v)) return false;
        const Layout l=Geometry(d.mode);
        const POINT pos=dlg.GetPosition();
        const int sw=::getScreenWidth(),sh=::getScreenHeight();
        const bool room=d.mode==ChatRoom,chat=d.mode==PrivateChat||room,
            compact=d.mode==AddFriend||d.mode==SendMail,config=room&&!d.entry,
            editableRoom=config&&!d.roomActive&&!d.roomWaiting;
        auto* panel=v.Get("panel");
        Px(panel,"left",pos.x);Px(panel,"top",pos.y);Px(panel,"width",l.w-2);Px(panel,"height",l.h-2);
        Label(v,"caption",{12,4,l.w-55,30},d.mode==AddFriend?"Add Friend":
            d.mode==PrivateChat?"Private Message":d.mode==SendMail?"Send Mail":
            d.roomActive?"Chatroom":"Create Chatroom");
        Place(v.Get("line"),{12,36,l.w-24,1});
        Button(v.Get("close"),{l.w-34,7,24,24},Close,s.hover,s.pressed);
        Show(v.Get("label"),!room);
        if(!room)
        {
            std::string label=d.mode==AddFriend?"Character name":"To: "+Escape(d.name.c_str());
            if(d.mode==PrivateChat) label+=d.online?" (Online)":" (Offline)";
            Label(v,"label",l.label,label);
        }
        v.Get("label")->SetClass("online",d.mode==PrivateChat&&d.online);
        v.Get("label")->SetClass("offline",d.mode==PrivateChat&&!d.online);
        Show(v.Get("entry"),room);Show(v.Get("options"),room);
        Show(v.Get("subject_label"),config);Show(v.Get("subject"),editableRoom);
        for(const char* id:{"capacity_label","less","capacity","more","make"}) Show(v.Get(id),config&&!d.roomActive);
        Show(v.Get("room_notice"),room);
        if(room)
        {
            Button(v.Get("entry"),l.entry,Entry,s.hover,s.pressed,d.entry);
            Button(v.Get("options"),l.options,Options,s.hover,s.pressed,!d.entry);
            if(config)
            {
                Label(v,"subject_label",{12,75,396,19},d.roomActive?
                    "Room: "+Escape(d.roomTitle.c_str()):"Room name");
                if(editableRoom) Field(v,"subject",l.subject,d.subjectEditor,true);
                else if(!d.roomActive)
                {
                    Show(v.Get("subject"),true);Field(v,"subject",l.subject,d.subjectEditor,false);
                }
                if(!d.roomActive)
                {
                    Label(v,"capacity_label",{12,136,116,20},"Max. players");
                    Button(v.Get("less"),l.less,Less,s.hover,s.pressed,false,!d.roomWaiting&&d.capacity>2);
                    Place(v.Get("capacity"),l.capacity,1);Text(v.Get("capacity"),std::to_string(d.capacity));
                    Button(v.Get("more"),l.more,More,s.hover,s.pressed,false,!d.roomWaiting&&d.capacity<8);
                    Button(v.Get("make"),l.make,Create,s.hover,s.pressed,false,CanCreate(d));
                }
            }
            const std::string notice=d.roomWaiting?"Waiting for server...":d.roomActive?
                (d.entry?Escape(d.roomTitle.c_str()):"Public room"):"Public room";
            Label(v,"room_notice",{12,config?161:73,396,19},notice);
        }
        for(int i=0;i<8;++i)
        {
            auto* e=v.Get(Id("member_",i));
            const bool show=room&&d.entry&&i<(int)d.members.size();
            Show(e,show);
            if(show)
            {
                Place(e,{12+(i/4)*201,94+(i%4)*21,195-6,20},1);
                Text(e,Escape(d.members[i].c_str()));
            }
        }
        for(const char* id:{"log","scroll_up","scroll_track","scroll_down"}) Show(v.Get(id),chat);
        Show(v.Get("scroll_thumb"),chat&&s.maximum>0);
        const bool showEmpty=chat&&s.messages.empty();
        Show(v.Get("empty"),showEmpty);
        if(chat)
        {
            Place(v.Get("log"),l.log,1);
            if(s.dirty)
            {
                s.markup.clear();
                for(const auto& msg:s.messages)
                    s.markup+="<div class=\"message\">"+Escape(msg.c_str())+"</div>";
                s.dirty=false;
            }
            Text(v.Get("messages"),s.markup);
            auto* log=v.Get("log");
            if(v.context->GetDimensions()!=Rml::Vector2i(sw,sh))
                v.context->SetDimensions(Rml::Vector2i(sw,sh));
            v.context->Update();
            s.visible=Clamp(int(log->GetClientHeight()),1,l.log.h);
            const float overflow=log->GetScrollHeight()-log->GetClientHeight();
            s.maximum=overflow>0?static_cast<int>(std::ceil(overflow)):0;
            s.scroll=s.follow?s.maximum:Clamp(s.scroll,0,s.maximum);
            log->SetScrollTop(static_cast<float>(s.scroll));
            Label(v,"empty",{l.log.x+5,l.log.y+l.log.h/2-10,l.log.w-10,20},
                room&&!d.roomActive?"Create or join a chatroom.":"No messages yet.");
            Button(v.Get("scroll_up"),l.up,ScrollUp,s.hover,s.pressed,false,s.scroll>0);
            Button(v.Get("scroll_down"),l.down,ScrollDown,s.hover,s.pressed,false,s.scroll<s.maximum);
            Place(v.Get("scroll_track"),l.track,1);
            Show(v.Get("scroll_thumb"),s.maximum>0);
            if(s.maximum>0)
            {
                Place(v.Get("scroll_thumb"),Thumb(l.track,s.scroll,s.maximum,s.visible),1);
                v.Get("scroll_thumb")->SetClass("is-hover",s.hover==ScrollDrag||s.pressed==ScrollDrag);
            }
        }
        Show(v.Get("cancel"),compact);
        if(compact) Button(v.Get("cancel"),l.cancel,Cancel,s.hover,s.pressed);
        Field(v,"edit",l.edit,d.editor,!room||d.roomActive);
        Text(v.Get("submit"),d.mode==AddFriend?"Add Friend":"Send");
        Button(v.Get("submit"),l.submit,Submit,s.hover,s.pressed,false,CanSubmit(d));
        if(!::flushSprite()||!LunaRmlDx9::RenderContext(v.context,sw,sh))
        {
            Restore(dlg,s,d.mode);Report(s,"DX9 messenger render failed.");return false;
        }
        s.lastWarning.clear();
        // Native editor keeps the caret, clipboard, IME candidate location,
        // text length limit and codepage from the original XML.
        if(!room||d.roomActive) d.editor->Draw();
        if(editableRoom) d.subjectEditor->Draw();
        return true;
    }
}
