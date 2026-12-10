#pragma once

#include <string>

namespace achievements {

enum class SessionKind { Classic, Training, RandomTraining, MistakesReview };
enum class SessionEnd { Finished, Abandoned };
enum class AnswerOutcome { Correct, Incorrect, Skipped };

struct SessionStart {
    std::string id;
    SessionKind kind;
    int totalQuestions;
};

struct AnswerEvent {
    int serial;
    int categoryId;
    int round;
    int cell;
    int cost;
    int score;
    bool special;
    AnswerOutcome outcome;
};

}
