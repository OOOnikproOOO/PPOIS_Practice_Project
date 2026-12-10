#include <gtest/gtest.h>
#include <QDateTime>
#include <QQmlComponent>
#include <QQmlContext>
#include <QQmlEngine>
#include <QSettings>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <memory>

#include "AchievementIntegration.h"
#include "GameController.h"

namespace {

bool Unlocked(const AchievementModel& model, const char* id) {
    return model.achievement(QString::fromLatin1(id)).value("unlocked").toBool();
}

void CorrectAnswer(GameController& controller) {
    controller.submit(controller.state().value("primaryAnswer").toString());
}

bool SelectCell(GameController& controller, int cell, int stake) {
    controller.select(cell);
    const bool special = controller.state().value("screen") == "cat";
    if (special) controller.catStake(stake);
    return special;
}

TEST(AchievementGui, QmlListsSignalsAndDateSurviveRestartAndArchiveDeletion) {
    QSettings().clear();
    QSettings().setValue("history", QByteArray(R"([{"correct":1000,"total":1000,"mode":"Игра"}])"));
    QTemporaryDir temp;
    ASSERT_TRUE(temp.isValid());
    const auto path = temp.filePath("achievements.db");
    QDateTime firstDate;
    {
        GameController controller;
        AchievementIntegration integration(controller, path);
        auto& model = integration.Model();
        EXPECT_EQ(model.totalCount(), 26);
        EXPECT_EQ(model.unlockedCount(), 0);
        EXPECT_EQ(model.unlocked().size(), 0);
        EXPECT_EQ(model.locked().size(), 26);
        EXPECT_DOUBLE_EQ(model.completionPercent(), 0.0);
        EXPECT_TRUE(model.achievement("unknown").isEmpty());
        EXPECT_FALSE(model.achievement("first_correct").value("unlockedAt").isValid());
        EXPECT_FALSE(Unlocked(model, "correct_1000"));

        QQmlEngine engine;
        engine.rootContext()->setContextProperty("achievements", &model);
        QQmlComponent component(&engine);
        component.setData(R"(
            import QtQml
            QtObject {
                property int total: achievements.totalCount
                property int openCount: achievements.unlocked.length
                property bool firstUnlocked: achievements.all[2].unlocked
                property string title: achievements.achievement("first_correct").name
            }
        )", QUrl());
        auto object = std::unique_ptr<QObject>(component.create());
        ASSERT_TRUE(object) << component.errorString().toStdString();
        EXPECT_EQ(object->property("total").toInt(), 26);
        EXPECT_EQ(object->property("openCount").toInt(), 0);
        EXPECT_EQ(object->property("title").toString(), QString::fromUtf8("В яблочко"));

        QSignalSpy opened(&model, &AchievementModel::achievementUnlocked);
        QSignalSpy progress(&model, &AchievementModel::progressChanged);
        controller.startTraining("Игрок", {1}, 100, 100, 1);
        CorrectAnswer(controller);
        CorrectAnswer(controller);
        ASSERT_EQ(opened.count(), 1);
        const auto first = opened.at(0).at(0).toMap();
        EXPECT_EQ(first.value("id").toString(), QString("first_correct"));
        EXPECT_EQ(first.value("category").toString(), QString("basic"));
        EXPECT_EQ(first.value("difficulty").toString(), QString("easy"));
        firstDate = first.value("unlockedAt").toDateTime();
        EXPECT_TRUE(firstDate.isValid());
        EXPECT_TRUE(first.value("unlocked").toBool());
        EXPECT_EQ(first.value("progress").toLongLong(), 1);
        EXPECT_EQ(first.value("target").toLongLong(), 1);
        EXPECT_NE(progress.count(), 0);
        EXPECT_EQ(object->property("openCount").toInt(), 1);
        EXPECT_TRUE(object->property("firstUnlocked").toBool());
        EXPECT_DOUBLE_EQ(model.completionPercent(), 100.0 / 26.0);
        controller.advance();
        EXPECT_EQ(model.unlockedCount(), 2);
        EXPECT_EQ(model.locked().size(), 24);
    }

    QSettings().remove("history");
    GameController controller;
    AchievementIntegration reloaded(controller, path);
    EXPECT_TRUE(controller.state().value("history").toList().isEmpty());
    EXPECT_EQ(reloaded.Model().unlockedCount(), 2);
    EXPECT_EQ(reloaded.Model().achievement("correct_100").value("progress").toLongLong(), 1);
    EXPECT_EQ(reloaded.Model().achievement("first_correct").value("unlockedAt").toDateTime(), firstDate);
    QSignalSpy opened(&reloaded.Model(), &AchievementModel::achievementUnlocked);
    controller.startTraining("Другое имя", {1}, 100, 100, 1);
    CorrectAnswer(controller);
    controller.advance();
    EXPECT_EQ(opened.count(), 0);
    EXPECT_EQ(reloaded.Model().achievement("correct_100").value("progress").toLongLong(), 2);
}

TEST(AchievementGui, DistinguishesRandomTrainingReviewAndAbandonedSessions) {
    QSettings().clear();
    GameController controller;
    AchievementIntegration integration(controller, ":memory:");
    auto& model = integration.Model();

    controller.startClassic("Игрок");
    controller.menu();
    EXPECT_FALSE(Unlocked(model, "first_game"));
    controller.startClassic("Игрок");
    controller.finish();
    EXPECT_TRUE(Unlocked(model, "first_game"));

    controller.startTraining("Игрок", {}, 100, 100, 2);
    controller.revealAnswer();
    controller.finish();
    EXPECT_FALSE(Unlocked(model, "first_training"));
    EXPECT_FALSE(Unlocked(model, "complete_random_training"));

    controller.startTraining("Игрок", {}, 100, 100, 1);
    CorrectAnswer(controller);
    controller.shutdown();
    EXPECT_FALSE(Unlocked(model, "first_training"));
    EXPECT_FALSE(Unlocked(model, "complete_random_training"));

    controller.startTraining("Игрок", {1}, 100, 100, 1);
    controller.revealAnswer();
    controller.advance();
    EXPECT_TRUE(Unlocked(model, "first_training"));
    EXPECT_FALSE(Unlocked(model, "complete_random_training"));
    controller.reviewMistakes();
    CorrectAnswer(controller);
    EXPECT_FALSE(Unlocked(model, "complete_review"));
    EXPECT_FALSE(Unlocked(model, "perfect_review"));
    controller.advance();
    EXPECT_TRUE(Unlocked(model, "complete_review"));
    EXPECT_TRUE(Unlocked(model, "perfect_review"));
    EXPECT_FALSE(Unlocked(model, "complete_random_training"));

    controller.startTraining("Игрок", {}, 500, 500, 10);
    for (int question = 0; question < 10; ++question) {
        CorrectAnswer(controller);
        if (question < 9) controller.advance();
    }
    EXPECT_FALSE(Unlocked(model, "complete_random_training"));
    EXPECT_FALSE(Unlocked(model, "perfect_training"));
    EXPECT_FALSE(Unlocked(model, "perfect_training_500"));
    controller.advance();
    EXPECT_TRUE(Unlocked(model, "complete_random_training"));
    EXPECT_TRUE(Unlocked(model, "perfect_training"));
    EXPECT_TRUE(Unlocked(model, "perfect_training_500"));
}

TEST(AchievementGui, FieldCompletionRequiresResolvingLastSelectedCell) {
    QSettings().clear();
    GameController controller;
    AchievementIntegration integration(controller, ":memory:");
    auto& model = integration.Model();
    for (const bool resolveLast : {false, true}) {
        controller.startClassic("Игрок");
        for (int cell = 0; cell < 30; ++cell) {
            SelectCell(controller, cell, 100);
            if (cell == 29) break;
            controller.revealAnswer();
            controller.advance();
        }
        EXPECT_TRUE(controller.state().value("boardComplete").toBool());
        EXPECT_FALSE(Unlocked(model, "complete_board"));
        EXPECT_FALSE(Unlocked(model, "board_no_correct"));
        if (resolveLast) controller.revealAnswer();
        controller.finish();
        EXPECT_EQ(Unlocked(model, "complete_board"), resolveLast);
        EXPECT_EQ(Unlocked(model, "board_no_correct"), resolveLast);
        EXPECT_EQ(controller.state().value("score").toInt(), 0);
    }
}

TEST(AchievementGui, CatAchievementsUseRealQuestionTypeAndStake) {
    QSettings().clear();
    GameController controller;
    AchievementIntegration integration(controller, ":memory:");
    auto& model = integration.Model();
    controller.startClassic("Игрок");
    int cats = 0;
    for (int cell = 0; cell < 30; ++cell) {
        const int stake = cats == 0 ? 100 : 500;
        if (SelectCell(controller, cell, stake)) {
            ++cats;
            CorrectAnswer(controller);
            EXPECT_TRUE(Unlocked(model, "first_cat_correct"));
            EXPECT_EQ(Unlocked(model, "cat_500_correct"), cats >= 2);
            EXPECT_EQ(Unlocked(model, "all_cats_correct"), cats == 3);
        } else {
            controller.revealAnswer();
        }
        controller.advance();
    }
    EXPECT_EQ(cats, 3);
    EXPECT_TRUE(Unlocked(model, "complete_board"));
    EXPECT_FALSE(Unlocked(model, "board_no_correct"));
}

TEST(AchievementGui, TemporarilyBusyDatabaseRetriesAnswersBeforeSessionCompletion) {
    QSettings().clear();
    QTemporaryDir temp;
    ASSERT_TRUE(temp.isValid());
    const auto path = temp.filePath("achievements.db");
    GameController controller;
    AchievementIntegration integration(controller, path);
    auto& model = integration.Model();
    sqlite3* handle = nullptr;
    const int open = sqlite3_open(path.toUtf8().constData(), &handle);
    const auto lock = std::unique_ptr<sqlite3, decltype(&sqlite3_close)>(handle, sqlite3_close);
    ASSERT_EQ(open, SQLITE_OK);
    ASSERT_EQ(sqlite3_exec(lock.get(), "BEGIN IMMEDIATE", nullptr, nullptr, nullptr), SQLITE_OK);

    controller.startTraining("Игрок", {}, 100, 100, 1);
    CorrectAnswer(controller);
    controller.advance();
    EXPECT_EQ(controller.state().value("screen").toString(), QString("results"));
    EXPECT_EQ(model.unlockedCount(), 0);

    ASSERT_EQ(sqlite3_exec(lock.get(), "COMMIT", nullptr, nullptr, nullptr), SQLITE_OK);
    ASSERT_TRUE(QTest::qWaitFor([&] { return model.unlockedCount() == 3; }, 3000));
    EXPECT_TRUE(Unlocked(model, "first_correct"));
    EXPECT_TRUE(Unlocked(model, "first_training"));
    EXPECT_TRUE(Unlocked(model, "complete_random_training"));
    EXPECT_EQ(model.achievement("correct_100").value("progress").toLongLong(), 1);
}

}
