#include <gtest/gtest.h>

#include <algorithm>
#include <filesystem>
#include <memory>
#include <random>
#include <stdexcept>

#include "AchievementManager.h"
#include "Database.h"

namespace {

using namespace achievements;

AchievementState State(const AchievementManager& manager, std::string_view id) {
    const auto states = manager.States();
    const auto found = std::find_if(states.begin(), states.end(), [&](const auto& state) {
        return state.definition.id == id;
    });
    if (found == states.end()) throw std::logic_error("Unknown achievement");
    return *found;
}

bool Unlocked(const AchievementManager& manager, std::string_view id) {
    return State(manager, id).unlockedAtUtcMs.has_value();
}

class AchievementTest : public testing::Test {
protected:
    Database db{":memory:"};
    AchievementRepository repository{db};
    AchievementManager manager{repository};
    std::string id;
    int number = 0, serial = 0, round = 0, score = 0;

    void Start(SessionKind kind, int total = 0) {
        id = "session-" + std::to_string(++number);
        serial = round = score = 0;
        manager.BeginSession({id, kind, total});
        if (kind == SessionKind::Classic) NextRound();
    }

    void NextRound() { manager.BeginRound(id, ++round); }

    std::vector<std::string> TrainingAnswer(AnswerOutcome outcome, int topic = 1, int cost = 500) {
        return manager.RecordAnswer(id, {++serial, topic, 0, -1, cost, 0, false, outcome});
    }

    std::vector<std::string> ClassicAnswer(int cell, AnswerOutcome outcome, int cost = 0,
                                          bool special = false, int topic = 0) {
        if (cost == 0) cost = (cell % QuestionsPerTopic + 1) * 100;
        if (topic == 0) topic = (round - 1) * 9 + cell / QuestionsPerTopic + 1;
        if (outcome == AnswerOutcome::Correct) score += cost;
        if (outcome == AnswerOutcome::Incorrect) score -= cost;
        return manager.RecordAnswer(id, {++serial, topic, round, cell, cost, score, special, outcome});
    }

    std::vector<std::string> End(SessionEnd end = SessionEnd::Finished) { return manager.EndSession(id, end); }
    bool Has(std::string_view id) const { return Unlocked(manager, id); }
    std::int64_t Progress(std::string_view id) const { return State(manager, id).progress; }

