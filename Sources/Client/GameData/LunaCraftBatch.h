#pragma once
#include <vector>
#include <algorithm>
namespace LunaCraftBatch
{
    constexpr int Materials=4, Limit=999;
    struct Material { int type=0,no=0,count=0,index=0; bool stackable=false; };
    struct Stack { int index,type,no,quantity; };
    inline bool Matches(const Material& m,const Stack& s)
    { return s.type==m.type&&s.no==m.no&&s.quantity>=m.count&&(m.stackable||s.index==m.index); }
    // A packet has ONE inventory index per material. Never combine partial stacks,
    // reuse an index within a packet, or automatically substitute a different item.
    inline bool Plan(const Material (&materials)[Materials],const std::vector<Stack>& stacks,
        const int (&fixed)[Materials],int (&chosen)[Materials])
    {
        int order[Materials]={0,1,2,3};
        for(int i=0;i<Materials;++i)chosen[i]=0;
        for(int i=0;i<Materials;++i)
        {
            if(!materials[i].count||!fixed[i])continue;
            for(int j=0;j<i;++j)if(chosen[j]==fixed[i])return false;
            bool found=false;
            for(const auto& s:stacks)if(s.index==fixed[i]&&Matches(materials[i],s)){found=true;break;}
            if(!found)return false;
            chosen[i]=fixed[i];
        }
        std::stable_sort(order,order+Materials,[&](int a,int b){return materials[a].count>materials[b].count;});
        for(int i:order)
        {
            if(!materials[i].count||chosen[i])continue;
            const Stack* best=nullptr;
            for(const auto& s:stacks)
            {
                if(!Matches(materials[i],s))continue;
                bool used=false;for(int j=0;j<Materials;++j)if(chosen[j]==s.index){used=true;break;}
                if(used)continue;
                if(!best||s.quantity<best->quantity)best=&s;
            }
            if(!best)return false;
            chosen[i]=best->index;
        }
        return true;
    }
    inline int Count(const Material (&materials)[Materials],std::vector<Stack> stacks,int cap)
    {
        if(cap<=0)return 0;
        if(cap>Limit)cap=Limit;
        int fixed[Materials],chosen[Materials];
        bool any=false;
        for(int i=0;i<Materials;++i){fixed[i]=materials[i].index;if(materials[i].count)any=true;}
        if(!any)return 0;
        int count=0;
        while(count<cap&&Plan(materials,stacks,fixed,chosen))
        {
            ++count;
            for(int i=0;i<Materials;++i)
            {
                if(!materials[i].count)continue;
                for(auto& s:stacks)if(s.index==chosen[i]){s.quantity-=materials[i].count;break;}
                fixed[i]=0;
            }
            // Unique non-stackable equipment is never automatically replaced.
            bool unique=false;
            for(const auto& m:materials)if(m.count&&!m.stackable)unique=true;
            if(unique)break;
        }
        return count;
    }
    inline int ClampQuantity(int quantity,int maximum)
    { return maximum<=0?1:quantity<1?1:quantity>maximum?maximum:quantity; }
}
