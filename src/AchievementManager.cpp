#include "AchievementManager.h"

#include <utility>

namespace achievements {
namespace {

bool RecordClassicAnswer(SessionProgress& next, const AnswerEvent& event) {
    if (event.round <= 0 || event.round < next.round.number || event.cell < 0 || event.cell >= BoardCells) {
        return false;
    }
    if (event.round > next.round.number) {
        next.round = {};
        next.round.number = event.round;
    }
    auto& round = next.round;
    if (round.finished || !round.resolvedCells.insert(event.cell).second) return false;

    next.score = event.score;
    next.wasNegative = next.wasNegative || event.score < 0;
    if (event.outcome == AnswerOutcome::Correct) {
        ++round.correct;
        if (event.special) {
            ++round.correctSpecials;
            next.correctSpecial = true;
            next.correctSpecialAtHighestCost = next.correctSpecialAtHighestCost || event.cost == HighestCost;
        } else {
            ++round.correctByTopic[event.categoryId];
        }
    }
    return true;
}

void RecordStreak(SessionProgress& next, AnswerOutcome outcome) {
    const bool correct = outcome == AnswerOutcome::Correct;
    const bool wrong = outcome == AnswerOutcome::Incorrect ||
                       (!next.IsClassic() && outcome == AnswerOutcome::Skipped);
    next.correctStreak = correct ? next.correctStreak + 1 : 0;
    next.wrongStreak = wrong ? next.wrongStreak + 1 : 0;
}

}

AchievementManager::AchievementManager(AchievementRepository& repository)
    : repository(repository), stored(repository.Load()) {}

bool AchievementManager::IsActive(const std::string& sessionId) const {
    return session && session->start.id == sessionId;
}

void AchievementManager::BeginSession(SessionStart start) {
    if (start.id.empty() || IsActive(start.id)) return;
    if (start.kind != SessionKind::Classic && start.totalQuestions <= 0) return;
    session.emplace();
    session->start = std::move(start);
}

void AchievementManager::BeginRound(const std::string& sessionId, int round) {
    if (!IsActive(sessionId) || !session->IsClassic() || round <= session->round.number) return;
    session->round = {};
    session->round.number = round;
}

std::optional<AchievementCommit> AchievementManager::Apply(const std::string& eventId,
                                                           std::optional<int> correctTopic,
                                                           const SessionProgress& next) {
    auto result = repository.Apply(eventId, correctTopic, [&](const StoredProgress& data) {
        return AchievementRules::NewUnlocks(data, next);
    });
    if (result) stored = std::move(result->progress);
    return result;
}

std::vector<std::string> AchievementManager::RecordAnswer(const std::string& sessionId,
                                                         const AnswerEvent& event) {
    return RecordAnswer(sessionId, event, false);
}

std::vector<std::string> AchievementManager::RecordAnswer(const std::string& sessionId,
                                                         const AnswerEvent& event,
                                                         bool restoreCommittedAnswer) {
    if (!IsActive(sessionId) || event.serial <= 0) return {};
    auto next = *session;
    const bool correct = event.outcome == AnswerOutcome::Correct;
    if (next.IsClassic()) {
        if (!RecordClassicAnswer(next, event)) return {};
    } else {
        if (next.trainingResolved == next.start.totalQuestions) return {};
        ++next.trainingResolved;
        if (correct) ++next.trainingCorrect;
        next.trainingAllHighestCost = next.trainingAllHighestCost && event.cost == HighestCost;
    }
    RecordStreak(next, event.outcome);

    auto result = Apply(sessionId + "/answer/" + std::to_string(event.serial),
                        correct ? std::optional<int>(event.categoryId) : std::nullopt, next);
    // The durable journal retains the original payload, even if SQLite already committed this answer.
    if (result || restoreCommittedAnswer) session = std::move(next);
    if (!result) return {};
    return std::move(result->newUnlocks);
}

void AchievementManager::FinishRound(const std::string& sessionId, int round) {
    if (!IsActive(sessionId) || !session->IsClassic() || session->round.number != round) return;
    if (session->round.resolvedCells.size() == BoardCells) session->round.finished = true;
}

std::vector<std::string> AchievementManager::EndSession(const std::string& sessionId, SessionEnd end) {
    if (!IsActive(sessionId)) return {};
    if (end == SessionEnd::Abandoned ||
        (!session->IsClassic() && session->trainingResolved != session->start.totalQuestions)) {
        session.reset();
        return {};
    }

    auto next = *session;
    next.completed = true;
    auto result = Apply(sessionId + "/finish", std::nullopt, next);
    session.reset();
    if (!result) return {};
    return std::move(result->newUnlocks);
}

std::vector<AchievementState> AchievementManager::States() const {
    return AchievementRules::States(stored, session ? &*session : nullptr);
}

}
