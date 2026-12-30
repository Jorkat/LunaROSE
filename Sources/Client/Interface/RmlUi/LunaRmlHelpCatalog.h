#pragma once
#include <string>
#include <vector>
#include <map>
#include <cstdint>
#include <utility>

namespace LunaRmlHelp
{
    constexpr int MaxNodes=8192,MaxDepth=128,MaxFileSize=16*1024*1024;
    struct Topic
    {
        std::string title,body,search;
        int parent=-1,depth=0,children=0;
        bool expanded=true;
    };
    struct Catalog
    {
        std::vector<Topic> nodes;
        bool basicGuide=false;
        int Add(int parent,const std::string& title,const std::string& body={})
        {
            Topic t;t.title=title;t.body=body;t.parent=parent;
            if(parent>=0)
            {
                t.depth=nodes[parent].depth+1;
                ++nodes[parent].children;
            }
            const int id=static_cast<int>(nodes.size());
            nodes.push_back(std::move(t));return id;
        }
        bool HasArticle() const
        {
            for(const auto& t:nodes)if(t.body.find_first_not_of(" \t\r\n")!=std::string::npos)return true;
            return false;
        }
    };
    // Same byte format as CFileSystem::ReadPascalString:
    // 7 bits in the first byte, optionally another 8 bits in the second.
    struct Reader
    {
        const std::vector<unsigned char>& bytes;size_t cursor=0;
        bool Text(std::string& out)
        {
            if(cursor>=bytes.size())return false;
            unsigned n=bytes[cursor++];
            if(n&0x80)
            {
                if(cursor>=bytes.size())return false;
                n=(n&0x7f)|(unsigned(bytes[cursor++])<<7);
            }
            if(n>bytes.size()-cursor)return false;
            out.assign(reinterpret_cast<const char*>(bytes.data()+cursor),n);cursor+=n;
            while(!out.empty()&&out.back()=='\0')out.pop_back();
            for(auto& c:out)if(c=='\0')c=' ';
            return true;
        }
        bool Count(int& out)
        {
            if(bytes.size()-cursor<4)return false;
            const auto* p=bytes.data()+cursor;
            const uint32_t n=uint32_t(p[0])|(uint32_t(p[1])<<8)|(uint32_t(p[2])<<16)|(uint32_t(p[3])<<24);
            cursor+=4;
            if(n>MaxNodes)return false;
            out=static_cast<int>(n);return true;
        }
    };
    inline bool ReadNode(Reader& r,Catalog& out,int parent,int depth)
    {
        if(depth>MaxDepth||out.nodes.size()>=MaxNodes)return false;
        std::string title;int children=0;
        if(!r.Text(title)||!r.Count(children))return false;
        const int node=out.Add(parent,title);
        for(int i=0;i<children;++i)if(!ReadNode(r,out,node,depth+1))return false;
        return true;
    }
    inline bool Parse(const std::vector<unsigned char>& bytes,Catalog& output)
    {
        if(bytes.empty()||bytes.size()>MaxFileSize)return false;
        Reader r{bytes};Catalog result;
        std::string version;int declared=0,pages=0;
        // The first count is a legacy header field; the root's child count
        // controls the actual preorder traversal (as in LoadHelpContents).
        if(!r.Text(version)||!r.Count(declared)||declared<=0||
           !ReadNode(r,result,-1,0)||!r.Count(pages))return false;
        std::map<std::string,std::vector<int>> byTitle;
        std::map<std::string,size_t> next;
        for(int i=0;i<(int)result.nodes.size();++i)byTitle[result.nodes[i].title].push_back(i);
        for(int i=0;i<pages;++i)
        {
            std::string title,body;
            if(!r.Text(title)||!r.Text(body))return false;
            auto& indices=byTitle[title];auto& used=next[title];
            if(used<indices.size())result.nodes[indices[used++]].body=body;
            else
            {
                // Preserve articles that the old name map discarded, including
                // orphan pages and multiple articles that share a title.
                if(result.nodes.size()>=MaxNodes)return false;
                const int id=result.Add(0,title,body);indices.push_back(id);++used;
            }
        }
        // A single title-keyed article can describe multiple tree entries.
        for(const auto& item:byTitle)
        {
            const size_t used=next[item.first];
            if(used>0&&used<item.second.size())
                for(size_t i=used;i<item.second.size();++i)
                    result.nodes[item.second[i]].body=result.nodes[item.second[used-1]].body;
        }
        output=std::move(result);return true;
    }
    inline void AddBasicGuide(Catalog& c)
    {
        // Original LunaROSE guidance; only used when there are no loaded articles.
        // Do not replace the game's authored help data.
        if(c.HasArticle())return;
        if(c.nodes.empty())c.Add(-1,"Help");
        c.basicGuide=true;
        const int guide=c.Add(0,"Getting started");
        c.Add(guide,"Character & inventory",
            "Open Character to see your level, attributes and equipment. Open Inventory to manage the items and Zulie you carry.\n\n"
            "Hover over an item to read its tooltip. Use the equipment and inventory windows to manage your gear.");
        c.Add(guide,"World & travel",
            "Use the minimap to orient yourself. Speak to NPCs or interact with available event objects to see their choices.\n\n"
            "When a Field Warp window opens, read the destination name carefully before choosing where to travel.");
        c.Add(guide,"Skills & quests",
            "Open Skills to review the skills you have learned. Use the Quest window to read your active quests and their objectives.\n\n"
            "Check the requirements of a skill or quest before using it or proceeding.");
        const int items=c.Add(0,"Items & crafting");
        c.Add(items,"Shops & storage",
            "NPC shops display available items. Review the Buy and Sell lists and their Zulie totals before confirming.\n\n"
            "Use Storage to keep items and manage deposited or withdrawn Zulie.");
        c.Add(items,"Crafting, refine & separation",
            "Use the appropriate crafting or item-upgrade interface. Review the target item, required materials and displayed costs.\n\n"
            "Check the shown success rate or output before beginning. Available recipes and upgrade possibilities depend on the item and your skills.");
        const int social=c.Add(0,"Playing together");
        c.Add(social,"Party",
            "The Party window shows members, party level and available health information. Party Settings contains experience and loot distribution rules.\n\n"
            "The party leader manages the shared rules.");
        c.Add(social,"Trade",
            "Review your offer and the other player's offer, including all items and Zulie.\n\n"
            "Mark yourself ready only when the offer is correct, then use the final confirmation when both players are ready. If an offer changes, review it again.");
        const int settings=c.Add(0,"Interface");
        c.Add(settings,"Game options",
            "Open System and choose Game Options to adjust display, graphics, sound, gameplay and social preferences.\n\n"
            "Save your changes when you are satisfied with your settings.");
        c.Add(settings,"Finding information",
            "Select a help topic in the left menu to read it on the right. Use Search to filter topic names and explanations.\n\n"
            "You can also open the Monster Database or Achievements from the relevant game menu to view their information.");
    }
    inline std::string AsciiFold(std::string s)
    {for(auto& c:s)if(c>='A'&&c<='Z')c=static_cast<char>(c+'a'-'A');return s;}
    inline std::string EscapeUtf8(const std::string& s,bool breaks=false)
    {
        std::string out;
        for(size_t i=0;i<s.size();++i)
        {
            const char c=s[i];
            switch(c)
            {
            case '&':out+="&amp;";break;case '<':out+="&lt;";break;case '>':out+="&gt;";break;
            case '"':out+="&quot;";break;case '\'':out+="&#39;";break;
            case '\r':case '\n':
                if(c=='\r'&&i+1<s.size()&&s[i+1]=='\n')++i;
                out+=breaks?"<br />":" ";break;
            default:out+=c;
            }
        }
        return out;
    }
    inline bool HiddenRoot(const Catalog& c)
    {
        return !c.nodes.empty()&&c.nodes[0].children>0&&c.nodes[0].body.find_first_not_of(" \t\r\n")==std::string::npos;
    }
    inline std::vector<int> Visible(const Catalog& c,const std::string& query)
    {
        std::vector<int> rows;
        const int n=static_cast<int>(c.nodes.size());
        if(!n)return rows;
        std::vector<unsigned char> direct(n,0),show(n,0);
        const bool filtering=!query.empty(),hideRoot=HiddenRoot(c);
        if(filtering)
        {
            for(int i=0;i<n;++i)
            {
                const auto& t=c.nodes[i];
                const bool parentMatch=t.parent>=0&&direct[t.parent];
                direct[i]=!(i==0&&hideRoot)&&(t.search.find(query)!=std::string::npos||parentMatch);
                show[i]=direct[i];
            }
            for(int i=n-1;i>=0;--i)if(show[i]&&c.nodes[i].parent>=0)show[c.nodes[i].parent]=1;
        }
        else
        {
            for(int i=0;i<n;++i)
            {
                const auto& t=c.nodes[i];
                show[i]=(t.parent<0||(show[t.parent]&&(c.nodes[t.parent].expanded||(hideRoot&&t.parent==0))));
            }
        }
        for(int i=hideRoot?1:0;i<n;++i)if(show[i])rows.push_back(i);
        return rows;
    }
    inline int FirstArticle(const Catalog& c,const std::vector<int>& rows)
    {
        for(int id:rows)if(c.nodes[id].body.find_first_not_of(" \t\r\n")!=std::string::npos)return id;
        return rows.empty()?-1:rows.front();
    }
    inline std::string Breadcrumb(const Catalog& c,int id)
    {
        std::vector<std::string> parts;
        for(int p=id>=0&&id<(int)c.nodes.size()?c.nodes[id].parent:-1;p>=0;p=c.nodes[p].parent)
            if(!(p==0&&HiddenRoot(c)))parts.push_back(c.nodes[p].title);
        std::string out;
        for(auto i=parts.rbegin();i!=parts.rend();++i){if(!out.empty())out+=" / ";out+=*i;}
        return out;
    }
}
