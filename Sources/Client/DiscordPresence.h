#pragma once

#include <string>

class CDiscordPresence
{
public:
    static void Initialize();
    static void Update();
    static void SetCharacterSelect();
    static void Shutdown();

private:
    static void UpdateInGame();

    static bool m_bInitialized;
    static long long m_llStartTimestamp;

    static std::string m_strLastDetails;
    static std::string m_strLastState;
};