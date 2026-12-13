#pragma once

#include <QTimer>

#include "AchievementModel.h"
#include "AchievementStorage.h"

class GameController;

class AchievementIntegration : public QObject {
public:
    AchievementIntegration(GameController& controller, const QString& databasePath);
    ~AchievementIntegration() override;

    AchievementModel& Model() { return model; }

private:
    bool Queue(const std::string& id, const achievements::AchievementEvent& event);
    void Drain();
    void PublishStorageStatus();
    void ScheduleRetry(const std::exception& error, int sqliteCode);

    AchievementModel model;
    achievements::AchievementStorage storage;
    std::string activeSessionId;
    QTimer retry;
    QString databaseError;
    QString journalError;
    int retryDelay;
    bool sessionOpened = false;
    bool sessionInterrupted = false;
    bool eventsRejected = false;
    bool draining = false;
    bool waitingForStorage = false;
};
