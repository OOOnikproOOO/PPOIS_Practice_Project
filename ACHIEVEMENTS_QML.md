# Достижения в OwnGameGui

При запуске приложения C++ регистрирует объект `achievements` в контексте QML, рядом с `game`. Объект типа `AchievementModel` предоставляет данные только для чтения. Начислением занимается C++-модуль, подписанный на события игрового контроллера.

## Свойства и метод

| API | Значение |
|---|---|
| `all` | Все 26 записей в порядке каталога. |
| `unlocked` | Записи полученных достижений в порядке каталога. |
| `locked` | Записи ещё не полученных достижений. |
| `unlockedCount` | Количество полученных достижений. |
| `totalCount` | Количество записей в каталоге, включая «Коллекционера». |
| `completionPercent` | Доля полученных достижений в диапазоне от 0 до 100. Значение может быть дробным. |
| `storageError` | Текст текущей ошибки хранилища. Пустая строка означает, что текущей ошибки нет. |
| `storageEventsRejected` | Признак того, что в этом запуске хотя бы одна сессия прервала учёт достижений из-за отказа резервного журнала или исчерпания его ёмкости. Признак сохраняется до перезапуска. |
| `achievement(id)` | Запись по постоянному ID. Для неизвестного ID возвращает пустой объект. |

Свойства списков и итогов обновляются по сигналу `changed()`. Для реактивной привязки отдельной карточки используйте запись из `all`. Вызов метода `achievement(id)` подходит для обработчика действия или явного обновления по сигналу.

## Данные записи

| Поле | Тип в QML | Значение |
|---|---|---|
| `id` | `string` | Постоянный ID. |
| `name`, `description` | `string` | Название и условие получения на русском языке. |
| `category` | `string` | Код `basic`, `mastery`, `game`, `training` или `extra`. |
| `categoryName` | `string` | Название категории на русском языке. |
| `difficulty` | `string` | Код `easy`, `medium` или `hard`. |
| `difficultyName` | `string` | Название сложности на русском языке. |
| `progress`, `target` | `number` | Текущая и целевая величины в единицах условия. Для факта получения цель равна 1. |
| `unlocked` | `bool` | Признак получения. |
| `unlockedAt` | `Date` | Дата первой выдачи. Для закрытой записи значение отсутствует. |

Прогресс ограничен целевым значением. У закрытого достижения за тренировку прогресс может дойти до цели до перехода к итогам. Для решения о показе статуса используйте `unlocked`. Накопительные показатели сохраняются, а прогресс текущей серии, поля или тренировки может уменьшиться при смене игрового состояния.

## Сигналы

- `achievementUnlocked(achievement)` приходит один раз для каждого достижения, впервые записанного текущим экземпляром приложения. Одно игровое событие может привести к нескольким уведомлениям. При загрузке из БД список уже содержит предыдущие достижения.
- `progressChanged(id, progress, target)` приходит при изменении числового прогресса. При этом запись в модели уже обновлена.
- `changed()` сообщает об обновлении данных для привязок.
- `storageStatusChanged()` сообщает об изменении `storageError` или `storageEventsRejected`.

### Пример привязок и обработки событий

```qml
import QtQml

QtObject {
    property string selectedId: "correct_100"
    readonly property var selectedAchievement:
        achievements.all.find(entry => entry.id === selectedId)
    readonly property var earned: achievements.unlocked
    readonly property var remaining: achievements.locked
    readonly property string summary:
        achievements.unlockedCount + " из " + achievements.totalCount
        + " (" + achievements.completionPercent.toFixed(0) + "%)"

    function formattedDate(id) {
        const entry = achievements.achievement(id)
        if (!entry.unlocked || !entry.unlockedAt)
            return ""
        return Qt.formatDateTime(entry.unlockedAt, "dd.MM.yyyy HH:mm")
    }

    property Connections achievementEvents: Connections {
        target: achievements
        function onAchievementUnlocked(entry) {
            console.log("Получено достижение:", entry.name)
        }
        function onProgressChanged(id, progress, target) {
            console.log(id, progress, target)
        }
    }
}
```

## Постоянные ID каталога

| Категория | ID |
|---|---|
| Основные | `first_game`, `first_training`, `first_correct`, `correct_100`, `correct_500`, `correct_1000` |
| Мастерство | `correct_streak_5`, `correct_streak_10`, `perfect_training`, `perfect_topic`, `correct_topics_20` |
| Игровые ситуации | `first_cat_correct`, `cat_500_correct`, `all_cats_correct`, `score_comeback`, `game_score_5000`, `game_score_10000`, `complete_board` |
| Тренировка | `complete_review`, `perfect_review`, `complete_random_training`, `perfect_training_500` |
| Дополнительные | `wrong_streak_5`, `game_score_minus_3000`, `board_no_correct`, `collector` |

Модуль сохраняет единый локальный набор достижений в `achievements.db` внутри `QStandardPaths::AppLocalDataLocation`. Переименование игрока и очистка архива результатов не меняют этот набор. Время выдачи хранится в UTC, а отображение даты выбирает QML.

Файл `achievements.db.pending.db` хранит принятые игровые события до обработки. После блокировки основной БД события обрабатываются по порядку, в том числе после перезапуска. Повтор уже записанного события восстанавливает состояние сессии для проверки следующих условий без повторного начисления и без нового сигнала выдачи. Незавершённая сессия из прошлого запуска не переносит серию в новую игру.

Журнал вмещает до 4096 записей, включая резерв для завершения текущей сессии. Если журнал недоступен или заполнен, модуль сообщает об отказе через состояние модели и диагностику Qt. Учёт для затронутой сессии прерывается. Принятые ранее события остаются в журнале, а очередная сессия может начать учёт после восстановления записи.

Чтобы добавить условие в C++, зарегистрируйте запись с новым ID в каталоге `AchievementRules.cpp` и добавьте проверку на доступном прогрессе. Цель «Коллекционера» должна соответствовать количеству остальных записей каталога. Добавьте тесты порога и первого начисления. Существующие ID используются как ключи в SQLite и сохраняются при изменении отображаемого текста.
