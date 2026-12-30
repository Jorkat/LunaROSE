#pragma once
#include "../../../Common/LunaClanMissionProtocol.h"
#include "../../../Common/LunaClanMissions.h"
#include <vector>

namespace LunaClanMissionClient
{
    namespace MW=LunaClanMissionWire;
    class Cache
    {
        std::uint32_t clan_=0,sequence_=0,pending_=0,lastSend_=0,lastReply_=0,noticeAt_=0,generation_=0;
        std::uint8_t pendingAction_=0,result_=MW::Ok;
        MW::Request queued_{};
        MW::Reply assembling_{};
        bool havePart_=false,sent_=false,ready_=false,activated_=false,notice_=false,completedNotice_=false,donationNotice_=false;
        std::vector<MW::Entry> entries_;
    public:
        void Reset(std::uint32_t clan=0)
        {
            ++generation_;
            clan_=clan;pending_=lastSend_=lastReply_=noticeAt_=0;
            pendingAction_=0;result_=MW::Ok;queued_={};assembling_={};havePart_=false;
            sent_=ready_=activated_=notice_=completedNotice_=donationNotice_=false;entries_.clear();
        }
        void SetClan(std::uint32_t clan){if(clan_!=clan) Reset(clan);}
        std::uint32_t Clan() const {return clan_;}
        std::uint32_t Generation() const {return generation_;}
        bool Ready() const {return ready_;}
        bool Pending() const {return pending_!=0;}
        bool CanSend(std::uint32_t now) const {return clan_&&!pending_&&(!sent_||now-lastSend_>=400);}
        bool CanActivate() const {return clan_&&ready_&&!queued_.action&&!(pending_&&pendingAction_!=MW::Query);}
        bool CanDonate() const {return CanActivate();}
        const MW::Request& Queued() const {return queued_;}
        bool QueueActivation(int id)
        {
            if(!CanActivate()||id<=0||Find(id)) return false;
            queued_={MW::Activate,0,id,0,0};return true;
        }
        bool QueueDonation(int id,std::int64_t cycle,std::int64_t amount)
        {
            const auto* entry=Find(id);
            if(!CanDonate()||!entry||entry->missionType==1||entry->cycleId!=cycle||
               amount<=0||amount>entry->goal-entry->progress) return false;
            queued_={MW::Donate,0,id,amount,cycle};return true;
        }
        void CancelQueued(){queued_={};}
        void RejectQueued(std::uint8_t result,std::uint32_t now)
        {
            CancelQueued();result_=result;notice_=true;noticeAt_=now;completedNotice_=donationNotice_=false;
        }
        MW::Request BeginQueued(std::uint32_t now)
        {
            if(!queued_.action) return {};
            if(!ready_){CancelQueued();return {};}
            const auto* e=Find(queued_.missionId);
            if(queued_.action==MW::Activate&&e){RejectQueued(MW::AlreadyActive,now);return {};}
            if(queued_.action==MW::Donate&&(!e||e->cycleId!=queued_.cycleId))
            {RejectQueued(MW::MissionChanged,now);return {};}
            if(queued_.action==MW::Donate&&queued_.amount>e->goal-e->progress)
            {RejectQueued(MW::ExcessAmount,now);return {};}
            auto req=Begin(queued_.action,queued_.missionId,now,queued_.amount,queued_.cycleId);
            if(req.token) CancelQueued();
            return req;
        }
        void Tick(std::uint32_t now)
        {
            if(pending_&&now-lastSend_>=(pendingAction_==MW::Donate?25000u:6000u))
            {pending_=0;ready_=false;havePart_=false;result_=MW::DatabaseError;notice_=true;
             completedNotice_=donationNotice_=false;noticeAt_=now;}
            if(ready_&&now-lastReply_>=10000) ready_=false;
            if(!ready_) CancelQueued();
            if(notice_&&now-noticeAt_>=5000) notice_=false;
        }
        bool NeedsQuery(std::uint32_t now) const
        {return !queued_.action&&CanSend(now)&&(!sent_||now-lastSend_>=2000);}
        MW::Request Begin(std::uint8_t action,int id,std::uint32_t now,std::int64_t amount=0,std::int64_t cycle=0)
        {
            if(!CanSend(now)||(action==MW::Query&&queued_.action)) return {};
            if(++sequence_==0) ++sequence_;
            MW::Request req{action,sequence_,id,amount,cycle};
            if(!MW::ValidRequest(req)) return {};
            pending_=req.token;pendingAction_=action;lastSend_=now;sent_=true;havePart_=false;
            return req;
        }
        bool Accept(const MW::Reply& reply,std::uint32_t now)
        {
            if(!pending_||reply.token!=pending_||reply.clanId!=clan_||!MW::ValidReply(reply)) return false;
            const bool activation=pendingAction_==MW::Activate,donation=pendingAction_==MW::Donate;
            pending_=0;lastReply_=now;havePart_=false;
            const bool wasReady=ready_;
            ready_=reply.result!=MW::DatabaseError&&reply.result!=MW::NotMember;
            bool completed=reply.completed!=0;
            if(ready_)
            {
                if(wasReady&&!activation)
                    for(const auto& old:entries_)
                    {
                        bool found=false;
                        for(int i=0;i<reply.count;++i)
                            if(reply.entries[i].cycleId==old.cycleId) found=true;
                        if(!found) completed=true;
                    }
                entries_.assign(reply.entries,reply.entries+reply.count);
            }
            if(!ready_) CancelQueued();
            if(activation&&reply.result==MW::Ok) activated_=true;
            if(activation||donation||!ready_||completed)
            {
                result_=reply.result;notice_=true;noticeAt_=now;
                completedNotice_=completed&&ready_&&reply.result==MW::Ok;donationNotice_=donation&&reply.result==MW::Ok;
            }
            else if(!notice_) result_=MW::Ok;
            return true;
        }
        // Returns true only after a complete, validated snapshot.
        bool AcceptPart(const MW::ReplyPart& p,std::uint32_t now)
        {
            if(!pending_||p.token!=pending_||p.clanId!=clan_||!MW::ValidPart(p)) return false;
            if(p.offset==0)
            {
                assembling_={};assembling_.token=p.token;assembling_.clanId=p.clanId;
                assembling_.result=p.result;assembling_.completed=p.completed;assembling_.funds=p.funds;
                assembling_.count=p.total;havePart_=true;
            }
            else if(!havePart_||assembling_.token!=p.token||assembling_.count!=p.total||
                assembling_.result!=p.result||assembling_.completed!=p.completed||assembling_.funds!=p.funds) return false;
            for(int i=0;i<p.count;++i) assembling_.entries[p.offset+i]=p.entries[i];
            if(p.offset+p.count!=p.total) return false;
            return Accept(assembling_,now);
        }
        bool TakeActivated(){bool value=activated_;activated_=false;return value;}
        const MW::Entry* Find(int id) const
        {for(const auto& e:entries_) if(e.missionId==id) return &e;return nullptr;}
        std::vector<const LunaClanMissions::Definition*> List(int grade,bool active) const
        {
            auto result=LunaClanMissions::Definitions().ForGrade(grade);
            std::vector<const LunaClanMissions::Definition*> filtered;
            for(const auto* def:result)
                if((Find(def->id)!=nullptr)==active) filtered.push_back(def);
            return filtered;
        }
        const char* Status(bool master) const
        {
            if(queued_.action==MW::Donate||(pending_&&pendingAction_==MW::Donate)) return "Processing donation...";
            if(queued_.action==MW::Activate||(pending_&&pendingAction_==MW::Activate)) return "Activating mission...";
            if(notice_)
            {
                if(completedNotice_) return "Mission completed! Clan Funds awarded.";
                if(donationNotice_) return "Donation accepted. Thank you!";
                switch(result_)
                {
                case MW::Ok:return "Mission activated.";
                case MW::NotMaster:return "Your rank cannot activate missions.";
                case MW::WrongGrade:return "Clan grade requirement not met.";
                case MW::AlreadyActive:return "This mission is already active.";
                case MW::Unsupported:return "Mission type unavailable.";
                case MW::DatabaseError:return "Mission server unavailable. Retrying...";
                case MW::NotMember:return "Clan membership could not be verified.";
                case MW::LimitReached:return "Maximum active missions reached.";
                case MW::InvalidMission:return "Mission unavailable.";
                case MW::Insufficient:return "Not enough Zulie or items in inventory.";
                case MW::MissionChanged:return "Mission has changed. Please select it again.";
                case MW::ExcessAmount:return "Remaining amount changed. Choose a new amount.";
                case MW::Busy:return "Inventory busy. Finish trade/shop or retry.";
                }
            }
            if(!ready_) return "Synchronizing clan missions...";
            return master?"Activate missions to earn Clan Funds.":"Contribute to active missions with your clan.";
        }
    };
    inline Cache& State(){static Cache cache;return cache;}
}
