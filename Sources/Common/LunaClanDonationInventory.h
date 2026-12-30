#pragma once
#include "LunaClanMissions.h"
#include <cstdint>
#include <vector>

// The same helper is used in the client for count and server for a planned copy.
namespace LunaClanDonationInventory
{
    template<class Item>
    inline std::int64_t CountItem(Item& item,int target)
    {
        if(item.GetTYPE()!=target/1000||item.GetItemNO()!=target%1000) return 0;
        return item.IsEnableDupCNT()?static_cast<std::int64_t>(item.GetQuantity()):1;
    }
    template<class Inventory>
    inline std::int64_t Owned(Inventory& inventory,int type,int target,int first,int end)
    {
        if(type==LunaClanMissions::DonateZulie)
            return inventory.m_i64Money>0?inventory.m_i64Money:0;
        if(type!=LunaClanMissions::DonateItems||target<=0||target%1000==0) return 0;
        std::int64_t owned=0;
        for(int i=first;i<end;++i) owned+=CountItem(inventory.m_ItemLIST[i],target);
        return owned;
    }
    template<class Inventory>
    inline bool Plan(Inventory& inventory,int type,int target,std::int64_t amount,
                     int first,int end,short& weight,std::vector<int>& changed)
    {
        changed.clear();
        if(amount<=0||Owned(inventory,type,target,first,end)<amount) return false;
        if(type==LunaClanMissions::DonateZulie){inventory.m_i64Money-=amount;return true;}
        if(type!=LunaClanMissions::DonateItems) return false;
        for(int i=first;i<end&&amount>0;++i)
        {
            auto& item=inventory.m_ItemLIST[i];
            const auto quantity=CountItem(item,target);
            if(quantity<=0) continue;
            const auto take=quantity<amount?quantity:amount;
            auto sub=item;
            if(sub.IsEnableDupCNT()) sub.m_uiQuantity=static_cast<unsigned int>(take);
            inventory.SubtractITEM(static_cast<short>(i),sub,weight);
            changed.push_back(i);amount-=take;
        }
        return amount==0;
    }
}
