#pragma once

#include "AchievementRepository.h"
#include "AchievementRules.h"

namespace achievements {

class AchievementManager {
public:
    explicit AchievementManager(AchievementRepository& repository);

    void BeginSession(SessionStart start);
    void BeginRound(const std::string& sessionId, int round);
    std::vector<std::string> RecordAnswer(const std::string& sessionId, const AnswerEvent& event);
    void FinishRound(const std::string& sessionId, int round);
    std::vector<std::string> EndSession(const std::string& sessionId, SessionEnd end);
    std::vector<AchievementState> States() const;

private:
    friend class AchievementStorage;
    std::vector<std::string> RecordAnswer(const std::string& sessionId, const AnswerEvent& event,
                                          bool restoreCommittedAnswer);
    bool IsActive(const std::string& sessionId) const;
    std::optional<AchievementCommit> Apply(const std::string& eventId, std::optional<int> correctTopic,
                                            const SessionProgress& next);

    AchievementRepository& repository;
    StoredProgress stored;
    std::optional<SessionProgress> session;
};

}
