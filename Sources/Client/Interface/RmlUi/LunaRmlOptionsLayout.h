#pragma once
namespace LunaRmlOptions {
constexpr int Width=630, Height=440, DropRows=6;
constexpr int None=0, Drag=5;
struct Box { int x,y,w,h; };
inline bool Inside(Box b,int x,int y) { return x>=b.x && x<b.x+b.w && y>=b.y && y<b.y+b.h; }
inline int Clamp(int x,int a,int b) { return x<a?a:x>b?b:x; }
inline bool Fits(int w,int h) { return w>=Width && h>=Height; }
struct Control { const char* id; int action,page; Box box; };
inline const Control* Controls(int& count) { static const Control items[]={
    {"close",1,-1,{594,7,24,24}},
    {"nav_0",100,-1,{15,51,150,49}},
    {"nav_1",101,-1,{15,104,150,49}},
    {"nav_2",102,-1,{15,157,150,49}},
    {"nav_3",103,-1,{15,210,150,49}},
    {"nav_4",104,-1,{15,263,150,49}},
    {"nav_5",105,-1,{15,316,150,49}},
    {"reset_ui",2,-1,{11,397,151,31}},
    {"cancel",3,-1,{386,397,99,31}},
    {"save",4,-1,{492,397,126,31}},
    {"resolution",10,0,{414,117,194,31}},
    {"frequency",11,0,{414,178,194,31}},
    {"screen_a",12,0,{414,239,91,31}},
    {"screen_b",13,0,{511,239,97,31}},
    {nullptr,20,1,{181,152,432,32}},
    {"background_a",15,1,{414,223,91,31}},
    {"background_b",16,1,{511,223,97,31}},
    {nullptr,21,2,{181,155,432,32}},
    {nullptr,22,2,{181,269,432,32}},
    {"target_a",30,3,{186,138,422,40}},
    {"target_b",31,3,{186,184,422,40}},
    {"pc_a",32,3,{414,247,91,31}},
    {"pc_b",33,3,{511,247,97,31}},
    {"npc_a",34,3,{414,308,91,31}},
    {"npc_b",35,3,{511,308,97,31}},
    {"request_0_a",40,4,{414,113,91,31}},
    {"request_0_b",41,4,{511,113,97,31}},
    {"request_1_a",42,4,{414,166,91,31}},
    {"request_1_b",43,4,{511,166,97,31}},
    {"request_2_a",44,4,{414,219,91,31}},
    {"request_2_b",45,4,{511,219,97,31}},
    {"request_3_a",46,4,{414,272,91,31}},
    {"request_3_b",47,4,{511,272,97,31}},
    {"request_4_a",48,4,{414,325,91,31}},
    {"request_4_b",49,4,{511,325,97,31}},
    {"chat_a",50,5,{186,145,422,38}},
    {"chat_b",51,5,{186,235,422,38}},
    {"drop_0",200,-2,{299,139,307,29}},
    {"drop_1",201,-2,{299,171,307,29}},
    {"drop_2",202,-2,{299,203,307,29}},
    {"drop_3",203,-2,{299,235,307,29}},
    {"drop_4",204,-2,{299,267,307,29}},
    {"drop_5",205,-2,{299,299,307,29}},
    {"drop_up",210,-2,{299,338,53,28}},
    {"drop_down",211,-2,{553,338,53,28}},
}; count=sizeof(items)/sizeof(items[0]); return items; }
inline int SliderValue(int x,int maxValue) { return Clamp(((Clamp(x,186,608)-186)*maxValue+211)/422,0,maxValue); }
inline int LastOffset(int count) { return count>DropRows?count-DropRows:0; }
inline int Hit(int page,int drop,int rows,int x,int y) {
    int count=0; const Control* controls=Controls(count);
    if(drop) {
        for(int i=0;i<count;++i) {
            const Control& c=controls[i];
            if(c.page!=-2 || !Inside(c.box,x,y)) continue;
            if(c.action>=200 && c.action<206 && c.action-200>=rows) return None;
            return c.action;
        }
        return 6; // dismiss popup; no click-through
    }
    for(int i=0;i<count;++i) {
        const Control& c=controls[i];
        if((c.page==-1 || c.page==page) && Inside(c.box,x,y)) return c.action;
    }
    return Inside({0,0,Width,36},x,y)?Drag:None;
}
}
