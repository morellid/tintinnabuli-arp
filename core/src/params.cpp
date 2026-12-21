#include "tinti/params.h"

namespace tinti {

Param paramFromId(std::string_view id) {
    for (std::size_t i = 0; i < kParams.size(); ++i)
        if (kParams[i].id == id) return static_cast<Param>(i);
    return Param::Count;
}

double divisionBeats(int choice) {
    // Same order as the "division" choices.
    static constexpr double kBeats[] = {2.0, 1.0, 0.5, 1.0 / 3.0, 0.25, 1.0 / 6.0, 0.125, 2.0 / 3.0};
    if (choice < 0 || choice >= static_cast<int>(sizeof(kBeats) / sizeof(kBeats[0]))) return 0.5;
    return kBeats[choice];
}

} // namespace tinti
