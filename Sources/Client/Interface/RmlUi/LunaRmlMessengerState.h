#pragma once
#include <string>
#include <deque>
#include <vector>
class CTEditBox;
namespace LunaRmlMessenger
{
    enum Mode { AddFriend,PrivateChat,ChatRoom,SendMail };
    enum Action { None,Drag,Close,Submit,Cancel,Entry,Options,Less,More,Create,ScrollUp,ScrollDown,ScrollDrag,Edit };
    struct Box { int x,y,w,h; };
    inline bool Inside(Box b,int x,int y) { return x>=b.x&&x<b.x+b.w&&y>=b.y&&y<b.y+b.h; }
    inline int Clamp(int x,int a,int b) { return x<a?a:x>b?b:x; }
    struct Layout
    {
        int w,h;
        Box label,edit,submit,cancel,log,up,down,track,entry,options,subject,less,more,make,capacity;
    };
    inline Layout Geometry(Mode mode)
    {
        Layout l={};
        if(mode==AddFriend)
        {
            l.w=330;l.h=151;l.label={12,44,306,20};l.edit={12,65,306,29};
            l.submit={12,109,183,30};l.cancel={202,109,116,30};
        }
        else if(mode==SendMail)
        {
            l.w=394;l.h=254;l.label={12,44,370,20};l.edit={12,66,370,136};
            l.submit={12,214,224,29};l.cancel={243,214,139,29};
        }
        else if(mode==PrivateChat)
        {
            l.w=416;l.h=351;l.label={12,44,392,20};l.log={12,70,369,232};
            l.up={386,70,18,18};l.down={386,284,18,18};l.track={386,91,18,190};
            l.edit={12,311,308,28};l.submit={326,311,78,28};
        }
        else
        {
            l.w=420;l.h=467;l.entry={12,43,196,28};l.options={213,43,195,28};
            l.subject={12,96,396,28};l.less={129,132,34,27};l.capacity={168,132,69,27};
            l.more={242,132,34,27};l.make={282,132,126,27};
            l.log={12,184,373,233};l.up={390,184,18,18};l.down={390,399,18,18};l.track={390,205,18,191};
            l.edit={12,427,312,28};l.submit={330,427,78,28};
        }
        return l;
    }
    inline Box Thumb(Box track,int pos,int max,int visible)
    {
        if(max<=0) return track;
        int h=Clamp(int((long long)track.h*visible/(max+visible)),18,track.h);
        return {track.x,track.y+int((long long)(track.h-h)*Clamp(pos,0,max)/max),track.w,h};
    }
    inline int DragValue(Box track,Box thumb,int y,int grab,int max)
    {
        int travel=track.h-thumb.h;
        if(max<=0||travel<=0) return 0;
        return int(((long long)Clamp(y-track.y-grab,0,travel)*max+travel/2)/travel);
    }
    struct Data
    {
        Mode mode=AddFriend;
        CTEditBox* editor=nullptr; // actual native input buffer, not a second RML input
        CTEditBox* subjectEditor=nullptr;
        bool roomActive=false,roomWaiting=false,entry=false,online=true,sendEnabled=true;
        int capacity=2;
        std::string name,roomTitle;
        std::vector<std::string> members;
    };
    struct SavedEdit
    {
        CTEditBox* edit=nullptr;
        int w=0,h=0;
    };
    struct State
    {
        bool active=false,follow=true;
        int oldW=0,oldH=0,pressed=None,hover=None,grab=0,wheel=0;
        int scroll=0,maximum=0,visible=1;
        POINT drag={0,0};
        SavedEdit edits[2];
        std::deque<std::string> messages;
        std::string markup,lastWarning;
        bool dirty=true;
        void Add(const char* msg)
        {
            if(!msg||!*msg) return;
            messages.emplace_back(msg);
            while(messages.size()>200) messages.pop_front();
            dirty=true;
        }
        void Clear()
        {
            messages.clear();markup.clear();scroll=maximum=wheel=0;follow=true;dirty=true;
        }
    };
    struct Input { unsigned consumed=0;int action=None; };
}
