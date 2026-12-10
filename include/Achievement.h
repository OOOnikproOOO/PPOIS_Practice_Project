#pragma once

#include <cstdint>
#include <optional>
#include <string_view>

namespace achievements {

enum class Category { Basic, Mastery, GameSituations, Training, Extra };
enum class Difficulty { Easy, Medium, Hard };

struct Achievement {
    std::string_view id;
    std::string_view name;
    std::string_view description;
    Category category;
    Difficulty difficulty;
    std::int64_t target;
};

struct AchievementState {
    Achievement definition;
    std::int64_t progress;
    std::optional<std::int64_t> unlockedAtUtcMs;
};

}
