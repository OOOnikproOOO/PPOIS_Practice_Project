#include "AchievementModel.h"

#include <QDateTime>
#include <QTimeZone>
#include <utility>

#include "AchievementRules.h"

namespace {

QString FromUtf8(std::string_view text) {
    return QString::fromUtf8(text.data(), static_cast<qsizetype>(text.size()));
}

struct Label {
    const char* id;
    const char* name;
};

Label CategoryLabel(achievements::Category category) {
    using achievements::Category;
    switch (category) {
    case Category::Basic: return {"basic", "Основные"};
    case Category::Mastery: return {"mastery", "Мастерство"};
    case Category::GameSituations: return {"game", "Игровые ситуации"};
    case Category::Training: return {"training", "Тренировка"};
    case Category::Extra: return {"extra", "Дополнительные"};
    }
    return {"", ""};
}

Label DifficultyLabel(achievements::Difficulty difficulty) {
    using achievements::Difficulty;
    switch (difficulty) {
    case Difficulty::Easy: return {"easy", "Лёгкое"};
    case Difficulty::Medium: return {"medium", "Среднее"};
    case Difficulty::Hard: return {"hard", "Сложное"};
    }
    return {"", ""};
}

QVariantMap ToMap(const achievements::AchievementState& state) {
    const auto& definition = state.definition;
    const auto category = CategoryLabel(definition.category);
    const auto difficulty = DifficultyLabel(definition.difficulty);
    const QVariant date = state.unlockedAtUtcMs
        ? QVariant(QDateTime::fromMSecsSinceEpoch(*state.unlockedAtUtcMs, QTimeZone::utc()))
        : QVariant();
    return {
        {"id", FromUtf8(definition.id)}, {"name", FromUtf8(definition.name)},
        {"description", FromUtf8(definition.description)},
        {"category", FromUtf8(category.id)}, {"categoryName", FromUtf8(category.name)},
        {"difficulty", FromUtf8(difficulty.id)}, {"difficultyName", FromUtf8(difficulty.name)},
        {"progress", static_cast<qint64>(state.progress)}, {"target", static_cast<qint64>(definition.target)},
        {"unlocked", state.unlockedAtUtcMs.has_value()}, {"unlockedAt", date}
    };
}

}

AchievementModel::AchievementModel(QObject* parent) : QObject(parent) {
    Update(achievements::AchievementRules::States({}, nullptr), {});
}

double AchievementModel::completionPercent() const {
    return totalCount() ? 100.0 * unlockedCount() / totalCount() : 0.0;
}

QVariantMap AchievementModel::achievement(const QString& id) const {
    return byId.value(id);
}

void AchievementModel::SetStorageStatus(const QString& message, bool rejected) {
    if (error == message && eventsRejected == rejected) return;
    error = message;
    eventsRejected = rejected;
    emit storageStatusChanged();
}

void AchievementModel::Update(const std::vector<achievements::AchievementState>& states,
                              const std::vector<std::string>& newUnlocks) {
    QVariantList all, open, closed;
    QHash<QString, QVariantMap> lookup;
    std::vector<QString> progressChanges;
    for (const auto& state : states) {
        auto entry = ToMap(state);
        const auto id = entry.value("id").toString();
        const auto previous = byId.constFind(id);
        if (previous != byId.cend() && previous->value("progress") != entry.value("progress")) {
            progressChanges.push_back(id);
        }
        all.append(entry);
        if (state.unlockedAtUtcMs) open.append(entry);
        else closed.append(entry);
        lookup.insert(id, std::move(entry));
    }
    if (entries == all) return;

    entries = std::move(all);
    unlockedEntries = std::move(open);
    lockedEntries = std::move(closed);
    byId = std::move(lookup);
    emit changed();
    for (const auto& id : progressChanges) {
        const auto entry = achievement(id);
        emit progressChanged(id, entry.value("progress").toLongLong(), entry.value("target").toLongLong());
    }
    for (const auto& id : newUnlocks) emit achievementUnlocked(achievement(FromUtf8(id)));
}
