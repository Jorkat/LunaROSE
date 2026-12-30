#pragma once
#include <mutex>
// Serialize the dedicated donation connection with ordinary avatar saves and
// the mall worker, which can mutate inventory outside the zone thread.
inline std::mutex& ClanDonationSaveLock(){static std::mutex lock;return lock;}
