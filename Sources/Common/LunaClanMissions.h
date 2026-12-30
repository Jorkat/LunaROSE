#pragma once

// Shared definition-only catalogue. The client reads using its VFS and
// the game server reads the same STB from BASE_DATA_DIR.
// Activation, contributions and rewards must be implemented server-side.
#include <cstddef>
#include <cstdint>
#include <fstream>
#include <set>
#include <string>
#include <vector>

namespace LunaClanMissions
{
    enum Type { KillMonster=1, DonateZulie=2, DonateItems=3 };

    struct Definition
    {
        int id=0, requiredGrade=0, type=0, targetId=0;
        std::int64_t amount=0, reward=0;
        std::string title, description;
    };

    inline bool Eligible(const Definition& mission, int clanGrade)
    {
        return clanGrade >= mission.requiredGrade && clanGrade > 0;
    }

    inline std::string Trim(const std::string& value)
    {
        const auto first=value.find_first_not_of(" \t\r\n");
        if(first==std::string::npos) return std::string();
        return value.substr(first,value.find_last_not_of(" \t\r\n")-first+1);
    }

    inline std::string ColumnName(const std::string& value)
    {
        std::string result=Trim(value);
        for(char& c:result)
            if(c>='A'&&c<='Z') c=static_cast<char>(c-'A'+'a');
        return result;
    }

    // Digits only, with an explicit signed 64-bit bound; never truncate
    // large Zulie requirements or allow partially numeric strings.
    inline bool Number(const std::string& raw, std::int64_t& value)
    {
        const std::string s=Trim(raw);
        if(s.empty()) return false;
        value=0;
        const std::int64_t limit=9223372036854775807LL;
        for(char c:s)
        {
            if(c<'0'||c>'9') return false;
            const int digit=c-'0';
            if(value>(limit-digit)/10) return false;
            value=value*10+digit;
        }
        return true;
    }

    struct StbReader
    {
        const std::vector<unsigned char>& bytes;
        std::size_t pos=0;
        explicit StbReader(const std::vector<unsigned char>& input):bytes(input){}
        bool Skip(std::size_t n)
        {
            if(pos>bytes.size()||n>bytes.size()-pos) return false;
            pos+=n;return true;
        }
        bool U16(unsigned& n)
        {
            if(pos>bytes.size()||bytes.size()-pos<2) return false;
            n=static_cast<unsigned>(bytes[pos])|
                (static_cast<unsigned>(bytes[pos+1])<<8);
            pos+=2;return true;
        }
        bool U32(unsigned& n)
        {
            if(pos>bytes.size()||bytes.size()-pos<4) return false;
            n=0;
            for(unsigned i=0;i<4;++i)
                n|=static_cast<unsigned>(bytes[pos+i])<<(i*8);
            pos+=4;return true;
        }
        bool Text(std::string& s)
        {
            unsigned n=0;
            if(!U16(n)||n>32767||pos>bytes.size()||n>bytes.size()-pos) return false;
            s.clear();
            if(n) s.assign(reinterpret_cast<const char*>(&bytes[pos]),n);
            pos+=n;
            return s.find('\0')==std::string::npos;
        }
    };

    class Catalog
    {
    public:
        enum { MaxFileSize=16*1024*1024 };
        bool IsLoaded() const { return loaded_; }
        const std::string& Error() const { return error_; }
        const std::vector<Definition>& All() const { return missions_; }

        void Clear()
        {
            missions_.clear();loaded_=false;error_.clear();
        }
        bool Fail(const std::string& reason)
        {
            Clear();error_=reason;return false;
        }
        const Definition* Find(int id) const
        {
            for(const auto& mission:missions_) if(mission.id==id) return &mission;
            return nullptr;
        }
        int CountForGrade(int grade) const
        {
            int count=0;
            for(const auto& mission:missions_) if(Eligible(mission,grade)) ++count;
            return count;
        }
        std::vector<const Definition*> ForGrade(int grade) const
        {
            std::vector<const Definition*> result;
            for(const auto& mission:missions_)
                if(Eligible(mission,grade)) result.push_back(&mission);
            return result;
        }

