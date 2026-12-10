#pragma once

#include <string>
#include <vector>

#include "Achievement.h"
#include "AchievementProgress.h"

namespace achievements {

class AchievementRules {
public:
    static std::vector<std::string> NewUnlocks(const StoredProgress& stored,
                                                const SessionProgress& session);
    static std::vector<AchievementState> States(const StoredProgress& stored,
                                                 const SessionProgress* session);
};

}
