#pragma once

#include "AchievementManager.h"

#include <variant>

namespace achievements {

struct SessionOpened { SessionKind kind; int totalQuestions; };
struct RoundOpened { int round; };
struct RoundClosed { int round; };

using AchievementEvent = std::variant<SessionOpened, RoundOpened, AnswerEvent, RoundClosed, SessionEnd>;

// Stores input separately from the progress database so its locks and failures cannot erase pending events.
class AchievementStorage {
public:
    static constexpr int JournalLimit = 4096;

    AchievementStorage(std::string databasePath, std::string journalPath);

    void Enqueue(const std::string& sessionId, const AchievementEvent& event);
    std::optional<std::vector<std::string>> ProcessNext();
    std::vector<AchievementState> States() const;

private:
    sqlite3* Journal();
    std::vector<std::string> Process(const std::string& sessionId, const AchievementEvent& event);

    std::string databasePath;
    std::string journalPath;
    std::unique_ptr<sqlite3, int (*)(sqlite3*)> journal;
    std::unique_ptr<AchievementRepository> repository;
    std::unique_ptr<AchievementManager> manager;
    std::string activeSession;
    std::int64_t cursor = 0;
    std::int64_t pruneThrough = 0;
    std::int64_t recoverThrough = 0;
};

}
