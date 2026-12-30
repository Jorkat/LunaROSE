#pragma once
#include <cstdint>

namespace LunaClanContribution
{
    // WSV_CLAN_COMMAND result, using the existing tag_CLAN_MEMBER + name layout.
    constexpr unsigned char MemberPoints = 0x76;

    // The existing gsv_ADJ_CLAN_VAR union has 64 bits. For a score request,
    // the low 32 bits are the signed delta and the high 32 bits the actor DB ID.
    // The packet size and the legacy low word are unchanged.
    inline std::int64_t ScoreRequest(int delta, std::uint32_t actor)
    {
        return (static_cast<std::int64_t>((actor <= 0x7fffffffu ? actor : 0u)) << 32)
            | static_cast<std::uint32_t>(delta);
    }
    inline std::uint32_t Actor(std::int64_t value)
    {
        return static_cast<std::uint32_t>(static_cast<std::uint64_t>(value) >> 32);
    }
}
