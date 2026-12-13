#pragma once
#include <QObject>
#include <QSettings>
#include <QVariantList>
#include "AchievementModel.h"
class CatCompanion : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList badges READ badges NOTIFY changed)
    Q_PROPERTY(QVariantList wardrobe READ wardrobe NOTIFY changed)
    Q_PROPERTY(int clicks READ clicks NOTIFY changed)
    Q_PROPERTY(QString head READ head NOTIFY changed)
    Q_PROPERTY(QString face READ face NOTIFY changed)
    Q_PROPERTY(QString outfit READ outfit NOTIFY changed)
public:
    explicit CatCompanion(AchievementModel& model, QObject* parent=nullptr);
    QVariantList badges() const;
    QVariantList wardrobe() const;
    int clicks() const { return count; }
    QString head() const { return settings.value("cat/head","scholar").toString(); }
    QString face() const { return settings.value("cat/face","none").toString(); }
    QString outfit() const { return settings.value("cat/outfit","none").toString(); }
    Q_INVOKABLE void pet();
    Q_INVOKABLE bool equip(const QString& id);
    Q_INVOKABLE bool saveLook(const QString& headId, const QString& faceId, const QString& outfitId);
signals:
    void changed();
    void achievementUnlocked(const QVariantMap& entry);
private:
    void award();
    bool complete(const QString& category) const;
    AchievementModel& model;
    QSettings settings;
    int count;
};
