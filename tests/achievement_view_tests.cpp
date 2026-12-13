#include <gtest/gtest.h>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickWindow>
#include <QQuickItem>
#include <QJSValue>
#include <QTemporaryDir>
#include <QSettings>
#include <QTest>
#include <QDir>
#include "GameController.h"
#include "AchievementIntegration.h"

namespace {
int EntryCount(QObject* screen) {
    auto entries=screen->property("entries");
    return entries.metaType()==QMetaType::fromType<QJSValue>() ? entries.value<QJSValue>().toVariant().toList().size() : entries.toList().size();
}
}
TEST(AchievementView, CatalogFilteringUnlockNotificationAndReload) {
    QSettings().clear(); QTemporaryDir directory; ASSERT_TRUE(directory.isValid());
    const auto path=directory.filePath("achievements.db");
    {
        GameController game; game.setAudio(false,false,0.2,0.4); game.setEffects(false);
        AchievementIntegration integration(game,path);
        QQmlApplicationEngine engine; QStringList warnings;
        QObject::connect(&engine,&QQmlEngine::warnings,[&](const QList<QQmlError>& errors){for(const auto& e:errors) warnings<<e.toString();});
        engine.rootContext()->setContextProperty("game",&game);
        engine.rootContext()->setContextProperty("achievements",&integration.Model());
        engine.load(QUrl("qrc:/gui/qml/Main.qml")); ASSERT_EQ(engine.rootObjects().size(),1);
        auto window=qobject_cast<QQuickWindow*>(engine.rootObjects().front()); ASSERT_NE(window,nullptr);
        auto capture=[&](const QString& name){ QTest::qWait(400); auto destination=qEnvironmentVariable("OWNGAME_SCREENSHOT_DIR"); if(!destination.isEmpty()){QDir().mkpath(destination);EXPECT_TRUE(window->grabWindow().save(destination+"/"+name+".png"));} };
        auto button=window->findChild<QQuickItem*>("achievementsButton"); ASSERT_NE(button,nullptr);
        QTest::qWait(200); QTest::mouseClick(window,Qt::LeftButton,Qt::NoModifier,button->mapToScene(QPointF(button->width()/2,button->height()/2)).toPoint());
        EXPECT_EQ(window->property("page").toString(),"achievements");
        auto screen=window->findChild<QObject*>("achievementScreen"); ASSERT_NE(screen,nullptr);
        EXPECT_EQ(EntryCount(screen),26); capture("achievements-catalog");
        screen->setProperty("selectedFilter",1); EXPECT_EQ(EntryCount(screen),0); capture("achievements-empty");
        screen->setProperty("selectedFilter",0); screen->setProperty("query",QString::fromUtf8("Эрудит")); EXPECT_EQ(EntryCount(screen),1);
        screen->setProperty("query","no-such-achievement"); EXPECT_EQ(EntryCount(screen),0); screen->setProperty("query","");
        game.startTraining("Тест",{1},100,100,1); game.submit(game.state()["primaryAnswer"].toString());
        QTRY_VERIFY(integration.Model().unlockedCount()>0);
        auto toast=window->findChild<QQuickItem*>("achievementToast"); ASSERT_NE(toast,nullptr); EXPECT_TRUE(toast->isVisible()); capture("achievement-notification");
        game.advance(); window->setProperty("page","achievements"); screen->setProperty("selectedFilter",1);
        QTRY_COMPARE(EntryCount(screen),integration.Model().unlockedCount()); capture("achievements-earned");
        EXPECT_TRUE(warnings.isEmpty())<<warnings.join("\n").toStdString();
    }
    GameController restored; AchievementIntegration saved(restored,path);
    EXPECT_GT(saved.Model().unlockedCount(),0);
}
