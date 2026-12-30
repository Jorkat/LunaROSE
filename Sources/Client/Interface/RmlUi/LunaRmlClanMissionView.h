#pragma once
#include "LunaRmlClan.h"
#include "LunaClanMissionClient.h"

namespace LunaRmlClan
{
    inline const char* MissionTypeName(int type)
    {
        switch(type)
        {
        case LunaClanMissions::KillMonster: return "Monster hunt";
        case LunaClanMissions::DonateZulie: return "Zulie donation";
        case LunaClanMissions::DonateItems: return "Item donation";
        default: return "Unknown";
        }
    }

    inline void DrawMissionCatalogue(const View& v,int clanGrade,bool master,bool active,
        int& page,int hover,int pressed,DWORD /*now*/,
        std::int64_t (*owned)(const LunaClanMissions::Definition&)=nullptr)
    {
        auto& cache=LunaClanMissionClient::State();
        const auto& catalogue=LunaClanMissions::Definitions();
        const auto available=cache.List(clanGrade,false);
        const auto running=cache.List(clanGrade,true);
        const auto& list=active?running:available;
        const int count=static_cast<int>(list.size());
        const int last=LastMissionPage(count);
        page=Clamp(page,0,last);
        const bool loaded=catalogue.IsLoaded();
        Place(v.Get("mission_box"),MissionPanel,1);
        Button(v.Get("mission_available"),MissionAvailableBox,MissionAvailable,hover,pressed,!active);
        Text(v.Get("mission_available"),"Available ("+Number(available.size())+")");
        Button(v.Get("mission_active"),MissionActiveBox,MissionActive,hover,pressed,active);
        Text(v.Get("mission_active"),"Active ("+Number(running.size())+")");
        Text(v.Get("mission_status"),loaded?cache.Status(master):"Mission definitions unavailable.");

        const bool empty=!loaded||count==0;
        Show(v.Get("mission_title"),empty);
        if(empty)
            Text(v.Get("mission_title"),!loaded?(catalogue.Error().empty()?"Waiting for LIST_CLAN_MISSION.STB...":Escape(catalogue.Error().c_str())):
                active?cache.Ready()?"No active missions.":"Synchronizing active missions...":
                "No missions available for this clan grade.");

        const char* prefixes[]={"mission_row_","mission_name_","mission_desc_",
            "mission_meta_","mission_amount_","mission_reward_"};
        for(int i=0;i<MissionRows;++i)
        {
            const int index=page*MissionRows+i;
            const auto* mission=loaded&&index<count?list[index]:nullptr;
            const auto* state=mission&&active?cache.Find(mission->id):nullptr;
            for(const char* prefix:prefixes) Show(v.Get(Id(prefix,i)),mission!=nullptr);
            const bool donation=state&&state->missionType!=LunaClanMissions::KillMonster;
            Show(v.Get(Id("mission_activate_",i)),mission&&(!active||donation));
            Show(v.Get(Id("mission_owned_",i)),donation);
            Show(v.Get(Id("mission_track_",i)),state!=nullptr);
            Show(v.Get(Id("mission_fill_",i)),state&&state->progress>0);
            if(!mission) continue;
            const auto b=MissionRow(i);
            Place(v.Get(Id("mission_row_",i)),b,1);
            Label(v,Id("mission_name_",i),{b.x+10,b.y+5,490,20},Escape(mission->title.c_str()));
            Label(v,Id("mission_desc_",i),{b.x+10,b.y+27,active?(donation?302:490):360,active?19:36},Escape(mission->description.c_str()));
            Label(v,Id("mission_meta_",i),{b.x+506,b.y+5,235,19},
                std::string(MissionTypeName(mission->type))+" | Grade "+Number(mission->requiredGrade)+"+");
            if(state)
            {
                const int width=donation?354:490;
                const int filled=Clamp((int)((double)state->progress/(double)state->goal*width),0,width);
                Place(v.Get(Id("mission_track_",i)),{b.x+10,b.y+49,width,12},1);
                Place(v.Get(Id("mission_fill_",i)),{b.x+11,b.y+50,Clamp(filled-2,0,width-2),10});
                Show(v.Get(Id("mission_fill_",i)),filled>2);
                Label(v,Id("mission_amount_",i),{b.x+506,b.y+25,235,19},Number(state->progress)+" / "+Number(state->goal));
                Label(v,Id("mission_reward_",i),{b.x+506,b.y+45,235,19},Number(state->reward)+" Clan Funds");
                if(donation)
                {
                    const bool matches=state->missionType==mission->type&&state->targetId==mission->targetId;
                    const std::int64_t amount=matches&&owned?owned(*mission):0;
                    Label(v,Id("mission_owned_",i),{b.x+315,b.y+22,177,19},
                        matches?"Have: "+Number(amount):"Definition changed");
                    Button(v.Get(Id("mission_activate_",i)),MissionActivateBox(i),MissionActivateFirst+i,
                        hover,pressed,false,matches&&amount>0&&cache.CanDonate());
                    Text(v.Get(Id("mission_activate_",i)),"Donate");
                }
            }
            else
            {
                Label(v,Id("mission_amount_",i),{b.x+506,b.y+25,235,19},"Required: "+Number(mission->amount));
                Label(v,Id("mission_reward_",i),{b.x+506,b.y+45,235,19},Number(mission->reward)+" Clan Funds");
                const bool enabled=master&&cache.CanActivate();
                Button(v.Get(Id("mission_activate_",i)),MissionActivateBox(i),MissionActivateFirst+i,
                    hover,pressed,false,enabled);
                Text(v.Get(Id("mission_activate_",i)),!master?"No permission":"Activate");
            }
        }
        Show(v.Get("mission_prev"),loaded);
        Show(v.Get("mission_next"),loaded);
        Show(v.Get("mission_page"),loaded);
        if(loaded)
        {
            Button(v.Get("mission_prev"),MissionPrevBox,MissionPrev,hover,pressed,false,page>0);
            Button(v.Get("mission_next"),MissionNextBox,MissionNext,hover,pressed,false,page<last);
            const int first=page*MissionRows;
            const int end=Clamp(first+MissionRows,0,count);
            Text(v.Get("mission_page"),count==0?active?"0 active":"0 available":Number(first+1)+" - "+Number(end)+" / "+Number(count));
        }
    }
}