        bool LoadBytes(const std::vector<unsigned char>& bytes)
        {
            Clear();
            if(bytes.size()<20||bytes.size()>MaxFileSize||
               bytes[0]!='S'||bytes[1]!='T'||bytes[2]!='B'||bytes[3]!='1')
                return Fail("Expected a valid STB1 mission file.");

            StbReader r(bytes);
            r.pos=4;
            unsigned offset=0,rows=0,columns=0,height=0;
            if(!r.U32(offset)||!r.U32(rows)||!r.U32(columns)||!r.U32(height)||
               rows<2||rows>32768||columns<9||columns>128||
               offset>=bytes.size()||!r.Skip(2*(columns+1)))
                return Fail("Invalid mission STB header.");

            // STB1 has a row-name column, which is not a data column.
            // Resolve the remaining columns by name, including when a
            // visual editor inserts the user's leading Unused column.
            const char* names[]={
                "mission id","clan grade","mission type","target id",
                "amount","clan funds reward","mission title","mission description"
            };
            int field[8]={-1,-1,-1,-1,-1,-1,-1,-1};
            std::string s;
            for(unsigned c=0;c<columns;++c)
            {
                if(!r.Text(s)) return Fail("Truncated mission STB column names.");
                if(c==0) continue;
                s=ColumnName(s);
                for(int f=0;f<8;++f)
                    if(s==names[f])
                    {
                        if(field[f]>=0) return Fail("Duplicate mission STB column: "+s);
                        field[f]=static_cast<int>(c)-1;
                    }
            }
            for(int f=0;f<8;++f)
                if(field[f]<0) return Fail(std::string("Missing mission column: ")+names[f]);
            // Skip corner and row labels; Mission ID is explicit data.
            for(unsigned i=0;i<rows;++i)
                if(!r.Text(s)) return Fail("Truncated mission STB row labels.");
            if(r.pos>offset) return Fail("Invalid mission STB data offset.");
            r.pos=offset;

            std::vector<Definition> fresh;
            std::set<int> ids;
            std::vector<std::string> cells(columns-1);
            for(unsigned row=0;row<rows-1;++row)
            {
                for(auto& cell:cells)
                    if(!r.Text(cell)) return Fail("Truncated mission STB data.");
                const std::string where="Mission row "+std::to_string(row)+": ";
                // Allow empty/reserved rows, including row 0, but not a
                // partially configured definition with an invalid ID.
                bool empty=true;
                for(int f=0;f<8;++f)
                {
                    const std::string value=Trim(cells[field[f]]);
                    if(!value.empty()&&(f>=6||value!="0")) empty=false;
                }
                if(empty) continue;

                std::int64_t n[6]={};
                for(int f=0;f<6;++f)
                {
                    if(f==3&&Trim(cells[field[f]]).empty()) continue;
                    if(!Number(cells[field[f]],n[f]))
                        return Fail(where+"invalid "+names[f]+".");
                }
                if(n[0]<=0||n[0]>2147483647LL||
                   n[1]<=0||n[1]>2147483647LL||
                   n[2]<KillMonster||n[2]>DonateItems||
                   n[3]>2147483647LL||n[4]<=0||
                   (n[2]==DonateZulie?n[3]!=0:n[3]<=0))
                    return Fail(where+"invalid ID, grade, type, target or amount.");
                Definition mission;
                mission.id=static_cast<int>(n[0]);
                mission.requiredGrade=static_cast<int>(n[1]);
                mission.type=static_cast<int>(n[2]);
                mission.targetId=static_cast<int>(n[3]);
                mission.amount=n[4];mission.reward=n[5];
                mission.title=Trim(cells[field[6]]);
                mission.description=Trim(cells[field[7]]);
                if(mission.title.empty()||mission.description.empty())
                    return Fail(where+"missing title or description.");
                if(!ids.insert(mission.id).second)
                    return Fail(where+"duplicate mission ID.");
                fresh.push_back(mission);
            }
            if(r.pos!=bytes.size()) return Fail("Unexpected bytes after mission STB data.");
            missions_.swap(fresh);loaded_=true;return true;
        }

        bool LoadFile(const char* path)
        {
            Clear();
            std::ifstream file(path,std::ios::binary|std::ios::ate);
            if(!file) return Fail("Cannot open LIST_CLAN_MISSION.STB.");
            const std::streamoff size=file.tellg();
            if(size<=0||size>MaxFileSize) return Fail("Invalid mission STB size.");
            std::vector<unsigned char> bytes(static_cast<std::size_t>(size));
            file.seekg(0,std::ios::beg);
            if(!file.read(reinterpret_cast<char*>(bytes.data()),static_cast<std::streamsize>(size)))
                return Fail("Cannot read LIST_CLAN_MISSION.STB.");
            return LoadBytes(bytes);
        }

    private:
        std::vector<Definition> missions_;
        std::string error_;
        bool loaded_=false;
    };

    // One catalogue in each executable. It becomes read-only after startup.
    inline Catalog& Definitions()
    {
        static Catalog catalogue;
        return catalogue;
    }
}
