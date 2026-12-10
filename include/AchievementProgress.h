#pragma once

#include <cstdint>
#include <map>
#include <set>
#include <string>

#include "AchievementEvent.h"

namespace achievements {

inline constexpr int BoardCells = 30;
inline constexpr int QuestionsPerTopic = 5;
inline constexpr int SpecialsPerRound = 3;
inline constexpr int HighestCost = 500;
inline constexpr int MinimumPerfectTrainingLength = 10;

struct StoredProgress {
    std::int64_t correctAnswers = 0;
    std::set<int> correctTopics;
    std::map<std::string, std::int64_t, std::less<>> unlocks;
};

struct RoundProgress {
    int number = 0;
    std::set<int> resolvedCells;
    std::map<int, int> correctByTopic;
    int correct = 0;
    int correctSpecials = 0;
    bool finished = false;
};

struct SessionProgress {
    SessionStart start;
    RoundProgress round;
    int correctStreak = 0;
    int wrongStreak = 0;
    int score = 0;
    bool wasNegative = false;
    bool correctSpecial = false;
    bool correctSpecialAtHighestCost = false;
    int trainingResolved = 0;
    int trainingCorrect = 0;
    bool trainingAllHighestCost = true;
    bool completed = false;

    bool IsClassic() const { return start.kind == SessionKind::Classic; }
};

}
