#include "stdafx.h"
#include "DiscordPresence.h"

#include "discord_rpc.h"

#include "Game.h"
#include "IO_Terrain.h"
#include "System/CGame.h"

#include <cstring>
#include <ctime>
#include <cstdio>

bool CDiscordPresence::m_bInitialized = false;
long long CDiscordPresence::m_llStartTimestamp = 0;

std::string CDiscordPresence::m_strLastDetails;
std::string CDiscordPresence::m_strLastState;

namespace
{
    const char* DISCORD_APPLICATION_ID =
        "1168632808705622157";

    const char* GetJobName(int jobId)
    {
        switch (jobId)
        {
        case 0:   return "Visitor";

        case 111: return "Soldier";
        case 121: return "Knight";
        case 122: return "Champion";

        case 211: return "Muse";
        case 221: return "Mage";
        case 222: return "Cleric";

        case 311: return "Hawker";
        case 321: return "Raider";
        case 322: return "Scout";

        case 411: return "Dealer";
        case 421: return "Bourgeois";
        case 422: return "Artisan";

        default:  return "Unknown";
        }
    }
}

void CDiscordPresence::Initialize()
{
    if (m_bInitialized)
        return;

    DiscordEventHandlers handlers;
    std::memset(&handlers, 0, sizeof(handlers));

    Discord_Initialize(
        DISCORD_APPLICATION_ID,
        &handlers,
        1,
        nullptr
    );

    m_llStartTimestamp =
        static_cast<long long>(std::time(nullptr));

    m_bInitialized = true;

    SetCharacterSelect();
}

void CDiscordPresence::Update()
{
    if (!m_bInitialized)
        return;

    Discord_RunCallbacks();

    const int gameState =
        CGame::GetInstance().GetCurrStateID();

    if (gameState == CGame::GS_MAIN ||
        gameState == CGame::GS_WARP ||
        gameState == CGame::GS_MOVEMAIN ||
        gameState == CGame::GS_MOVEPLANET)
    {
        UpdateInGame();
    }
    else
    {
        SetCharacterSelect();
    }
}

void CDiscordPresence::UpdateInGame()
{
    if (!g_pAVATAR || !g_pTerrain)
        return;

    const char* characterName = g_pAVATAR->Get_NAME();

    if (!characterName || characterName[0] == '\0')
        return;

    const int level = g_pAVATAR->Get_LEVEL();
    const int jobId = g_pAVATAR->Get_JOB();

    const char* jobName = GetJobName(jobId);

    const int zoneId = g_pTerrain->GetZoneNO();

    const char* mapName = ZONE_NAME(zoneId);

    if (!mapName || mapName[0] == '\0')
        mapName = "Unknown location";

    char details[256] = { 0 };

    sprintf_s(
        details,
        sizeof(details),
        "%s - Level %d %s",
        characterName,
        level,
        jobName
    );

    const std::string newDetails = details;
    const std::string newState = mapName;

    // Discord alleen aanspreken wanneer er werkelijk iets veranderde.
    if (newDetails == m_strLastDetails &&
        newState == m_strLastState)
    {
        return;
    }

    m_strLastDetails = newDetails;
    m_strLastState = newState;

    DiscordRichPresence presence;
    std::memset(&presence, 0, sizeof(presence));

    presence.details = m_strLastDetails.c_str();
    presence.state = m_strLastState.c_str();

    presence.largeImageKey = "lunarose";
    presence.largeImageText = "LunaROSE";

    presence.startTimestamp = m_llStartTimestamp;

    Discord_UpdatePresence(&presence);
}

void CDiscordPresence::SetCharacterSelect()
{
    if (!m_bInitialized)
        return;

    const std::string newDetails = "Playing LunaROSE";
    const std::string newState = "In character selection";

    if (newDetails == m_strLastDetails &&
        newState == m_strLastState)
    {
        return;
    }

    m_strLastDetails = newDetails;
    m_strLastState = newState;

    DiscordRichPresence presence;
    std::memset(&presence, 0, sizeof(presence));

    presence.details = m_strLastDetails.c_str();
    presence.state = m_strLastState.c_str();

    presence.largeImageKey = "lunarose";
    presence.largeImageText = "LunaROSE";

    presence.startTimestamp = m_llStartTimestamp;

    Discord_UpdatePresence(&presence);
}

void CDiscordPresence::Shutdown()
{
    if (!m_bInitialized)
        return;

    Discord_ClearPresence();
    Discord_Shutdown();

    m_strLastDetails.clear();
    m_strLastState.clear();

    m_bInitialized = false;
}