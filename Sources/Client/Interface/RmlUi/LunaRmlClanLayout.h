#pragma once
#include <string>
#include <vector>
namespace LunaRmlClan
{
    constexpr int Width=790,Height=514,Rows=11,SkillRows=7,PermissionRows=8,MissionRows=4;
    enum Tab { Members,Info,Missions,Skills,Permissions };
    enum Filter { All,Online,Officers };
    enum Hit { None,Drag,Close,Search,ClearSearch,ScrollUp,ScrollDown,ScrollDrag,Whisper,Party,Promote,Demote,Kick,Entrust,Invite,Leave,EditNotice,EditSlogan,Preview,ApplyMark,Disband,EditText,SaveText,CancelText,SkillUp,SkillDown,SkillScroll,TabFirst=40,FilterFirst=50,RowFirst=60,SkillFirst=90,MissionAvailable=110,MissionActive,MissionPrev,MissionNext,MissionActivateFirst=120,PermissionFirst=300 };
    struct Box { int x,y,w,h; };
    inline bool Inside(Box b,int x,int y) { return x>=b.x&&x<b.x+b.w&&y>=b.y&&y<b.y+b.h; }
    inline int Clamp(int x,int a,int b) { return x<a?a:x>b?b:x; }
    inline int Last(int count,int rows=Rows) { return count>rows?count-rows:0; }
    inline bool Fits(int w,int h) { return w>=Width&&h>=Height; }
    constexpr Box Caption{0,0,752,36},CloseBox{756,7,24,24},
        SearchBox{12,124,222,28},ClearBox{211,127,20,22},
        MemberPanel{12,159,538,303},DetailPanel{557,124,221,338},
        ListTrack{530,204,17,237},ListUp{530,183,17,18},ListDown{530,444,17,18},
        InviteBox{557,473,221,29},LeaveBox{12,473,132,29},
        NoticeBox{12,149,442,97},NoticeEdit{332,252,122,28},
        SloganBox{12,308,442,57},SloganEdit{332,371,122,28},
        MarkBox{12,428,442,74},PreviewBox{208,462,113,29},ApplyBox{327,462,117,29},
        RightInfo{465,124,313,378},DisbandBox{632,465,134,29},
        EditorBox{24,168,742,240},EditorSave{554,445,100,30},EditorCancel{662,445,104,30},
        SkillsPanel{12,124,766,378},SkillTrack{758,148,17,328},SkillUpBox{758,127,17,18},SkillDownBox{758,480,17,18},
        MissionPanel{12,124,766,378},MissionAvailableBox{19,131,180,28},MissionActiveBox{203,131,154,28},
        MissionPrevBox{19,465,99,29},MissionNextBox{672,465,99,29};
    inline Box TabBox(int t) { return {12+t*154,87,150,29}; }
    inline Box FilterBox(int f) { return {241+f*103,124,98,28}; }
    inline Box Row(int r) { return {15,183+r*25,512,24}; }
    inline Box SkillRow(int r) { return {16,130+r*52,738,50}; }
    inline Box MissionRow(int r) { return {19,166+r*72,752,68}; }
    inline Box MissionActivateBox(int row) {Box b=MissionRow(row);return {b.x+378,b.y+38,114,25};}
    inline int LastMissionPage(int count) { return count>0?(count-1)/MissionRows:0; }
    inline Box SkillIcon(int r) { Box b=SkillRow(r);return {b.x+8,b.y+5,40,40}; }
    inline Box MemberButton(int i) {return {569,248+i*34,197,29};}
    inline Box Thumb(Box track,int pos,int max,int visible)
    {
        if(max<=0) return track;
        int h=Clamp(int((long long)track.h*visible/(max+visible)),18,track.h);
        return {track.x,track.y+int((long long)(track.h-h)*Clamp(pos,0,max)/max),track.w,h};
    }
    inline int DragValue(Box track,Box thumb,int y,int grab,int maximum)
    {
        int travel=track.h-thumb.h;
        if(maximum<=0||travel<=0) return 0;
        return int(((long long)Clamp(y-track.y-grab,0,travel)*maximum+travel/2)/travel);
    }
    inline int Capacity(int grade,int rank)
    {
        if(grade<1||grade>7) return 0;
        switch(rank) {case 6:return 1;case 5:return grade*3/10+1;case 4:return grade+2;case 3:return grade*18/10+2;default:return 0;}
    }
    // Exact RGB values from CNameBox.cpp / GetClanNameColor().
    // Keep this table in sync with the nameplate if its palette changes.
    inline const char* GradeColor(int grade)
    {
        switch(grade)
        {
        case 1:return "#89f3ff";
        case 2:return "#96ff7a";
        case 3:return "#ffe47a";
        case 4:return "#ffa66b";
        case 5:return "#ff716b";
        case 6:return "#ff88c8";
        case 7:return "#e095ff";
        default:return "#d9d9d9";
        }
    }
    inline Box PermissionBox(int action,int rank) {return {221+(rank-1)*90,205+action*34,29,25};}
    inline bool PermissionHit(int hit) {return hit>=PermissionFirst&&hit<PermissionFirst+PermissionRows*5;}
    inline int Action(int tab,bool editing,int x,int y)
    {
        if(Inside(CloseBox,x,y)) return Close;
        if(Inside(Caption,x,y)) return Drag;
        if(editing)
        {
            if(Inside(EditorBox,x,y)) return EditText;
            if(Inside(EditorSave,x,y)) return SaveText;
            if(Inside(EditorCancel,x,y)) return CancelText;
            return None;
        }
        for(int i=0;i<5;++i) if(Inside(TabBox(i),x,y)) return TabFirst+i;
        if(tab==Members)
        {
            if(Inside(ClearBox,x,y)) return ClearSearch;
            if(Inside(SearchBox,x,y)) return Search;
            for(int i=0;i<3;++i) if(Inside(FilterBox(i),x,y)) return FilterFirst+i;
            if(Inside(ListUp,x,y)) return ScrollUp;
            if(Inside(ListDown,x,y)) return ScrollDown;
            if(Inside(ListTrack,x,y)) return ScrollDrag;
            for(int i=0;i<Rows;++i) if(Inside(Row(i),x,y)) return RowFirst+i;
            for(int i=0;i<6;++i) if(Inside(MemberButton(i),x,y)) return Whisper+i;
            if(Inside(InviteBox,x,y)) return Invite;
            if(Inside(LeaveBox,x,y)) return Leave;
        }
        if(tab==Info)
        {
            if(Inside(NoticeEdit,x,y)) return EditNotice;
            if(Inside(SloganEdit,x,y)) return EditSlogan;
            if(Inside(PreviewBox,x,y)) return Preview;
            if(Inside(ApplyBox,x,y)) return ApplyMark;
            if(Inside(DisbandBox,x,y)) return Disband;
        }
        if(tab==Permissions)
            for(int a=0;a<PermissionRows;++a)for(int r=1;r<=5;++r)
                if(Inside(PermissionBox(a,r),x,y))return PermissionFirst+a*5+r-1;
        if(tab==Missions)
        {
            if(Inside(MissionAvailableBox,x,y)) return MissionAvailable;
            if(Inside(MissionActiveBox,x,y)) return MissionActive;
            if(Inside(MissionPrevBox,x,y)) return MissionPrev;
            if(Inside(MissionNextBox,x,y)) return MissionNext;
            for(int i=0;i<MissionRows;++i) if(Inside(MissionActivateBox(i),x,y)) return MissionActivateFirst+i;
        }
        if(tab==Skills)
        {
            if(Inside(SkillUpBox,x,y)) return SkillUp;
            if(Inside(SkillDownBox,x,y)) return SkillDown;
            if(Inside(SkillTrack,x,y)) return SkillScroll;
            for(int i=0;i<SkillRows;++i) if(Inside(SkillIcon(i),x,y)) return SkillFirst+i;
        }
        return None;
    }
}
