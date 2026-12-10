#include "AchievementRepository.h"

#include "AchievementSqlite.h"
#include "Database.h"
#include <chrono>
#include <utility>

namespace achievements {
using sqlite::Execute;
using sqlite::Statement;
using sqlite::Transaction;

namespace {

std::int64_t NowUtcMs() {
    using namespace std::chrono;
    return duration_cast<milliseconds>(system_clock::now().time_since_epoch()).count();
}

}

AchievementRepository::AchievementRepository(Database& database)
    : connection(nullptr, sqlite3_close), db(database.db) {
    Initialize(100);
}

AchievementRepository::AchievementRepository(const std::string& path)
    : connection(sqlite::Open(path)), db(connection.get()) {
    Initialize(0);
}

void AchievementRepository::Initialize(int busyTimeout) {
    const int result = sqlite3_busy_timeout(db, busyTimeout);
    if (result != SQLITE_OK) sqlite::Fail(db, result);
    Transaction transaction(db, "BEGIN IMMEDIATE");
    Execute(db, R"(
        CREATE TABLE IF NOT EXISTS achievement_unlocks (
            id TEXT PRIMARY KEY NOT NULL,
            unlocked_at_utc_ms INTEGER NOT NULL
        );
        CREATE TABLE IF NOT EXISTS achievement_totals (
            id INTEGER PRIMARY KEY CHECK (id = 1),
            correct_answers INTEGER NOT NULL CHECK (correct_answers >= 0)
        );
        CREATE TABLE IF NOT EXISTS achievement_correct_topics (
            category_id INTEGER PRIMARY KEY
        );
        CREATE TABLE IF NOT EXISTS achievement_processed_events (
            id TEXT PRIMARY KEY NOT NULL
        );
        INSERT INTO achievement_totals (id, correct_answers) VALUES (1, 0)
            ON CONFLICT(id) DO NOTHING;
    )");
    transaction.Commit();
}

StoredProgress AchievementRepository::ReadProgress() const {
    StoredProgress progress;
    Statement totals(db, "SELECT correct_answers FROM achievement_totals WHERE id = 1");
    if (!totals.Step()) throw AchievementStorageError(SQLITE_CORRUPT, "Отсутствует строка счётчиков достижений");
    progress.correctAnswers = totals.Integer(0);

    Statement topics(db, "SELECT category_id FROM achievement_correct_topics");
    while (topics.Step()) progress.correctTopics.insert(static_cast<int>(topics.Integer(0)));

    Statement unlocks(db, "SELECT id, unlocked_at_utc_ms FROM achievement_unlocks");
    while (unlocks.Step()) progress.unlocks.emplace(unlocks.Text(0), unlocks.Integer(1));
    return progress;
}

StoredProgress AchievementRepository::Load() const {
    Transaction transaction(db, "BEGIN");
    auto progress = ReadProgress();
    transaction.Commit();
    return progress;
}

std::optional<AchievementCommit> AchievementRepository::Apply(const std::string& eventId,
                                                              std::optional<int> correctTopic,
                                                              const Evaluate& evaluate) {
    Transaction transaction(db, "BEGIN IMMEDIATE");
    Statement event(db, "INSERT INTO achievement_processed_events (id) VALUES (?) ON CONFLICT(id) DO NOTHING");
    event.Bind(1, eventId);
    event.Step();
    if (sqlite3_changes(db) == 0) return std::nullopt;

    if (correctTopic) {
        Execute(db, "UPDATE achievement_totals SET correct_answers = correct_answers + 1 WHERE id = 1");
        Statement topic(db, "INSERT INTO achievement_correct_topics (category_id) VALUES (?) ON CONFLICT(category_id) DO NOTHING");
        topic.Bind(1, *correctTopic);
        topic.Step();
    }

    auto progress = ReadProgress();
    auto newUnlocks = evaluate(progress);
    if (!newUnlocks.empty()) {
        const auto timestamp = NowUtcMs();
        for (const auto& id : newUnlocks) {
            Statement unlock(db, "INSERT INTO achievement_unlocks (id, unlocked_at_utc_ms) VALUES (?, ?)");
            unlock.Bind(1, id);
            unlock.Bind(2, timestamp);
            unlock.Step();
            progress.unlocks.emplace(id, timestamp);
        }
    }
    transaction.Commit();
    return AchievementCommit{std::move(progress), std::move(newUnlocks)};
}

}
