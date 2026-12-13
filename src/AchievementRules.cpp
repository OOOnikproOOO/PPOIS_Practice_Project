#include "AchievementRules.h"

#include <algorithm>

namespace achievements {
namespace {

enum class Metric {
    GameFinished, TrainingFinished, CorrectAnswers, CorrectStreak, PerfectTraining,
    PerfectTopic, CorrectTopics, CorrectCat, CorrectHighCat, CorrectCats, Comeback,
    Score, Board, ReviewFinished, PerfectReview, RandomFinished, PerfectHighTraining,
    WrongStreak, Debt, BoardWithoutCorrect, Collection
};

struct Rule {
    Achievement achievement;
    Metric metric;
};

constexpr auto kBasic = Category::Basic;
constexpr auto kMastery = Category::Mastery;
constexpr auto kGame = Category::GameSituations;
constexpr auto kTraining = Category::Training;
constexpr auto kExtra = Category::Extra;
constexpr auto kEasy = Difficulty::Easy;
constexpr auto kMedium = Difficulty::Medium;
constexpr auto kHard = Difficulty::Hard;

constexpr Rule rules[] = {
    {{"first_game", "Первый шаг", "Завершить первую игру.", kBasic, kEasy, 1}, Metric::GameFinished},
    {{"first_training", "Ученик", "Завершить первую тренировку.", kBasic, kEasy, 1}, Metric::TrainingFinished},
    {{"first_correct", "В яблочко", "Дать первый правильный ответ.", kBasic, kEasy, 1}, Metric::CorrectAnswers},
    {{"correct_100", "Эрудит", "Дать суммарно 100 правильных ответов.", kBasic, kMedium, 100}, Metric::CorrectAnswers},
    {{"correct_500", "Профессор", "Дать суммарно 500 правильных ответов.", kBasic, kHard, 500}, Metric::CorrectAnswers},
    {{"correct_1000", "Магистр знаний", "Дать суммарно 1000 правильных ответов.", kBasic, kHard, 1000}, Metric::CorrectAnswers},
    {{"correct_streak_5", "На волне", "Ответить правильно на 5 вопросов подряд.", kMastery, kMedium, 5}, Metric::CorrectStreak},
    {{"correct_streak_10", "Неудержимый", "Ответить правильно на 10 вопросов подряд.", kMastery, kHard, 10}, Metric::CorrectStreak},
    {{"perfect_training", "Безупречный", "Пройти тренировку из минимум 10 вопросов без ошибок.", kMastery, kHard, MinimumPerfectTrainingLength}, Metric::PerfectTraining},
    {{"perfect_topic", "Знаток темы", "Правильно ответить на все 5 вопросов одной темы в игровом раунде.", kMastery, kMedium, QuestionsPerTopic}, Metric::PerfectTopic},
    {{"correct_topics_20", "Энциклопедист", "Правильно ответить на вопросы из 20 различных тем.", kMastery, kMedium, 20}, Metric::CorrectTopics},
    {{"first_cat_correct", "Кот в мешке", "Впервые правильно ответить на специальный вопрос «Кот в мешке».", kGame, kEasy, 1}, Metric::CorrectCat},
    {{"cat_500_correct", "Кто не рискует...", "Правильно ответить на «Кота в мешке» стоимостью 500 баллов.", kGame, kMedium, 1}, Metric::CorrectHighCat},
    {{"all_cats_correct", "Укротитель котов", "Правильно ответить на все 3 специальных вопроса одного раунда.", kGame, kHard, SpecialsPerRound}, Metric::CorrectCats},
    {{"score_comeback", "Возвращение в игру", "Выйти из отрицательного счёта в положительный в рамках одной игры.", kGame, kMedium, 1}, Metric::Comeback},
    {{"game_score_5000", "Богач", "Набрать 5000 баллов за одну игру.", kGame, kMedium, 5000}, Metric::Score},
    {{"game_score_10000", "Миллионер в душе", "Набрать 10 000 баллов за одну игру.", kGame, kHard, 10000}, Metric::Score},
    {{"complete_board", "До конца", "Полностью пройти одно игровое поле.", kGame, kMedium, BoardCells}, Metric::Board},
    {{"complete_review", "Работа над ошибками", "Впервые пройти тренировку в режиме повторения ошибок.", kTraining, kEasy, 1}, Metric::ReviewFinished},
    {{"perfect_review", "Ошибки исправлены", "Правильно ответить на все вопросы при повторении ошибок.", kTraining, kMedium, 1}, Metric::PerfectReview},
    {{"complete_random_training", "Испытание судьбы", "Завершить тренировку со случайными темами.", kTraining, kEasy, 1}, Metric::RandomFinished},
    {{"perfect_training_500", "Хардкор", "Пройти тренировку из минимум 10 вопросов стоимостью исключительно 500 баллов без ошибок.", kTraining, kHard, MinimumPerfectTrainingLength}, Metric::PerfectHighTraining},
    {{"wrong_streak_5", "Бывает и такое", "Дать 5 неправильных ответов подряд.", kExtra, kEasy, 5}, Metric::WrongStreak},
    {{"game_score_minus_3000", "Долговая яма", "Достичь счёта −3000 баллов или ниже.", kExtra, kMedium, 3000}, Metric::Debt},
    {{"board_no_correct", "Главное — участие", "Завершить полное игровое поле без единого правильного ответа.", kExtra, kMedium, BoardCells}, Metric::BoardWithoutCorrect},
    {{"collector", "Коллекционер", "Получить все остальные 25 достижений.", kExtra, kHard, 25}, Metric::Collection}
};

constexpr std::size_t ruleCount = sizeof(rules) / sizeof(rules[0]);
static_assert(rules[ruleCount - 1].metric == Metric::Collection);
static_assert(rules[ruleCount - 1].achievement.target == ruleCount - 1);
constexpr const auto& collector = rules[ruleCount - 1].achievement;

std::int64_t Collected(const StoredProgress& stored) {
    return std::count_if(rules, rules + ruleCount - 1, [&](const Rule& rule) {
        return stored.unlocks.count(rule.achievement.id) != 0;
    });
}

struct Evaluation {
    std::int64_t progress;
    bool canUnlock = true;
};

Evaluation Evaluate(Metric metric, const StoredProgress& stored, const SessionProgress& session) {
    const bool trainingFinished = !session.IsClassic() && session.completed;
    const bool trainingNoMistakes = session.trainingCorrect == session.trainingResolved;
    const auto boardResolved = static_cast<std::int64_t>(session.round.resolvedCells.size());

    switch (metric) {
    case Metric::GameFinished: return {session.IsClassic() && session.completed};
    case Metric::TrainingFinished: return {trainingFinished};
    case Metric::CorrectAnswers: return {stored.correctAnswers};
    case Metric::CorrectStreak: return {session.correctStreak};
    case Metric::PerfectTraining:
        return {trainingNoMistakes ? session.trainingCorrect : 0, trainingFinished};
    case Metric::PerfectTopic: {
        int best = 0;
        for (const auto& entry : session.round.correctByTopic) best = std::max(best, entry.second);
        return {best};
    }
    case Metric::CorrectTopics: return {static_cast<std::int64_t>(stored.correctTopics.size())};
    case Metric::CorrectCat: return {session.correctSpecial};
    case Metric::CorrectHighCat: return {session.correctSpecialAtHighestCost};
    case Metric::CorrectCats: return {session.round.correctSpecials};
    case Metric::Comeback: return {session.wasNegative && session.score > 0};
    case Metric::Score: return {session.score};
    case Metric::Board: return {boardResolved};
    case Metric::ReviewFinished:
        return {trainingFinished && session.start.kind == SessionKind::MistakesReview};
    case Metric::PerfectReview:
        return {trainingFinished && session.start.kind == SessionKind::MistakesReview && trainingNoMistakes};
    case Metric::RandomFinished:
        return {trainingFinished && session.start.kind == SessionKind::RandomTraining};
    case Metric::PerfectHighTraining:
        return {trainingNoMistakes && session.trainingAllHighestCost ? session.trainingCorrect : 0,
                trainingFinished};
    case Metric::WrongStreak: return {session.wrongStreak};
    case Metric::Debt: return {-static_cast<std::int64_t>(session.score)};
    case Metric::BoardWithoutCorrect: return {session.round.correct == 0 ? boardResolved : 0};
    case Metric::Collection: return {Collected(stored)};
    }
    return {0};
}

}

std::vector<std::string> AchievementRules::NewUnlocks(const StoredProgress& stored,
                                                      const SessionProgress& session) {
    std::vector<std::string> ids;
    for (auto rule = rules; rule != rules + ruleCount - 1; ++rule) {
        const auto& definition = rule->achievement;
        if (stored.unlocks.count(definition.id)) continue;
        const auto result = Evaluate(rule->metric, stored, session);
        if (result.canUnlock && result.progress >= definition.target) ids.emplace_back(definition.id);
    }
    if (!stored.unlocks.count(collector.id) &&
        Collected(stored) + static_cast<std::int64_t>(ids.size()) == collector.target) {
        ids.emplace_back(collector.id);
    }
    return ids;
}

std::vector<AchievementState> AchievementRules::States(const StoredProgress& stored,
                                                       const SessionProgress* session) {
    std::vector<AchievementState> result;
    result.reserve(ruleCount);
    const SessionProgress empty{};
    const auto& current = session ? *session : empty;
    for (const auto& rule : rules) {
        const auto& definition = rule.achievement;
        const auto unlock = stored.unlocks.find(definition.id);
        const bool unlocked = unlock != stored.unlocks.end();
        const auto progress = Evaluate(rule.metric, stored, current).progress;
        result.push_back({definition, unlocked ? definition.target : std::clamp(progress, std::int64_t{0}, definition.target),
                          unlocked ? std::optional<std::int64_t>(unlock->second) : std::nullopt});
    }
    return result;
}

}
