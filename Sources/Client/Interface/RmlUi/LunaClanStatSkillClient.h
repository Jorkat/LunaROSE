#pragma once
#include "../../../Common/LunaClanStatSkills.h"
#include "../../../Common/LunaClanStatSkillWire.h"
namespace LunaClanStatSkillClient
{
    namespace SW=LunaClanStatSkillWire;
    class Cache
    {
        std::uint32_t clan_=0,seq_=0,token_=0,lastSend_=0,lastReply_=0,noticeAt_=0,generation_=0;
        int queued_=0,queuedRow_=0,pendingPage_=0;
        std::int64_t queuedAmount_=0;
        bool sent_=false,ready_=false,writing_=false,donating_=false,notice_=false;
        SW::Reply snapshot_{};
        std::uint8_t result_=SW::Ok;
    public:
        void SetClan(std::uint32_t clan)
        {
            if(clan_!=clan){clan_=clan;++generation_;token_=0;CancelQueued();
                sent_=ready_=writing_=donating_=notice_=false;snapshot_={};}
        }
        std::uint32_t Clan()const{return clan_;}
        std::uint32_t Generation()const{return generation_;}
        void CancelQueued(){queued_=queuedRow_=0;queuedAmount_=0;}
        bool Ready()const{return ready_;}
        const SW::Reply& Snapshot()const{return snapshot_;}
        const SW::Skill* Find(int root)const
        {for(int i=0;i<snapshot_.count;++i)if(snapshot_.skills[i].root==root)return &snapshot_.skills[i];return nullptr;}
        std::vector<int> List(bool shop)const
        {
            std::vector<int> result;if(!ready_)return result;
            for(int root:LunaClanStatSkills::Definitions().Roots())
                if((Find(root)==nullptr)==shop)result.push_back(root);
            return result;
        }
        bool CanBuy(int root,bool master)const
        {
            const auto* d=LunaClanStatSkills::Definitions().Find(root);
            return master&&ready_&&!writing_&&!queued_&&d&&d->level==0&&!Find(root)&&snapshot_.funds>=d->cost;
        }
        std::int64_t Remaining(int root,int row)const
        {
            const auto* e=Find(root);const auto* d=LunaClanStatSkills::Definitions().Find(row);
            return ready_&&e&&d&&e->row==row&&d->root==root&&d->next&&e->progress>=0&&e->progress<d->amount?
                d->amount-e->progress:0;
        }
        bool CanDonate(int root,int row)const{return !writing_&&!queued_&&Remaining(root,row)>0;}
        bool QueueBuy(int root,bool master){if(!CanBuy(root,master))return false;queued_=root;return true;}
        bool QueueDonation(int root,int row,std::int64_t amount)
        {
            if(!CanDonate(root,row)||amount<=0||amount>Remaining(root,row))return false;
            queued_=root;queuedRow_=row;queuedAmount_=amount;return true;
        }
        void Tick(std::uint32_t now)
        {
            if(token_&&now-lastSend_>8000){token_=0;ready_=writing_=false;CancelQueued();result_=SW::DatabaseError;notice_=true;noticeAt_=now;}
            if(ready_&&now-lastReply_>12000){ready_=false;CancelQueued();}
            if(notice_&&now-noticeAt_>5000)notice_=false;
        }
        SW::Request Next(std::uint32_t now,int page,bool master)
        {
            if(!clan_||token_||(sent_&&now-lastSend_<400))return {};
            if(queued_)
            {
                const int root=queued_,row=queuedRow_;const auto amount=queuedAmount_;CancelQueued();
                if(row?(CanDonate(root,row)&&amount<=Remaining(root,row)):CanBuy(root,master))
                {
                    if(++seq_==0)++seq_;
                    token_=seq_;lastSend_=now;sent_=writing_=true;donating_=row!=0;pendingPage_=page;
                    return {static_cast<std::uint8_t>(row?SW::Donate:SW::Buy),seq_,root,page,row,amount};
                }
                result_=SW::Changed;notice_=true;noticeAt_=now;
            }
            if(sent_&&snapshot_.page==page&&now-lastSend_<2000)return {};
            if(++seq_==0)++seq_;
            token_=seq_;lastSend_=now;sent_=true;writing_=false;pendingPage_=page;
            return {SW::Query,seq_,0,page,0,0};
        }
        bool Accept(const SW::Reply& r,std::uint32_t now)
        {
            if(!token_||r.token!=token_||r.clanId!=clan_||r.page!=pendingPage_||!SW::Valid(r))return false;
            const bool wrote=writing_;token_=0;writing_=false;lastReply_=now;
            ready_=r.result!=SW::DatabaseError&&r.result!=SW::NotMember;
            if(ready_)
            {
                auto& cat=LunaClanStatSkills::Definitions();
                for(int i=0;i<r.count;++i)
                {
                    const auto* d=cat.Find(r.skills[i].row);
                    if(!d||d->root!=r.skills[i].root||(d->next?r.skills[i].progress>=d->amount:r.skills[i].progress!=0))
                    {ready_=false;break;}
                }
            }
            if(ready_)snapshot_=r;else CancelQueued();
            if(wrote||!ready_||r.result!=SW::Ok)
            {result_=ready_?r.result:static_cast<std::uint8_t>(r.result==SW::NotMember?SW::NotMember:SW::DatabaseError);notice_=true;noticeAt_=now;}
            return true;
        }
        const char* Status()const
        {
            if(queued_||writing_)return queuedRow_||donating_?"Processing contribution...":"Processing purchase...";
            if(notice_)
                switch(result_){
                case SW::Ok:return donating_?"Materials contributed.":"Skill purchased at level 0.";
                case SW::Upgraded:return "Clan skill upgraded!";
                case SW::NotMaster:return "Your rank cannot purchase clan skills.";
                case SW::AlreadyOwned:return "This skill is already owned.";
                case SW::Insufficient:return donating_?"Not enough materials.":"Not enough Clan Funds.";
                case SW::Invalid:return "Skill unavailable. Select it again.";
                case SW::NotMember:return "Clan membership unavailable.";
                case SW::Busy:return "Inventory busy. Try again.";
                case SW::Changed:return "Upgrade progress changed. Check the remaining amount.";
                case SW::DatabaseError:return "Clan skill server unavailable. Retrying...";
                }
            return ready_?"":"Synchronizing clan skills...";
        }
    };
    inline Cache& State(){static Cache cache;return cache;}
}
