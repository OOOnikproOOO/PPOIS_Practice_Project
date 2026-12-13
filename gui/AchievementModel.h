#pragma once

#include <QHash>
#include <QObject>
#include <QVariantList>
#include <QVariantMap>
#include <string>
#include <vector>

#include "Achievement.h"

class AchievementModel : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList all READ all NOTIFY changed)
    Q_PROPERTY(QVariantList unlocked READ unlocked NOTIFY changed)
    Q_PROPERTY(QVariantList locked READ locked NOTIFY changed)
    Q_PROPERTY(int unlockedCount READ unlockedCount NOTIFY changed)
    Q_PROPERTY(int totalCount READ totalCount CONSTANT)
    Q_PROPERTY(double completionPercent READ completionPercent NOTIFY changed)
    Q_PROPERTY(QString storageError READ storageError NOTIFY storageStatusChanged)
    Q_PROPERTY(bool storageEventsRejected READ storageEventsRejected NOTIFY storageStatusChanged)

public:
    explicit AchievementModel(QObject* parent = nullptr);
    QVariantList all() const { return entries; }
    QVariantList unlocked() const { return unlockedEntries; }
    QVariantList locked() const { return lockedEntries; }
    int unlockedCount() const { return static_cast<int>(unlockedEntries.size()); }
    int totalCount() const { return static_cast<int>(entries.size()); }
    double completionPercent() const;
    QString storageError() const { return error; }
    bool storageEventsRejected() const { return eventsRejected; }
    Q_INVOKABLE QVariantMap achievement(const QString& id) const;

    void Update(const std::vector<achievements::AchievementState>& states,
                const std::vector<std::string>& newUnlocks);
    void SetStorageStatus(const QString& message, bool rejected);

signals:
    void changed();
    void achievementUnlocked(const QVariantMap& achievement);
    void progressChanged(const QString& id, qint64 progress, qint64 target);
    void storageStatusChanged();

private:
    QVariantList entries, unlockedEntries, lockedEntries;
    QHash<QString, QVariantMap> byId;
    QString error;
    bool eventsRejected = false;
};
