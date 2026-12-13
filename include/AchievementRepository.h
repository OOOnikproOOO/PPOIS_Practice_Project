#pragma once

#include <functional>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include "AchievementProgress.h"

class Database;
struct sqlite3;

namespace achievements {

class AchievementStorageError : public std::runtime_error {
public:
    AchievementStorageError(int code, const std::string& message) : std::runtime_error(message), code(code) {}
    int Code() const { return code; }

private:
    int code;
};

struct AchievementCommit {
    StoredProgress progress;
    std::vector<std::string> newUnlocks;
};

class AchievementRepository {
public:
    using Evaluate = std::function<std::vector<std::string>(const StoredProgress&)>;

    explicit AchievementRepository(Database& database);
    explicit AchievementRepository(const std::string& path);
    StoredProgress Load() const;
    std::optional<AchievementCommit> Apply(const std::string& eventId, std::optional<int> correctTopic,
                                            const Evaluate& evaluate);

private:
    void Initialize(int busyTimeout);
    StoredProgress ReadProgress() const;
    std::unique_ptr<sqlite3, int (*)(sqlite3*)> connection;
    sqlite3* db;
};

}
