#include <gtest/gtest.h>

#include "AchievementStorage.h"
#include "BoardSession.h"
#include "Database.h"
#include "Game.h"
#include "TrainingSession.h"
#include "sqlite3.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <random>

namespace {

using namespace achievements;

class RecoveryFiles {
public:
    RecoveryFiles() {
        std::random_device random;
        const auto temporary = std::filesystem::temp_directory_path();
        do {
            directory = temporary / ("owngame-recovery-" + std::to_string(random()));
        } while (!std::filesystem::create_directory(directory));
    }

    ~RecoveryFiles() {
        std::error_code ignored;
        std::filesystem::remove_all(directory, ignored);
    }

    std::filesystem::path DatabaseFile() const { return directory / "achievements.db"; }
    std::string DatabasePath() const { return DatabaseFile().u8string(); }
    std::string JournalPath() const { return (directory / "pending.db").u8string(); }

private:
    std::filesystem::path directory;
};

class SqliteHandle {
public:
    explicit SqliteHandle(const std::string& path) {
        sqlite3* handle = nullptr;
        const int result = sqlite3_open_v2(path.c_str(), &handle, SQLITE_OPEN_READWRITE, nullptr);
        connection.reset(handle);
        if (result != SQLITE_OK) throw std::runtime_error(sqlite3_errmsg(handle));
    }

