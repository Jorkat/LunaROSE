#pragma once
#include <vector>
namespace LunaRmlQuest
{
    constexpr int Width=676, Height=436, Rows=8, Pitch=43, ItemSlots=6;
    struct Box { int x,y,w,h; };
    constexpr Box Caption{0,0,638,36}, CloseBox{642,7,24,24},
        ListArea{12,75,214,348}, ListUp{210,75,16,18}, ListDown{210,403,16,18},
        ListTrack{210,96,16,304}, Desc{240,87,404,207},
        DetailUp{647,87,17,18}, DetailDown{647,276,17,18},
        DetailTrack{647,108,17,165}, GiveUp{520,395,144,30};
    inline Box Row(int row) { return {12,75+row*Pitch,193,40}; }
    inline Box Item(int i) { return {240+i*72,327,56,54}; }
    inline bool Inside(Box b,int x,int y)
    { return x>=b.x&&y>=b.y&&x<b.x+b.w&&y<b.y+b.h; }
    inline int Clamp(int x,int a,int b) { return x<a?a:x>b?b:x; }
    inline int Last(int count) { return count>Rows?count-Rows:0; }
    inline bool Fits(int w,int h) { return w>=Width&&h>=Height; }

    struct Entry { int slot,id; };
    struct Roster
    {
        std::vector<Entry> entries;
        int selectedSlot=-1,selectedID=0,offset=0;
        int Index() const
        {
            for(int i=0;i<(int)entries.size();++i)
                if(entries[i].slot==selectedSlot&&entries[i].id==selectedID) return i;
            return -1;
        }
        void Scroll(int next) { offset=Clamp(next,0,Last((int)entries.size())); }
        bool Select(int i)
        {
            if(i<0||i>=(int)entries.size()) return false;
            const bool changed=selectedSlot!=entries[i].slot||selectedID!=entries[i].id;
            selectedSlot=entries[i].slot; selectedID=entries[i].id;
            if(i<offset) offset=i;
            else if(i>=offset+Rows) offset=i-Rows+1;
            return changed;
        }
        // Keep the real quest slot and ID, not its changing visible row.
        // On deletion, preserve the same quest ID if it moved; otherwise
        // select the last quest, as the original quest journal did.
        bool Sync(const std::vector<Entry>& next)
        {
            const int oldSlot=selectedSlot,oldID=selectedID;
            entries=next;
            Scroll(offset);
            if(entries.empty())
            { selectedSlot=-1;selectedID=0;offset=0; }
            else
            {
                int i=Index();
                if(i<0)
                    for(int j=0;j<(int)entries.size();++j)
                        if(entries[j].id==oldID) { i=j;break; }
                if(i<0) i=(int)entries.size()-1;
                // Do not snap the viewport back to a selected quest on
                // every frame after the user scrolls independently.
                if(oldSlot!=entries[i].slot||oldID!=entries[i].id) Select(i);
            }
            return oldSlot!=selectedSlot||oldID!=selectedID;
        }
        const Entry* AtRow(int row) const
        {
            const int i=offset+row;
            return row>=0&&row<Rows&&i>=0&&i<(int)entries.size()?&entries[i]:nullptr;
        }
    };
    inline Box Thumb(Box track,int position,int maximum,int visible)
    {
        if(maximum<=0||visible<=0) return track;
        const int h=Clamp(int((long long)track.h*visible/(maximum+visible)),18,track.h);
        const int y=track.y+int((long long)(track.h-h)*Clamp(position,0,maximum)/maximum);
        return {track.x,y,track.w,h};
    }
    inline int DragValue(Box track,Box thumb,int y,int grab,int maximum)
    {
        const int travel=track.h-thumb.h;
        if(maximum<=0||travel<=0) return 0;
        return int(((long long)Clamp(y-track.y-grab,0,travel)*maximum+travel/2)/travel);
    }
    inline int TimerWidth(unsigned remaining,unsigned limit,int width)
    {
        if(!limit||width<=0) return 0;
        if(remaining>=limit) return width;
        return int((unsigned long long)remaining*width/limit);
    }
    enum Hit { None,Drag,Close,Abandon,ScrollUp,ScrollDown,ScrollList,
        ScrollDetailUp,ScrollDetailDown,ScrollDetail,RowFirst=20,ItemFirst=40 };
    inline int Action(int x,int y)
    {
        if(Inside(CloseBox,x,y)) return Close;
        if(Inside(Caption,x,y)) return Drag;
        if(Inside(GiveUp,x,y)) return Abandon;
        if(Inside(ListUp,x,y)) return ScrollUp;
        if(Inside(ListDown,x,y)) return ScrollDown;
        if(Inside(ListTrack,x,y)) return ScrollList;
        if(Inside(DetailUp,x,y)) return ScrollDetailUp;
        if(Inside(DetailDown,x,y)) return ScrollDetailDown;
        if(Inside(DetailTrack,x,y)) return ScrollDetail;
        for(int i=0;i<Rows;++i) if(Inside(Row(i),x,y)) return RowFirst+i;
        for(int i=0;i<ItemSlots;++i) if(Inside(Item(i),x,y)) return ItemFirst+i;
        return None;
    }
}
