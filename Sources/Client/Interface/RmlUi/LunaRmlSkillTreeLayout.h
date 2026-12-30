#pragma once
#include <vector>
#include <algorithm>
namespace LunaRmlSkillTree
{
    constexpr int Width=718, Height=478, Columns=3, Rows=4, Pitch=86;
    constexpr int GridX=12, GridY=83, CardW=144, CardH=62, ColPitch=154;
    constexpr int GridW=456, GridH=Rows*Pitch;
    struct Rect { int x,y,w,h; };
    inline bool Inside(Rect r,int x,int y)
    { return x>=r.x && y>=r.y && x<r.x+r.w && y<r.y+r.h; }
    inline int Clamp(int x,int a,int b) { return x<a?a:x>b?b:x; }
    constexpr Rect Header{0,0,678,36}, Close{684,7,24,24},
        Up{12,439,36,28}, Down{428,439,36,28},
        Action{480,439,226,28}, Detail{480,79,226,350};
    inline Rect Tab(int t) { return {12+t*100,44,96,28}; }
    inline Rect Card(int row,int col,int offset)
    { return {GridX+col*ColPitch,GridY+(row-offset)*Pitch,CardW,CardH}; }

    struct Node
    {
        int base=0, row=0, col=0, depth=0, state=0;
        std::vector<int> parents;
    };
    inline int Index(const std::vector<Node>& nodes,int id)
    {
        for (int i=0;i<(int)nodes.size();++i) if(nodes[i].base==id) return i;
        return -1;
    }
    inline int Depth(std::vector<Node>& nodes,int i)
    {
        Node& n=nodes[i];
        if(n.state==2) return n.depth;
        if(n.state==1) return -1; // malformed cyclic prerequisites
        n.state=1;
        for(int p:n.parents)
        {
            const int j=Index(nodes,p);
            if(j<0 || j==i) continue;
            const int d=Depth(nodes,j);
            if(d>=0 && d+1>n.depth) n.depth=d+1;
        }
        n.state=2;
        return n.depth;
    }
    inline int Layout(std::vector<Node>& nodes)
    {
        int maxDepth=0;
        for(auto& n:nodes) { n.state=0; n.depth=0; }
        for(int i=0;i<(int)nodes.size();++i)
        {
            const int d=Depth(nodes,i);
            if(d>maxDepth) maxDepth=d;
        }
        // Group all skills of the same prerequisite depth. Slot columns are
        // assigned in STB order so the layout is deterministic.
        int row=0;
        for(int d=0;d<=maxDepth;++d)
        {
            int k=0;
            for(auto& n:nodes) if(n.depth==d)
            { n.row=row+k/Columns; n.col=k%Columns; ++k; }
            row+=(k+Columns-1)/Columns;
        }
        return row;
    }
    inline int Last(int rows) { return rows>Rows?rows-Rows:0; }
    inline bool Visible(const Node& n,int scroll) { return n.row>=scroll && n.row<scroll+Rows; }
}
