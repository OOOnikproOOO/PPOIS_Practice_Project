#include "AchievementStorage.h"
#include "AchievementSqlite.h"

#include <filesystem>
#include <utility>

namespace achievements {
namespace {

using sqlite::Statement;

// These numbers are part of the journal's on-disk format.
enum class Type { OpenSession = 1, OpenRound = 2, Answer = 3, CloseRound = 4, CloseSession = 5 };

struct EventKey {
    Type type;
    int number = 0;
};

EventKey Key(const AchievementEvent& event) {
    if (std::get_if<SessionOpened>(&event)) return {Type::OpenSession};
    if (const auto* round = std::get_if<RoundOpened>(&event)) return {Type::OpenRound, round->round};
    if (const auto* answer = std::get_if<AnswerEvent>(&event)) return {Type::Answer, answer->serial};
    if (const auto* round = std::get_if<RoundClosed>(&event)) return {Type::CloseRound, round->round};
    return {Type::CloseSession};
}

void BindEvent(Statement& insert, const AchievementEvent& event) {
    if (const auto* start = std::get_if<SessionOpened>(&event)) {
        insert.Bind(4, static_cast<int>(start->kind));
        insert.Bind(5, start->totalQuestions);
    } else if (const auto* answer = std::get_if<AnswerEvent>(&event)) {
        insert.Bind(6, answer->categoryId);
        insert.Bind(7, answer->round);
        insert.Bind(8, answer->cell);
        insert.Bind(9, answer->cost);
        insert.Bind(10, answer->score);
        insert.Bind(11, answer->special);
        insert.Bind(12, static_cast<int>(answer->outcome));
    } else if (const auto* end = std::get_if<SessionEnd>(&event)) {
        insert.Bind(13, static_cast<int>(*end));
    }
}

AchievementEvent ReadEvent(const Statement& row) {
    const int key = static_cast<int>(row.Integer(3));
    switch (static_cast<Type>(row.Integer(2))) {
    case Type::OpenSession:
        return SessionOpened{static_cast<SessionKind>(row.Integer(4)), static_cast<int>(row.Integer(5))};
    case Type::OpenRound:
        return RoundOpened{key};
    case Type::Answer:
        return AnswerEvent{key, static_cast<int>(row.Integer(6)), static_cast<int>(row.Integer(7)),
                           static_cast<int>(row.Integer(8)), static_cast<int>(row.Integer(9)),
                           static_cast<int>(row.Integer(10)), row.Integer(11) != 0,
                           static_cast<AnswerOutcome>(row.Integer(12))};
    case Type::CloseRound:
        return RoundClosed{key};
    case Type::CloseSession:
        return static_cast<SessionEnd>(row.Integer(13));
    }
    throw AchievementStorageError(SQLITE_CORRUPT, "Неизвестный тип события в журнале достижений");
}

}

AchievementStorage::AchievementStorage(std::string databasePath, std::string journalPath)
    : databasePath(std::move(databasePath)), journalPath(std::move(journalPath)),
      journal(nullptr, sqlite3_close) {}

sqlite3* AchievementStorage::Journal() {
    if (journal) return journal.get();
    if (journalPath.empty() || (journalPath == databasePath && journalPath != ":memory:")) {
        throw AchievementStorageError(SQLITE_CANTOPEN, "Не задан отдельный путь для журнала достижений");
    }

    const auto parent = std::filesystem::u8path(journalPath).parent_path();
    if (!parent.empty()) {
        std::error_code error;
        std::filesystem::create_directories(parent, error);
        if (error) throw AchievementStorageError(SQLITE_CANTOPEN, "Не удалось создать каталог журнала достижений");
    }
    auto connection = sqlite::Open(journalPath);
    sqlite::Execute(connection.get(), R"(
        PRAGMA synchronous = FULL;
        CREATE TABLE IF NOT EXISTS achievement_journal_v1 (
            sequence INTEGER PRIMARY KEY AUTOINCREMENT,
            session_id TEXT NOT NULL CHECK (length(session_id) BETWEEN 1 AND 64),
            event_type INTEGER NOT NULL CHECK (event_type BETWEEN 1 AND 5),
            event_key INTEGER NOT NULL,
            session_kind INTEGER, total_questions INTEGER,
            category_id INTEGER, round_no INTEGER, cell INTEGER, cost INTEGER,
            score INTEGER, special INTEGER, outcome INTEGER, end_reason INTEGER,
            UNIQUE(session_id, event_type, event_key)
        );
    )");
    {
        Statement last(connection.get(), "SELECT COALESCE(MAX(sequence), 0) FROM achievement_journal_v1");
        last.Step();
        recoverThrough = last.Integer(0);
    }
    journal = std::move(connection);
    return journal.get();
}

void AchievementStorage::Enqueue(const std::string& sessionId, const AchievementEvent& event) {
    auto* db = Journal();
    const auto key = Key(event);
    Statement insert(db, R"(
        INSERT INTO achievement_journal_v1
            (session_id, event_type, event_key, session_kind, total_questions, category_id,
             round_no, cell, cost, score, special, outcome, end_reason)
        SELECT ?1, ?2, ?3, ?4, ?5, ?6, ?7, ?8, ?9, ?10, ?11, ?12, ?13
        WHERE (SELECT COUNT(*) FROM achievement_journal_v1) < ?14
        ON CONFLICT(session_id, event_type, event_key) DO NOTHING
    )");
    insert.Bind(1, sessionId);
    insert.Bind(2, static_cast<int>(key.type));
    insert.Bind(3, key.number);
    BindEvent(insert, event);
    // Leave room to close or abandon the current session when backlogged.
    insert.Bind(14, key.type == Type::CloseSession ? JournalLimit : JournalLimit - 1);
    insert.Step();
    if (sqlite3_changes(db) != 0) return;

    Statement duplicate(db, R"(
        SELECT 1 FROM achievement_journal_v1 WHERE session_id = ? AND event_type = ? AND event_key = ?
    )");
    duplicate.Bind(1, sessionId);
    duplicate.Bind(2, static_cast<int>(key.type));
    duplicate.Bind(3, key.number);
    if (!duplicate.Step()) throw std::overflow_error("Журнал достижений заполнен");
}

std::vector<std::string> AchievementStorage::Process(const std::string& sessionId, const AchievementEvent& event) {
    if (const auto* start = std::get_if<SessionOpened>(&event)) {
        manager->BeginSession({sessionId, start->kind, start->totalQuestions});
        if (!activeSession.empty()) pruneThrough = cursor;
        activeSession = sessionId;
    } else if (const auto* round = std::get_if<RoundOpened>(&event)) {
        manager->BeginRound(sessionId, round->round);
    } else if (const auto* answer = std::get_if<AnswerEvent>(&event)) {
        return manager->RecordAnswer(sessionId, *answer, true);
    } else if (const auto* round = std::get_if<RoundClosed>(&event)) {
        manager->FinishRound(sessionId, round->round);
    } else {
        auto unlocked = manager->EndSession(sessionId, std::get<SessionEnd>(event));
        if (activeSession == sessionId) activeSession.clear();
        return unlocked;
    }
    return {};
}

std::optional<std::vector<std::string>> AchievementStorage::ProcessNext() {
    auto* db = Journal();
    if (pruneThrough != 0) {
        Statement remove(db, "DELETE FROM achievement_journal_v1 WHERE sequence <= ?");
        remove.Bind(1, pruneThrough);
        remove.Step();
        pruneThrough = 0;
    }

    // Release the journal read lock before opening or writing to the progress database.
    std::int64_t sequence = 0;
    std::string sessionId;
    AchievementEvent event;
    {
        Statement next(db, R"(
            SELECT sequence, session_id, event_type, event_key, session_kind, total_questions, category_id,
                   round_no, cell, cost, score, special, outcome, end_reason
            FROM achievement_journal_v1 WHERE sequence > ? ORDER BY sequence LIMIT 1
        )");
        next.Bind(1, cursor);
        if (next.Step()) {
            sequence = next.Integer(0);
            sessionId = next.Text(1);
            event = ReadEvent(next);
        }
    }

    try {
        if (!manager) {
            if (databasePath.empty()) {
                throw AchievementStorageError(SQLITE_CANTOPEN, "Не задан путь к базе достижений");
            }
            auto connection = std::make_unique<AchievementRepository>(databasePath);
            manager = std::make_unique<AchievementManager>(*connection);
            repository = std::move(connection);
        }
        if (sequence == 0) return std::nullopt;
        auto unlocked = Process(sessionId, event);
        cursor = sequence;
        if (sequence == recoverThrough && !activeSession.empty()) {
            manager->EndSession(activeSession, SessionEnd::Abandoned);
            activeSession.clear();
        }
        if (activeSession.empty()) pruneThrough = cursor;
        return unlocked;
    } catch (const AchievementStorageError& error) {
        const int code = error.Code() & 0xff;
        if (code != SQLITE_BUSY && code != SQLITE_LOCKED) {
            manager.reset();
            repository.reset();
            activeSession.clear();
            cursor = 0;
        }
        throw;
    }
}

std::vector<AchievementState> AchievementStorage::States() const {
    return manager ? manager->States() : AchievementRules::States({}, nullptr);
}

}
