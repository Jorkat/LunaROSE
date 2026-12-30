#pragma once
#include "LunaClanMissions.h" // shared checked STB1 reader + numeric parsing
#include <map>
#include <set>

namespace LunaClanStatSkills
{
    constexpr int MaxRoots=64;
    struct Definition
    {
        int row=0,level=0,ability=0,percent=0,item=0,amount=0,next=0,icon=0,root=0;
        std::int64_t cost=0;
        std::string name,description;
    };
    inline const char* AbilityName(int ability)
    {
        switch(ability)
        {
        case 10:return "Strength";case 11:return "Dexterity";
        case 12:return "Intelligence";case 13:return "Concentration";
        case 14:return "Charm";case 15:return "Sensibility";
        case 18:return "Attack Power";case 24:return "Attack Speed";
        default:return nullptr;
        }
    }
    inline std::int64_t BaseBonus(std::int64_t base,int percent)
    {
        if(base<=0||percent<=0||percent>100) return 0;
        // Exact integer rounding down, no overflow for nonnegative 64-bit base.
        return (base/100)*percent+(base%100)*percent/100;
    }
    class Catalog
    {
        std::map<int,Definition> rows_;
        std::vector<int> roots_;
        bool loaded_=false;
        std::string error_;
    public:
        enum {MaxFileSize=16*1024*1024};
        bool IsLoaded() const{return loaded_;}
        const std::string& Error() const{return error_;}
        const std::vector<int>& Roots() const{return roots_;}
        const Definition* Find(int id) const
        {const auto it=rows_.find(id);return it==rows_.end()?nullptr:&it->second;}
        int Count() const{return (int)rows_.size();}
        void Clear(){rows_.clear();roots_.clear();loaded_=false;error_.clear();}
        bool Fail(const std::string& error){Clear();error_=error;return false;}
        bool LoadBytes(const std::vector<unsigned char>& b)
        {
            using namespace LunaClanMissions;
            Clear();
            if(b.size()<20||b.size()>MaxFileSize||b[0]!='S'||b[1]!='T'||b[2]!='B'||b[3]!='1')
                return Fail("Expected STB1 clan stat skills.");
            StbReader r(b);r.pos=4;
            unsigned offset=0,rows=0,cols=0,height=0;
            if(!r.U32(offset)||!r.U32(rows)||!r.U32(cols)||!r.U32(height)||
                rows<2||rows>32768||cols!=12||offset>=b.size()||!r.Skip(2*(cols+1)))
                return Fail("Expected 11 data columns (Unused + 10 fields).");
            const char* expected[]={"unused","level","stat reward","stat %","item required","item amount",
                "next upgrade","funds cost","icon","skill name","skill description"};
            std::string s;
            for(unsigned c=0;c<cols;++c)
            {
                if(!r.Text(s)) return Fail("Truncated header.");
                if(c&&ColumnName(s)!=expected[c-1]) return Fail("Unexpected clan skills column: "+s);
            }
            for(unsigned i=0;i<rows;++i)if(!r.Text(s))return Fail("Truncated row labels.");
            if(r.pos>offset)return Fail("Invalid data offset.");
            r.pos=offset;
            for(unsigned row=0;row<rows-1;++row)
            {
                std::string c[11];
                for(auto& value:c)if(!r.Text(value))return Fail("Truncated skill row.");
                bool empty=true;
                for(int i=1;i<11;++i)if(!Trim(c[i]).empty()&&(i>=9||Trim(c[i])!="0"))empty=false;
                if(empty)continue;
                const std::string where="Clan skill row "+std::to_string(row)+": ";
                std::int64_t n[8]={};
                for(int i=0;i<8;++i)
                {
                    if(i>=3&&i<=6&&Trim(c[i+1]).empty())continue;
                    if(!Number(c[i+1],n[i])||(i!=6&&n[i]>2147483647LL))
                        return Fail(where+"invalid numeric field.");
                }
                if(!row||n[0]>255||!AbilityName((int)n[1])||n[2]>100||
                   (n[0]==0?(n[2]!=0||n[6]<=0||!n[5]):(n[2]<=0||n[6]!=0))||
                   n[7]<=0||n[7]>65535||n[5]>=rows-1||
                   (n[5]?(n[3]<=0||n[4]<=0):(n[3]!=0||n[4]!=0))||
                   n[3]>999999||Trim(c[9]).empty()||Trim(c[10]).empty())
                    return Fail(where+"invalid level, percentage, cost, item, next row or icon.");
                Definition d;d.row=(int)row;d.level=(int)n[0];d.ability=(int)n[1];
                d.percent=(int)n[2];d.item=(int)n[3];d.amount=(int)n[4];d.next=(int)n[5];
                d.cost=n[6];d.icon=(int)n[7];d.name=Trim(c[9]);d.description=Trim(c[10]);
                rows_.emplace(d.row,d);
                if(d.level==0)roots_.push_back(d.row);
            }
            if(r.pos!=b.size()||roots_.empty()||roots_.size()>MaxRoots)return Fail("Invalid root count or trailing bytes.");
            std::set<int> visited,abilities;
            for(int root:roots_)
            {
                auto* first=&rows_.at(root);
                if(!abilities.insert(first->ability).second)return Fail("Duplicate clan ability chain.");
                int row=root;
                while(row)
                {
                    auto it=rows_.find(row);
                    if(it==rows_.end()||!visited.insert(row).second)return Fail("Invalid or shared upgrade link.");
                    auto& skill=it->second;skill.root=root;
                    if(skill.next)
                    {
                        const auto* next=Find(skill.next);
                        if(!next||next->level!=skill.level+1||next->ability!=skill.ability||
                            next->percent<=skill.percent)return Fail("Invalid next upgrade at row "+std::to_string(row));
                    }
                    row=skill.next;
                }
            }
            if(visited.size()!=rows_.size())return Fail("Orphan clan skill upgrade row.");
            loaded_=true;return true;
        }
        bool LoadFile(const char* path)
        {
            Clear();std::ifstream f(path,std::ios::binary|std::ios::ate);
            if(!f)return Fail("Cannot open LIST_CLAN_SKILLS.STB.");
            const auto size=f.tellg();if(size<=0||size>MaxFileSize)return Fail("Invalid STB size.");
            std::vector<unsigned char> b((std::size_t)size);f.seekg(0);
            if(!f.read(reinterpret_cast<char*>(b.data()),(std::streamsize)size))return Fail("Short STB read.");
            return LoadBytes(b);
        }
    };
    inline Catalog& Definitions(){static Catalog instance;return instance;}
}