    void Execute(const char* sql) {
        ASSERT_EQ(sqlite3_exec(connection.get(), sql, nullptr, nullptr, nullptr), SQLITE_OK)
            << sqlite3_errmsg(connection.get());
    }

private:
    std::unique_ptr<sqlite3, decltype(&sqlite3_close)> connection{nullptr, sqlite3_close};
};

template<typename Operation>
int ErrorCode(Operation operation) {
    try {
        operation();
    } catch (const AchievementStorageError& error) {
        return error.Code() & 0xff;
    }
    ADD_FAILURE() << "Expected an SQLite failure";
    return SQLITE_OK;
}

AnswerEvent Correct(int serial, int topic = 1) {
    return {serial, topic, 0, -1, 500, 0, false, AnswerOutcome::Correct};
}

std::vector<std::string> Drain(AchievementStorage& storage) {
    std::vector<std::string> unlocked;
    while (auto result = storage.ProcessNext()) {
        unlocked.insert(unlocked.end(), result->begin(), result->end());
    }
    return unlocked;
}

AchievementState State(const AchievementStorage& storage, std::string_view id) {
    const auto states = storage.States();
    const auto found = std::find_if(states.begin(), states.end(), [&](const auto& state) {
        return state.definition.id == id;
    });
    if (found == states.end()) throw std::logic_error("Unknown achievement");
    return *found;
}

TEST(AchievementRecovery, CannotOpenPrimaryDatabaseThenReplaysJournalAfterRestart) {
    RecoveryFiles files;
    ASSERT_TRUE(std::filesystem::create_directory(files.DatabaseFile()));
    {
        AchievementStorage storage(files.DatabasePath(), files.JournalPath());
        EXPECT_EQ(ErrorCode([&] { storage.ProcessNext(); }), SQLITE_CANTOPEN);
        storage.Enqueue("session", SessionOpened{SessionKind::RandomTraining, 10});
        for (int serial = 1; serial <= 10; ++serial) storage.Enqueue("session", Correct(serial));
        auto conflictingReplay = Correct(10, 2);
        conflictingReplay.outcome = AnswerOutcome::Incorrect;
        storage.Enqueue("session", conflictingReplay);
        storage.Enqueue("session", SessionEnd::Finished);
        EXPECT_EQ(ErrorCode([&] { storage.ProcessNext(); }), SQLITE_CANTOPEN);
    }

    ASSERT_TRUE(std::filesystem::remove(files.DatabaseFile()));
    AchievementStorage recovered(files.DatabasePath(), files.JournalPath());
    const auto unlocked = Drain(recovered);
    EXPECT_EQ(unlocked, (std::vector<std::string>{"first_correct", "correct_streak_5", "correct_streak_10",
        "first_training", "perfect_training", "complete_random_training", "perfect_training_500"}));
    EXPECT_EQ(State(recovered, "correct_100").progress, 10);
    EXPECT_EQ(State(recovered, "correct_topics_20").progress, 1);
}

TEST(AchievementRecovery, WriterLockKeepsPendingAnswersAndRebuildsCommittedSessionPrefix) {
    RecoveryFiles files;
    std::optional<std::int64_t> date;
    {
        AchievementStorage storage(files.DatabasePath(), files.JournalPath());
        storage.Enqueue("session", SessionOpened{SessionKind::Training, 10});
        storage.Enqueue("session", Correct(1));
        ASSERT_EQ(Drain(storage), (std::vector<std::string>{"first_correct"}));
        date = State(storage, "first_correct").unlockedAtUtcMs;
        ASSERT_TRUE(date);

        SqliteHandle blocker(files.DatabasePath());
        ASSERT_NO_FATAL_FAILURE(blocker.Execute("BEGIN IMMEDIATE"));
        for (int serial = 2; serial <= 10; ++serial) storage.Enqueue("session", Correct(serial, 2));
        storage.Enqueue("session", SessionEnd::Finished);
        EXPECT_EQ(ErrorCode([&] { storage.ProcessNext(); }), SQLITE_BUSY);
        EXPECT_EQ(State(storage, "correct_100").progress, 1);
    }

    AchievementStorage recovered(files.DatabasePath(), files.JournalPath());
    const auto unlocked = Drain(recovered);
    EXPECT_EQ(unlocked, (std::vector<std::string>{"correct_streak_5", "correct_streak_10",
        "first_training", "perfect_training", "perfect_training_500"}));
    EXPECT_EQ(State(recovered, "correct_100").progress, 10);
    EXPECT_EQ(State(recovered, "first_correct").unlockedAtUtcMs, date);
}

TEST(AchievementRecovery, CommitLockRollsBackAndRetryProcessesSameEventOnce) {
    RecoveryFiles files;
    AchievementStorage storage(files.DatabasePath(), files.JournalPath());
    storage.Enqueue("session", SessionOpened{SessionKind::Training, 1});
    ASSERT_TRUE(Drain(storage).empty());
    SqliteHandle reader(files.DatabasePath());
    ASSERT_NO_FATAL_FAILURE(reader.Execute("BEGIN; SELECT * FROM achievement_totals"));
    storage.Enqueue("session", Correct(1, 3));
    storage.Enqueue("session", SessionEnd::Finished);

    EXPECT_EQ(ErrorCode([&] { storage.ProcessNext(); }), SQLITE_BUSY);
    EXPECT_EQ(State(storage, "correct_100").progress, 0);
    EXPECT_EQ(State(storage, "correct_topics_20").progress, 0);
    EXPECT_FALSE(State(storage, "first_correct").unlockedAtUtcMs);
    ASSERT_NO_FATAL_FAILURE(reader.Execute("ROLLBACK"));
    EXPECT_EQ(Drain(storage), (std::vector<std::string>{"first_correct", "first_training"}));
    EXPECT_EQ(State(storage, "correct_100").progress, 1);
    EXPECT_TRUE(Drain(storage).empty());
}

TEST(AchievementRecovery, ProcessStopsAfterCommitBeforeJournalCleanupThenRestarts) {
    RecoveryFiles files;
    std::optional<std::int64_t> date;
    {
        AchievementStorage storage(files.DatabasePath(), files.JournalPath());
        storage.Enqueue("session", SessionOpened{SessionKind::Training, 1});
        storage.Enqueue("session", Correct(1));
        storage.Enqueue("session", SessionEnd::Finished);
        ASSERT_EQ(storage.ProcessNext().value(), std::vector<std::string>{});
        ASSERT_EQ(storage.ProcessNext().value(), (std::vector<std::string>{"first_correct"}));
        ASSERT_EQ(storage.ProcessNext().value(), (std::vector<std::string>{"first_training"}));
        date = State(storage, "first_training").unlockedAtUtcMs;
    }
    AchievementStorage recovered(files.DatabasePath(), files.JournalPath());
    EXPECT_TRUE(Drain(recovered).empty());
    EXPECT_EQ(State(recovered, "correct_100").progress, 1);
    EXPECT_EQ(State(recovered, "first_training").unlockedAtUtcMs, date);
}

TEST(AchievementRecovery, UnfinishedSessionReplaysButDoesNotJoinNextSessionsStreak) {
    RecoveryFiles files;
    {
        AchievementStorage storage(files.DatabasePath(), files.JournalPath());
        storage.Enqueue("old", SessionOpened{SessionKind::Training, 8});
        for (int serial = 1; serial <= 4; ++serial) storage.Enqueue("old", Correct(serial));
        ASSERT_EQ(Drain(storage), (std::vector<std::string>{"first_correct"}));
        storage.Enqueue("old", Correct(5));
    }
    AchievementStorage recovered(files.DatabasePath(), files.JournalPath());
    recovered.Enqueue("new", SessionOpened{SessionKind::Training, 8});
    recovered.Enqueue("new", Correct(1));
    EXPECT_EQ(Drain(recovered), (std::vector<std::string>{"correct_streak_5"}));
    EXPECT_EQ(State(recovered, "correct_100").progress, 6);
    EXPECT_EQ(State(recovered, "correct_streak_10").progress, 1);
    EXPECT_FALSE(State(recovered, "first_training").unlockedAtUtcMs);
}

TEST(AchievementRecovery, InvalidPrimaryFileIsReportedAndEventsSurviveRepair) {
    RecoveryFiles files;
    const std::string invalid(1024, 'x');
    std::ofstream(files.DatabaseFile(), std::ios::binary) << invalid;
    AchievementStorage storage(files.DatabasePath(), files.JournalPath());
    storage.Enqueue("session", SessionOpened{SessionKind::Training, 1});
    storage.Enqueue("session", Correct(1));
    storage.Enqueue("session", SessionEnd::Finished);

    EXPECT_EQ(ErrorCode([&] { storage.ProcessNext(); }), SQLITE_NOTADB);
    {
        std::ifstream original(files.DatabaseFile(), std::ios::binary);
        const std::string contents((std::istreambuf_iterator<char>(original)), {});
        EXPECT_EQ(contents, invalid);
    }
    ASSERT_TRUE(std::filesystem::remove(files.DatabaseFile()));
    EXPECT_EQ(Drain(storage), (std::vector<std::string>{"first_correct", "first_training"}));
}

TEST(AchievementRecovery, WriteConstraintReplaysCommittedPrefixAfterConnectionReopens) {
    RecoveryFiles files;
    AchievementStorage storage(files.DatabasePath(), files.JournalPath());
    storage.Enqueue("session", SessionOpened{SessionKind::Training, 2});
    storage.Enqueue("session", Correct(1));
    ASSERT_EQ(Drain(storage), (std::vector<std::string>{"first_correct"}));
    SqliteHandle maintainer(files.DatabasePath());
    ASSERT_NO_FATAL_FAILURE(maintainer.Execute(
        "CREATE TRIGGER stop_answer BEFORE UPDATE ON achievement_totals "
        "BEGIN SELECT RAISE(ABORT, 'write rejected'); END"));
    storage.Enqueue("session", Correct(2, 2));
    storage.Enqueue("session", SessionEnd::Finished);
    EXPECT_EQ(ErrorCode([&] { storage.ProcessNext(); }), SQLITE_CONSTRAINT);
    ASSERT_NO_FATAL_FAILURE(maintainer.Execute("DROP TRIGGER stop_answer"));
    EXPECT_EQ(Drain(storage), (std::vector<std::string>{"first_training"}));
    EXPECT_EQ(State(storage, "correct_100").progress, 2);
    EXPECT_EQ(State(storage, "correct_topics_20").progress, 2);
}

TEST(AchievementRecovery, LockedJournalReportsThatItCouldNotAcceptTheEvent) {
    RecoveryFiles files;
    AchievementStorage storage(files.DatabasePath(), files.JournalPath());
    storage.Enqueue("session", SessionOpened{SessionKind::Training, 1});
    ASSERT_TRUE(Drain(storage).empty());
    SqliteHandle blocker(files.JournalPath());
    ASSERT_NO_FATAL_FAILURE(blocker.Execute("BEGIN IMMEDIATE"));
    EXPECT_EQ(ErrorCode([&] { storage.Enqueue("session", Correct(1)); }), SQLITE_BUSY);
    ASSERT_NO_FATAL_FAILURE(blocker.Execute("ROLLBACK"));

    EXPECT_TRUE(Drain(storage).empty());
    EXPECT_EQ(State(storage, "correct_100").progress, 0);
    storage.Enqueue("session", Correct(1));
    storage.Enqueue("session", SessionEnd::Finished);
    EXPECT_EQ(Drain(storage), (std::vector<std::string>{"first_correct", "first_training"}));
    EXPECT_EQ(State(storage, "correct_100").progress, 1);
}

TEST(AchievementRecovery, JournalLimitReportsRejectionKeepsExistingEventsAndReservesSessionEnd) {
    AchievementStorage storage(":memory:", ":memory:");
    const int answers = AchievementStorage::JournalLimit - 2;
    storage.Enqueue("full", SessionOpened{SessionKind::Training, answers});
    for (int serial = 1; serial <= answers; ++serial) storage.Enqueue("full", Correct(serial));
    EXPECT_NO_THROW(storage.Enqueue("full", Correct(answers)));
    EXPECT_THROW(storage.Enqueue("full", Correct(answers + 1)), std::overflow_error);
    EXPECT_NO_THROW(storage.Enqueue("full", SessionEnd::Finished));
    EXPECT_THROW(storage.Enqueue("next", SessionOpened{SessionKind::Training, 1}), std::overflow_error);
    int processed = 0;
    while (storage.ProcessNext()) ++processed;
    EXPECT_EQ(processed, AchievementStorage::JournalLimit);
    EXPECT_EQ(State(storage, "correct_1000").progress, 1000);
    EXPECT_TRUE(State(storage, "first_training").unlockedAtUtcMs);
    EXPECT_NO_THROW(storage.Enqueue("next", SessionOpened{SessionKind::Training, 1}));
    EXPECT_TRUE(Drain(storage).empty());
}

TEST(AchievementRecovery, AllAchievementsRemainReachableThroughJournalWithSeededQuestions) {
    Database content(":memory:");
    content.Initialize();
    DataManager<::Category> categories;
    DataManager<IQuestion> questions;
    content.LoadCategories(categories);
    content.LoadQuestions(questions);

    AchievementStorage storage(":memory:", ":memory:");
    BoardSession board(426);
    for (const bool skipGame : {true, false}) {
        const std::string id = skipGame ? "skip-board" : "scored-game";
        Game game;
        board.Reset(categories.GetAll(), questions.GetAll());
        storage.Enqueue(id, SessionOpened{SessionKind::Classic, 0});
        int serial = 0;
        ASSERT_TRUE(board.HasNextBoard());
        while (board.NextBoard()) {
            const int round = board.GetRound();
            storage.Enqueue(id, RoundOpened{round});
            std::vector<int> order;
            if (!skipGame && round == 1) {
                for (int cell = 4; cell < BoardCells; cell += QuestionsPerTopic) order.push_back(cell);
            }
            const auto initialWrong = order.size();
            for (int cell = 0; cell < BoardCells; ++cell) {
                if (initialWrong == 0 || cell % QuestionsPerTopic != QuestionsPerTopic - 1) {
                    order.push_back(cell);
                }
            }
            for (std::size_t index = 0; index < order.size(); ++index) {
                const int cell = order[index];
                const auto question = board.Select(cell, HighestCost);
                auto outcome = AnswerOutcome::Skipped;
                if (!skipGame) {
                    const auto response = index < initialWrong ? std::string{} : question->GetPrimaryAnswer();
                    const bool correct = game.AnswerQuestion(question, response);
                    outcome = correct ? AnswerOutcome::Correct : AnswerOutcome::Incorrect;
                }
                storage.Enqueue(id, AnswerEvent{++serial, question->GetCategoryId(), round, cell,
                    question->GetCost(), game.GetSession().GetScore(),
                    dynamic_cast<const CatQuestion*>(question.get()) != nullptr, outcome});
            }
            ASSERT_TRUE(board.IsComplete());
            storage.Enqueue(id, RoundClosed{round});
            if (skipGame) break;
        }
        storage.Enqueue(id, SessionEnd::Finished);
        Drain(storage);
    }

    const auto runTraining = [&](const std::string& id, SessionKind kind, TrainingSession& training,
                                 bool wrongFirst) {
        storage.Enqueue(id, SessionOpened{kind, training.GetQuestionCount()});
        int serial = 0;
        while (!training.IsFinished()) {
            const auto question = training.GetCurrentQuestion();
            const auto response = wrongFirst && serial == 0 ? std::string{} : question->GetPrimaryAnswer();
            const bool correct = training.SubmitAnswer(response);
            storage.Enqueue(id, AnswerEvent{++serial, question->GetCategoryId(), 0, -1,
                question->GetCost(), 0, false, correct ? AnswerOutcome::Correct : AnswerOutcome::Incorrect});
        }
        storage.Enqueue(id, SessionEnd::Finished);
        Drain(storage);
    };

    TrainingSession training;
    TrainingSettings settings;
    settings.min_cost = settings.max_cost = HighestCost;
    settings.question_count = 10;
    training.Generate(questions.GetAll(), settings);
    runTraining("random", SessionKind::RandomTraining, training, false);

    settings.category_ids = {1};
    settings.min_cost = 100;
    settings.question_count = 1;
    training.Generate(questions.GetAll(), settings);
    runTraining("setup-review", SessionKind::Training, training, true);
    auto review = training.CreateMistakesReview();
    runTraining("review", SessionKind::MistakesReview, review, false);

    settings.category_ids = {1, 2, 3, 4, 5};
    settings.question_count = 25;
    for (int session = 0; session < 50 && !State(storage, "correct_1000").unlockedAtUtcMs; ++session) {
        training.Generate(questions.GetAll(), settings);
        runTraining("practice-" + std::to_string(session), SessionKind::Training, training, false);
    }

    const auto states = storage.States();
    ASSERT_EQ(states.size(), 26u);
    for (const auto& state : states) {
        EXPECT_TRUE(state.unlockedAtUtcMs) << state.definition.id;
    }
}

}