    void FillBoard(AnswerOutcome outcome) {
        for (int cell = 0; cell < BoardCells; ++cell) {
            const bool special = cell >= BoardCells - SpecialsPerRound;
            const int topic = special ? (round - 1) * 9 + 7 + cell - (BoardCells - SpecialsPerRound) : 0;
            ClassicAnswer(cell, outcome, special ? HighestCost : 0, special, topic);
        }
        manager.FinishRound(id, round);
    }
};

TEST_F(AchievementTest, CatalogHasExactlyTwentySixUniqueStableIdsAndLocalizedFields) {
    const auto states = manager.States();
    ASSERT_EQ(states.size(), 26u);
    std::set<std::string_view> ids;
    std::set<achievements::Category> categories;
    std::set<Difficulty> difficulties;
    for (const auto& state : states) {
        EXPECT_TRUE(ids.insert(state.definition.id).second);
        EXPECT_FALSE(state.definition.name.empty());
        EXPECT_FALSE(state.definition.description.empty());
        EXPECT_GT(state.definition.target, 0);
        EXPECT_EQ(state.progress, 0);
        EXPECT_FALSE(state.unlockedAtUtcMs);
        categories.insert(state.definition.category);
        difficulties.insert(state.definition.difficulty);
    }
    EXPECT_EQ(categories.size(), 5u);
    EXPECT_EQ(difficulties.size(), 3u);
}

TEST_F(AchievementTest, OnlyCompletedSessionsUnlockCompletionConditions) {
    Start(SessionKind::Classic);
    EXPECT_FALSE(Has("first_game"));
    End(SessionEnd::Abandoned);
    EXPECT_FALSE(Has("first_game"));
    Start(SessionKind::Classic);
    EXPECT_EQ(End(), (std::vector<std::string>{"first_game"}));
    const auto timestamp = State(manager, "first_game").unlockedAtUtcMs;
    EXPECT_TRUE(End().empty());
    Start(SessionKind::Classic);
    EXPECT_TRUE(End().empty());
    EXPECT_EQ(State(manager, "first_game").unlockedAtUtcMs, timestamp);

    Start(SessionKind::RandomTraining, 10);
    for (int i = 0; i < 9; ++i) TrainingAnswer(AnswerOutcome::Correct);
    End();
    EXPECT_FALSE(Has("first_training"));
    EXPECT_FALSE(Has("complete_random_training"));
    EXPECT_FALSE(Has("perfect_training"));
    EXPECT_FALSE(Has("perfect_training_500"));
    EXPECT_EQ(Progress("correct_100"), 9);

    Start(SessionKind::RandomTraining, 1);
    TrainingAnswer(AnswerOutcome::Correct);
    End(SessionEnd::Abandoned);
    EXPECT_FALSE(Has("complete_random_training"));
    Start(SessionKind::Training, 1);
    TrainingAnswer(AnswerOutcome::Incorrect);
    End();
    EXPECT_TRUE(Has("first_training"));
    EXPECT_FALSE(Has("complete_random_training"));

    Start(SessionKind::RandomTraining, 1);
    TrainingAnswer(AnswerOutcome::Skipped);
    EXPECT_FALSE(Has("complete_random_training"));
    EXPECT_EQ(End(), (std::vector<std::string>{"complete_random_training"}));
}

TEST_F(AchievementTest, PerfectTrainingAndHardcoreUseEntireTrainingAndActualCost) {
    Start(SessionKind::Training, 9);
    for (int i = 0; i < 9; ++i) TrainingAnswer(AnswerOutcome::Correct);
    End();
    EXPECT_FALSE(Has("perfect_training"));
    EXPECT_FALSE(Has("perfect_training_500"));

    Start(SessionKind::Training, 11);
    for (int i = 0; i < 11; ++i) TrainingAnswer(i == 0 ? AnswerOutcome::Skipped : AnswerOutcome::Correct);
    End();
    EXPECT_FALSE(Has("perfect_training"));
    EXPECT_FALSE(Has("perfect_training_500"));

    Start(SessionKind::Training, 10);
    for (int i = 0; i < 10; ++i) TrainingAnswer(AnswerOutcome::Correct, 1, i == 0 ? 400 : 500);
    EXPECT_FALSE(Has("perfect_training"));
    End();
    EXPECT_TRUE(Has("perfect_training"));
    EXPECT_FALSE(Has("perfect_training_500"));

    Start(SessionKind::Training, 10);
    for (int i = 0; i < 10; ++i) TrainingAnswer(AnswerOutcome::Correct);
    EXPECT_FALSE(Has("perfect_training_500"));
    EXPECT_EQ(End(), (std::vector<std::string>{"perfect_training_500"}));
}

TEST_F(AchievementTest, MistakesReviewMustFinishAndEveryAnswerMustBeCorrectForPerfectReview) {
    Start(SessionKind::Training, 1);
    TrainingAnswer(AnswerOutcome::Correct);
    End();
    Start(SessionKind::MistakesReview, 2);
    TrainingAnswer(AnswerOutcome::Correct);
    End();
    EXPECT_FALSE(Has("complete_review"));
    EXPECT_FALSE(Has("perfect_review"));

    Start(SessionKind::MistakesReview, 2);
    TrainingAnswer(AnswerOutcome::Correct);
    TrainingAnswer(AnswerOutcome::Incorrect);
    EXPECT_FALSE(Has("complete_review"));
    EXPECT_EQ(End(), (std::vector<std::string>{"complete_review"}));
    EXPECT_FALSE(Has("perfect_review"));

    Start(SessionKind::MistakesReview, 1);
    TrainingAnswer(AnswerOutcome::Correct);
    EXPECT_FALSE(Has("perfect_review"));
    EXPECT_EQ(End(), (std::vector<std::string>{"perfect_review"}));
}

TEST_F(AchievementTest, CorrectAnswerThresholdsAndUniqueThemesCountAcrossSessions) {
    for (int count = 1; count <= 1000; ++count) {
        if ((count - 1) % 25 == 0) Start(SessionKind::Training, 25);
        const int topic = count <= 25 ? std::min(count, 19) : 20;
        TrainingAnswer(AnswerOutcome::Correct, topic);
        if (count % 25 == 0) End();
        EXPECT_TRUE(Has("first_correct"));
        EXPECT_EQ(Has("correct_100"), count >= 100);
        EXPECT_EQ(Has("correct_500"), count >= 500);
        EXPECT_EQ(Has("correct_1000"), count >= 1000);
        EXPECT_EQ(Has("correct_topics_20"), count >= 26);
    }
    EXPECT_EQ(repository.Load().correctAnswers, 1000);
    EXPECT_EQ(repository.Load().correctTopics.size(), 20u);
}

TEST_F(AchievementTest, StreaksResetOnDifferentOutcomeOrSessionAndTrainingRevealIsAnError) {
    Start(SessionKind::Classic);
    for (int cell = 0; cell < 4; ++cell) ClassicAnswer(cell, AnswerOutcome::Correct);
    EXPECT_EQ(Progress("correct_streak_5"), 4);
    ClassicAnswer(4, AnswerOutcome::Skipped);
    EXPECT_EQ(Progress("correct_streak_5"), 0);
    for (int cell = 5; cell < 9; ++cell) ClassicAnswer(cell, AnswerOutcome::Incorrect);
    ClassicAnswer(9, AnswerOutcome::Skipped);
    EXPECT_FALSE(Has("wrong_streak_5"));
    EXPECT_EQ(Progress("wrong_streak_5"), 0);
    for (int cell = 10; cell < 14; ++cell) ClassicAnswer(cell, AnswerOutcome::Correct);
    End();

    Start(SessionKind::Training, 15);
    auto grants = TrainingAnswer(AnswerOutcome::Correct);
    EXPECT_TRUE(grants.empty());
    EXPECT_EQ(Progress("correct_streak_5"), 1);
    for (int i = 0; i < 3; ++i) TrainingAnswer(AnswerOutcome::Correct);
    EXPECT_FALSE(Has("correct_streak_5"));
    EXPECT_EQ(TrainingAnswer(AnswerOutcome::Correct), (std::vector<std::string>{"correct_streak_5"}));
    for (int i = 0; i < 4; ++i) TrainingAnswer(AnswerOutcome::Correct);
    EXPECT_FALSE(Has("correct_streak_10"));
    EXPECT_EQ(TrainingAnswer(AnswerOutcome::Correct), (std::vector<std::string>{"correct_streak_10"}));
    for (int i = 0; i < 4; ++i) TrainingAnswer(AnswerOutcome::Incorrect);
    EXPECT_FALSE(Has("wrong_streak_5"));
    EXPECT_EQ(TrainingAnswer(AnswerOutcome::Skipped), (std::vector<std::string>{"wrong_streak_5"}));
}

TEST_F(AchievementTest, TopicNeedsFiveActualQuestionsAndSpecialsUseOneRoundAndSelectedStake) {
    Start(SessionKind::Classic);
    for (int cell = 0; cell < 4; ++cell) ClassicAnswer(cell, AnswerOutcome::Correct);
    EXPECT_EQ(Progress("perfect_topic"), 4);
    const auto firstCat = ClassicAnswer(4, AnswerOutcome::Correct, 100, true, 7);
    EXPECT_EQ(firstCat, (std::vector<std::string>{"correct_streak_5", "first_cat_correct"}));
    EXPECT_FALSE(Has("perfect_topic"));
    EXPECT_FALSE(Has("cat_500_correct"));
    ClassicAnswer(6, AnswerOutcome::Correct, 500, true, 8);
    EXPECT_TRUE(Has("cat_500_correct"));
    ClassicAnswer(7, AnswerOutcome::Incorrect, 500, true, 9);
    EXPECT_FALSE(Has("all_cats_correct"));
    for (int cell = 10; cell < 30; ++cell) ClassicAnswer(cell, AnswerOutcome::Skipped);
    for (const int cell : {5, 8, 9}) ClassicAnswer(cell, AnswerOutcome::Skipped);
    manager.FinishRound(id, round);
    NextRound();
    EXPECT_EQ(Progress("perfect_topic"), 0);
    EXPECT_EQ(Progress("all_cats_correct"), 0);
    ClassicAnswer(6, AnswerOutcome::Correct, 100, true, 16);
    EXPECT_FALSE(Has("all_cats_correct"));
    ClassicAnswer(7, AnswerOutcome::Correct, 100, true, 17);
    ClassicAnswer(8, AnswerOutcome::Correct, 100, true, 18);
    EXPECT_TRUE(Has("all_cats_correct"));
    for (int cell = 0; cell < 4; ++cell) ClassicAnswer(cell, AnswerOutcome::Correct);
    EXPECT_FALSE(Has("perfect_topic"));
    ClassicAnswer(4, AnswerOutcome::Correct);
    EXPECT_TRUE(Has("perfect_topic"));
}

TEST_F(AchievementTest, RoundTransitionKeepsStreakButClearsFieldProgress) {
    Start(SessionKind::Classic);
    for (int cell = 0; cell < 26; ++cell) ClassicAnswer(cell, AnswerOutcome::Skipped);
    for (int cell = 26; cell < 30; ++cell) ClassicAnswer(cell, AnswerOutcome::Correct);
    manager.FinishRound(id, round);
    EXPECT_TRUE(Has("complete_board"));
    EXPECT_FALSE(Has("board_no_correct"));
    NextRound();
    EXPECT_EQ(Progress("board_no_correct"), 0);
    EXPECT_EQ(Progress("correct_streak_5"), 4);
    ClassicAnswer(0, AnswerOutcome::Correct);
    EXPECT_TRUE(Has("correct_streak_5"));
}

TEST_F(AchievementTest, FieldRequiresThirtyResolvedCellsAndNoCorrectIsPerField) {
    Start(SessionKind::Classic);
    for (int cell = 0; cell < 29; ++cell) ClassicAnswer(cell, AnswerOutcome::Skipped);
    manager.FinishRound(id, round);
    EXPECT_FALSE(Has("complete_board"));
    EXPECT_FALSE(Has("board_no_correct"));
    EXPECT_EQ(Progress("complete_board"), 29);
    End(SessionEnd::Abandoned);
    EXPECT_EQ(Progress("complete_board"), 0);
    EXPECT_FALSE(Has("first_game"));

    Start(SessionKind::Classic);
    for (int cell = 0; cell < 29; ++cell) ClassicAnswer(cell, AnswerOutcome::Skipped);
    const auto simultaneous = ClassicAnswer(29, AnswerOutcome::Incorrect);
    EXPECT_EQ(simultaneous, (std::vector<std::string>{"complete_board", "board_no_correct"}));
    manager.FinishRound(id, round);
    manager.FinishRound(id, round);
    EXPECT_EQ(End(), (std::vector<std::string>{"first_game"}));
}

TEST_F(AchievementTest, ComebackRequiresPositiveScoreInSameGameAndThresholdsAreInclusive) {
    Start(SessionKind::Classic);
    for (int cell = 0; cell < 5; ++cell) ClassicAnswer(cell, AnswerOutcome::Incorrect, 500);
    EXPECT_FALSE(Has("game_score_minus_3000"));
    ClassicAnswer(5, AnswerOutcome::Incorrect, 500);
    EXPECT_TRUE(Has("game_score_minus_3000"));
    End();

    Start(SessionKind::Classic);
    ClassicAnswer(0, AnswerOutcome::Correct, 100);
    EXPECT_FALSE(Has("score_comeback"));
    ClassicAnswer(1, AnswerOutcome::Incorrect, 200);
    ClassicAnswer(2, AnswerOutcome::Correct, 100);
    EXPECT_EQ(score, 0);
    EXPECT_FALSE(Has("score_comeback"));
    ClassicAnswer(3, AnswerOutcome::Correct, 400);
    EXPECT_TRUE(Has("score_comeback"));
    for (int cell = 4; cell < 13; ++cell) ClassicAnswer(cell, AnswerOutcome::Correct, 500);
    EXPECT_EQ(score, 4900);
    EXPECT_FALSE(Has("game_score_5000"));
    ClassicAnswer(13, AnswerOutcome::Correct, 100);
    EXPECT_TRUE(Has("game_score_5000"));
    for (int cell = 14; cell < 24; ++cell) ClassicAnswer(cell, AnswerOutcome::Correct, 500);
    EXPECT_TRUE(Has("game_score_10000"));
    const auto time = State(manager, "game_score_10000").unlockedAtUtcMs;
    ClassicAnswer(24, AnswerOutcome::Incorrect, 500);
    ClassicAnswer(25, AnswerOutcome::Correct, 500);
    EXPECT_EQ(State(manager, "game_score_10000").unlockedAtUtcMs, time);
}

TEST_F(AchievementTest, EventReplayCannotChangeScoreSeriesTopicOrTimestamp) {
    Start(SessionKind::Classic);
    const AnswerEvent answer{1, 1, round, 0, 100, 100, false, AnswerOutcome::Correct};
    EXPECT_EQ(manager.RecordAnswer(id, answer), (std::vector<std::string>{"first_correct"}));
    const auto time = State(manager, "first_correct").unlockedAtUtcMs;
    auto duplicate = answer;
    duplicate.cell = 1;
    duplicate.categoryId = 2;
    duplicate.score = 10000;
    EXPECT_TRUE(manager.RecordAnswer(id, duplicate).empty());
    duplicate.serial = 2;
    duplicate.cell = 0;
    EXPECT_TRUE(manager.RecordAnswer(id, duplicate).empty());
    EXPECT_EQ(Progress("correct_100"), 1);
    EXPECT_EQ(Progress("correct_topics_20"), 1);
    EXPECT_EQ(Progress("correct_streak_5"), 1);
    EXPECT_EQ(Progress("game_score_5000"), 100);
    EXPECT_EQ(State(manager, "first_correct").unlockedAtUtcMs, time);
}

TEST_F(AchievementTest, CollectorUnlocksTogetherWithTheRealTwentyFifthAchievement) {
    Start(SessionKind::Classic);
    for (int cell = 0; cell < 6; ++cell) ClassicAnswer(cell, AnswerOutcome::Incorrect, 500);
    ClassicAnswer(6, AnswerOutcome::Correct, 500);
    End(SessionEnd::Abandoned);
    Start(SessionKind::Classic);
    FillBoard(AnswerOutcome::Skipped);
    End();
    Start(SessionKind::Classic);
    ClassicAnswer(0, AnswerOutcome::Incorrect);
    for (int cell = 1; cell < BoardCells; ++cell) {
        const bool special = cell >= BoardCells - SpecialsPerRound;
        ClassicAnswer(cell, AnswerOutcome::Correct, special ? HighestCost : 0,
                      special, special ? 7 + cell - (BoardCells - SpecialsPerRound) : 0);
    }
    manager.FinishRound(id, round);
    NextRound();
    FillBoard(AnswerOutcome::Correct);
    End();
    Start(SessionKind::RandomTraining, 10);
    for (int i = 0; i < 10; ++i) TrainingAnswer(AnswerOutcome::Correct, 20 + i);
    End();
    Start(SessionKind::MistakesReview, 1);
    TrainingAnswer(AnswerOutcome::Correct);
    End();

    auto details = repository.Load();
    for (auto remaining = 999 - details.correctAnswers; remaining > 0;) {
        const auto count = static_cast<int>(std::min<std::int64_t>(remaining, 30));
        Start(SessionKind::Training, count);
        for (int i = 0; i < count; ++i) TrainingAnswer(AnswerOutcome::Correct);
        End();
        remaining -= count;
    }
    for (const auto& candidate : manager.States()) {
        if (candidate.definition.id == "correct_1000" || candidate.definition.id == "collector") {
            EXPECT_FALSE(candidate.unlockedAtUtcMs) << candidate.definition.id;
        } else {
            EXPECT_TRUE(candidate.unlockedAtUtcMs) << candidate.definition.id;
        }
    }
    EXPECT_EQ(Progress("collector"), 24);
    Start(SessionKind::Training, 1);
    EXPECT_EQ(TrainingAnswer(AnswerOutcome::Correct),
              (std::vector<std::string>{"correct_1000", "collector"}));
    EXPECT_EQ(Progress("collector"), 25);
    EXPECT_EQ(State(manager, "collector").unlockedAtUtcMs, State(manager, "correct_1000").unlockedAtUtcMs);
    EXPECT_EQ(repository.Load().unlocks.size(), 26u);
}

class TemporaryDatabase {
public:
    TemporaryDatabase() {
        const auto root = std::filesystem::temp_directory_path();
        std::random_device random;
        do {
            directory = root / ("owngame-achievements-" + std::to_string(random()));
        } while (!std::filesystem::create_directory(directory));
    }
    ~TemporaryDatabase() {
        std::error_code ignored;
        std::filesystem::remove(directory / "test.db", ignored);
        std::filesystem::remove(directory, ignored);
    }
    std::string Path() const { return (directory / "test.db").u8string(); }

private:
    std::filesystem::path directory;
};

TEST(AchievementStorage, NewAndExistingDatabasesKeepProgressAcrossReopenAndHistoryDeletion) {
    for (const bool existing : {false, true}) {
        SCOPED_TRACE(existing);
        TemporaryDatabase temp;
        std::optional<std::int64_t> unlockedAt;
        sqlite3* handle = nullptr;
        ASSERT_EQ(sqlite3_open(temp.Path().c_str(), &handle), SQLITE_OK);
        const auto sql = std::unique_ptr<sqlite3, decltype(&sqlite3_close)>(handle, sqlite3_close);
        if (existing) {
            Database seeded(temp.Path());
            seeded.Initialize();
            ASSERT_EQ(sqlite3_exec(sql.get(), "CREATE TABLE history (id INTEGER PRIMARY KEY); "
                                             "INSERT INTO history VALUES (1);", nullptr, nullptr, nullptr), SQLITE_OK);
        }
        {
            Database database(temp.Path());
            AchievementRepository repository(database);
            AchievementManager manager(repository);
            EXPECT_TRUE(repository.Load().unlocks.empty());
            EXPECT_EQ(repository.Load().correctAnswers, 0);
            manager.BeginSession({"old", SessionKind::Training, 3});
            manager.RecordAnswer("old", {1, 2, 0, -1, 100, 0, false, AnswerOutcome::Correct});
            manager.RecordAnswer("old", {2, 2, 0, -1, 100, 0, false, AnswerOutcome::Correct});
            unlockedAt = State(manager, "first_correct").unlockedAtUtcMs;
            EXPECT_TRUE(unlockedAt);
        }
        if (existing) {
            ASSERT_EQ(sqlite3_exec(sql.get(), "DELETE FROM history", nullptr, nullptr, nullptr), SQLITE_OK);
        }
        {
            Database reopened(temp.Path());
            AchievementRepository repository(reopened);
            AchievementManager manager(repository);
            EXPECT_EQ(State(manager, "correct_100").progress, 2);
            EXPECT_EQ(State(manager, "correct_topics_20").progress, 1);
            EXPECT_EQ(State(manager, "correct_streak_5").progress, 0);
            EXPECT_EQ(State(manager, "first_correct").unlockedAtUtcMs, unlockedAt);
            manager.BeginSession({"old", SessionKind::Training, 3});
            EXPECT_TRUE(manager.RecordAnswer("old", {2, 2, 0, -1, 100, 0, false, AnswerOutcome::Correct}).empty());
            EXPECT_EQ(repository.Load().correctAnswers, 2);
            manager.BeginSession({"new", SessionKind::Training, 1});
            EXPECT_TRUE(manager.RecordAnswer("new", {1, 2, 0, -1, 100, 0, false, AnswerOutcome::Correct}).empty());
            EXPECT_EQ(State(manager, "first_correct").unlockedAtUtcMs, unlockedAt);
            EXPECT_EQ(repository.Load().correctAnswers, 3);
            if (existing) {
                DataManager<::Category> categories;
                reopened.LoadCategories(categories);
                EXPECT_FALSE(categories.GetAll().empty());
            }
        }
    }
}

TEST(AchievementStorage, FailedTransactionCanBeRetriedAndConcurrentConnectionsShareEventKeys) {
    TemporaryDatabase temp;
    Database first(temp.Path()), second(temp.Path());
    AchievementRepository writer(first), peer(second);
    EXPECT_THROW(writer.Apply("event", 4, [](const StoredProgress&) -> std::vector<std::string> {
        throw std::runtime_error("simulated failure");
    }), std::runtime_error);
    EXPECT_EQ(peer.Load().correctAnswers, 0);
    EXPECT_TRUE(peer.Load().correctTopics.empty());
    const auto unlock = [](const StoredProgress&) { return std::vector<std::string>{"first_correct"}; };
    ASSERT_TRUE(peer.Apply("event", 4, unlock));
    EXPECT_FALSE(writer.Apply("event", 8, unlock));
    const auto stored = writer.Load();
    EXPECT_EQ(stored.correctAnswers, 1);
    EXPECT_EQ(stored.correctTopics, (std::set<int>{4}));
    EXPECT_EQ(stored.unlocks.size(), 1u);
}

}
