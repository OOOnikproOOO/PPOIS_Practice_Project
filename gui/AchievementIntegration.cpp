#include "AchievementIntegration.h"

#include <QDebug>
#include <QElapsedTimer>
#include <QScopedValueRollback>
#include <QUuid>
#include <algorithm>
#include <utility>

#include "GameController.h"
#include "sqlite3.h"

namespace {

constexpr int firstRetryMs = 250;
constexpr int maximumRetryMs = 5000;
constexpr int persistentRetryMs = 30000;
constexpr int drainBudgetMs = 4;
constexpr int drainBatchSize = 4;

QString JournalPath(const QString& databasePath) {
    if (databasePath.isEmpty() || databasePath == ":memory:") return databasePath;
    return databasePath + ".pending.db";
}

bool CanRetrySoon(int result) {
    switch (result & 0xff) {
    case SQLITE_BUSY:
    case SQLITE_LOCKED:
    case SQLITE_CANTOPEN:
    case SQLITE_IOERR:
        return true;
    default:
        return false;
    }
}

}

using achievements::AnswerEvent;
using achievements::RoundClosed;
using achievements::RoundOpened;
using achievements::SessionEnd;
using achievements::SessionKind;
using achievements::SessionOpened;

AchievementIntegration::AchievementIntegration(GameController& controller, const QString& databasePath)
    : storage(databasePath.toUtf8().toStdString(), JournalPath(databasePath).toUtf8().toStdString()),
      retryDelay(firstRetryMs) {
    retry.setSingleShot(true);
    connect(&retry, &QTimer::timeout, this, &AchievementIntegration::Drain);

    connect(&controller, &GameController::achievementSessionStarted, this, [this](SessionKind kind, int total) {
        activeSessionId = QUuid::createUuid().toString(QUuid::WithoutBraces).toStdString();
        sessionInterrupted = false;
        sessionOpened = Queue(activeSessionId, SessionOpened{kind, total});
    });
    connect(&controller, &GameController::roundStarted, this, [this](int round) {
        if (sessionOpened && !sessionInterrupted) Queue(activeSessionId, RoundOpened{round});
    });
    connect(&controller, &GameController::achievementAnswerProcessed, this, [this](const AnswerEvent& answer) {
        if (sessionOpened && !sessionInterrupted) Queue(activeSessionId, answer);
    });
    connect(&controller, &GameController::roundFinished, this, [this, &controller] {
        if (sessionOpened && !sessionInterrupted) Queue(activeSessionId, RoundClosed{controller.achievementRound()});
    });
    connect(&controller, &GameController::achievementSessionEnded, this, [this](SessionEnd end) {
        const auto id = std::exchange(activeSessionId, {});
        if (std::exchange(sessionOpened, false)) Queue(id, sessionInterrupted ? SessionEnd::Abandoned : end);
    });
    Drain();
}

AchievementIntegration::~AchievementIntegration() = default;

bool AchievementIntegration::Queue(const std::string& id, const achievements::AchievementEvent& event) {
    try {
        storage.Enqueue(id, event);
        journalError.clear();
    } catch (const std::exception& error) {
        sessionInterrupted = true;
        eventsRejected = true;
        journalError = QStringLiteral("Запись событий достижений этой сессии прервана. %1")
                           .arg(QString::fromUtf8(error.what()));
        qCritical().noquote() << journalError;
        PublishStorageStatus();
        return false;
    }
    if (!draining && !waitingForStorage) {
        retry.stop();
        Drain();
    }
    return true;
}

void AchievementIntegration::Drain() {
    if (draining) return;
    const QScopedValueRollback<bool> guard(draining, true);
    QElapsedTimer elapsed;
    elapsed.start();
    try {
        for (int count = 0; count < drainBatchSize; ++count) {
            const auto result = storage.ProcessNext();
            waitingForStorage = false;
            if (result) model.Update(storage.States(), *result);
            if (!result) {
                databaseError.clear();
                retryDelay = firstRetryMs;
                if (count == 0) model.Update(storage.States(), {});
                PublishStorageStatus();
                return;
            }
            if (elapsed.elapsed() >= drainBudgetMs) break;
        }
        PublishStorageStatus();
        retry.start(1);
    } catch (const achievements::AchievementStorageError& error) {
        ScheduleRetry(error, error.Code());
    } catch (const std::exception& error) {
        ScheduleRetry(error, SQLITE_ERROR);
    }
}

void AchievementIntegration::ScheduleRetry(const std::exception& error, int sqliteCode) {
    const auto message = QString::fromUtf8(error.what());
    if (databaseError != message) qWarning().noquote() << "Достижения:" << message;
    databaseError = message;
    waitingForStorage = true;
    const bool soon = CanRetrySoon(sqliteCode);
    retry.start(soon ? retryDelay : persistentRetryMs);
    if (soon) retryDelay = std::min(retryDelay * 2, maximumRetryMs);
    PublishStorageStatus();
}

void AchievementIntegration::PublishStorageStatus() {
    model.SetStorageStatus(journalError.isEmpty() ? databaseError : journalError, eventsRejected);
}
