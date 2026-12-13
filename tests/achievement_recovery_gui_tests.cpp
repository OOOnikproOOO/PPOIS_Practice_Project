#include <gtest/gtest.h>
#include <QDir>
#include <QSettings>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#include "AchievementIntegration.h"
#include "GameController.h"
#include "sqlite3.h"

namespace {

bool Unlocked(const AchievementModel& model, const char* id) {
    return model.achievement(QString::fromLatin1(id)).value("unlocked").toBool();
}

void Answer(GameController& controller) {
    controller.submit(controller.state().value("primaryAnswer").toString());
}

TEST(AchievementRecoveryGui, SnapshotRecordsAnswerBeforeChangedCanAdvance) {
    QSettings().clear();
    GameController controller;
    AchievementIntegration integration(controller, ":memory:");
    auto& model = integration.Model();
    QObject::connect(&controller, &GameController::changed, &controller, [&controller] {
        const auto state = controller.state();
        if (state.value("screen").toString() == "question" && state.value("answered").toBool()) {
            controller.advance();
        }
    });

    controller.startTraining("Игрок", {1}, 100, 100, 1);
    Answer(controller);
    EXPECT_EQ(controller.state().value("screen").toString(), QString("results"));
    EXPECT_TRUE(Unlocked(model, "first_correct"));
    EXPECT_TRUE(Unlocked(model, "first_training"));
    EXPECT_EQ(model.achievement("correct_100").value("progress").toLongLong(), 1);

    controller.startTraining("Игрок", {1}, 100, 100, 1);
    controller.revealAnswer();
    EXPECT_EQ(controller.state().value("screen").toString(), QString("results"));
    EXPECT_EQ(model.achievement("correct_100").value("progress").toLongLong(), 1);
    controller.reviewMistakes();
    controller.revealAnswer();
    EXPECT_TRUE(Unlocked(model, "complete_review"));
    EXPECT_FALSE(Unlocked(model, "perfect_review"));
}

TEST(AchievementRecoveryGui, OpeningFailureRecoversInSameInstance) {
    QSettings().clear();
    QTemporaryDir directory;
    ASSERT_TRUE(directory.isValid());
    QDir root(directory.path());
    ASSERT_TRUE(root.mkdir("achievements.db"));
    GameController controller;
    AchievementIntegration integration(controller, root.filePath("achievements.db"));
    auto& model = integration.Model();
    EXPECT_FALSE(model.storageError().isEmpty());

    controller.startTraining("Игрок", {}, 100, 100, 1);
    Answer(controller);
    controller.advance();
    EXPECT_FALSE(model.storageEventsRejected());
    EXPECT_EQ(model.unlockedCount(), 0);

    ASSERT_TRUE(root.rmdir("achievements.db"));
    ASSERT_TRUE(QTest::qWaitFor([&] { return model.unlockedCount() == 3 && model.storageError().isEmpty(); }, 5000));
    EXPECT_TRUE(Unlocked(model, "complete_random_training"));
}

TEST(AchievementRecoveryGui, ClosingUnderWriterLockReplaysWithNewController) {
    QSettings().clear();
    QTemporaryDir directory;
    ASSERT_TRUE(directory.isValid());
    const auto path = directory.filePath("achievements.db");
    sqlite3* handle = nullptr;
    std::unique_ptr<sqlite3, decltype(&sqlite3_close)> blocker(nullptr, sqlite3_close);
    {
        GameController controller;
        AchievementIntegration integration(controller, path);
        const int opened = sqlite3_open_v2(path.toUtf8().constData(), &handle, SQLITE_OPEN_READWRITE, nullptr);
        blocker.reset(handle);
        ASSERT_EQ(opened, SQLITE_OK);
        ASSERT_EQ(sqlite3_exec(handle, "BEGIN IMMEDIATE", nullptr, nullptr, nullptr), SQLITE_OK);
        controller.startTraining("Игрок", {}, 100, 100, 1);
        Answer(controller);
        controller.advance();
        EXPECT_EQ(controller.state().value("screen").toString(), QString("results"));
        EXPECT_EQ(integration.Model().unlockedCount(), 0);
    }

    ASSERT_EQ(sqlite3_exec(handle, "ROLLBACK", nullptr, nullptr, nullptr), SQLITE_OK);
    blocker.reset();
    GameController restarted;
    AchievementIntegration recovered(restarted, path);
    auto& model = recovered.Model();
    ASSERT_TRUE(QTest::qWaitFor([&] { return model.unlockedCount() == 3; }, 5000));
    EXPECT_EQ(model.achievement("correct_100").value("progress").toLongLong(), 1);
    EXPECT_TRUE(Unlocked(model, "first_training"));
    EXPECT_TRUE(Unlocked(model, "complete_random_training"));
}

TEST(AchievementRecoveryGui, JournalWriteFailureIsVisibleAndDoesNotCompleteInterruptedSession) {
    QSettings().clear();
    QTemporaryDir directory;
    ASSERT_TRUE(directory.isValid());
    const auto path = directory.filePath("achievements.db");
    GameController controller;
    AchievementIntegration integration(controller, path);
    auto& model = integration.Model();
    QSignalSpy statusChanged(&model, &AchievementModel::storageStatusChanged);

    controller.startTraining("Игрок", {1}, 100, 100, 1);
    sqlite3* handle = nullptr;
    const auto journal = path + ".pending.db";
    const int opened = sqlite3_open_v2(journal.toUtf8().constData(), &handle, SQLITE_OPEN_READWRITE, nullptr);
    const std::unique_ptr<sqlite3, decltype(&sqlite3_close)> blocker(handle, sqlite3_close);
    ASSERT_EQ(opened, SQLITE_OK);
    ASSERT_EQ(sqlite3_exec(handle, "BEGIN IMMEDIATE", nullptr, nullptr, nullptr), SQLITE_OK);
    Answer(controller);
    EXPECT_FALSE(model.storageError().isEmpty());
    EXPECT_TRUE(model.storageEventsRejected());
    EXPECT_GE(statusChanged.count(), 1);
    ASSERT_EQ(sqlite3_exec(handle, "ROLLBACK", nullptr, nullptr, nullptr), SQLITE_OK);

    controller.advance();
    EXPECT_FALSE(Unlocked(model, "first_training"));
    controller.startTraining("Игрок", {1}, 100, 100, 1);
    Answer(controller);
    controller.advance();
    EXPECT_TRUE(Unlocked(model, "first_training"));
    EXPECT_TRUE(model.storageEventsRejected());
    EXPECT_EQ(model.achievement("correct_100").value("progress").toLongLong(), 1);
}

}
