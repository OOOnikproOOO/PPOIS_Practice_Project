#include <gtest/gtest.h>
#include <algorithm>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickWindow>
#include <QQuickItem>
#include <QJSValue>
#include <QTemporaryDir>
#include <QSettings>
#include <QTest>
#include <QWheelEvent>
#include <QDir>
#include "GameController.h"
#include "AchievementIntegration.h"
#include "CatCompanion.h"
#include "AchievementRules.h"

namespace {
QQuickItem* FindVisualItem(QQuickItem* root, const QString& name) {
    if (root->objectName() == name) return root;
    for (auto child : root->childItems())
        if (auto match = FindVisualItem(child, name)) return match;
    return nullptr;
}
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
        AchievementIntegration integration(game,path); CatCompanion companion(integration.Model());
        QQmlApplicationEngine engine; QStringList warnings;
        QObject::connect(&engine,&QQmlEngine::warnings,[&](const QList<QQmlError>& errors){for(const auto& e:errors) warnings<<e.toString();});
        engine.rootContext()->setContextProperty("game",&game); engine.rootContext()->setContextProperty("companion",&companion);
        engine.rootContext()->setContextProperty("achievements",&integration.Model());
        engine.load(QUrl("qrc:/gui/qml/Main.qml")); ASSERT_EQ(engine.rootObjects().size(),1);
        auto window=qobject_cast<QQuickWindow*>(engine.rootObjects().front()); ASSERT_NE(window,nullptr);
        auto capture=[&](const QString& name){ QTest::mouseMove(window,QPoint(640,90)); QTest::qWait(400); auto destination=qEnvironmentVariable("OWNGAME_SCREENSHOT_DIR"); if(!destination.isEmpty()){QDir().mkpath(destination);EXPECT_TRUE(window->grabWindow().save(destination+"/"+name+".png"));} };
        auto button=window->findChild<QQuickItem*>("achievementsButton"); ASSERT_NE(button,nullptr);
        QTest::qWait(200);
        auto menuCat=window->findChild<QQuickItem*>("menuCat"); ASSERT_NE(menuCat,nullptr);
        QTest::mouseClick(window,Qt::LeftButton,Qt::NoModifier,menuCat->mapToScene(QPointF(menuCat->width()/2,menuCat->height()/2)).toPoint());
        EXPECT_EQ(companion.clicks(),1);
        QTest::mouseClick(window,Qt::LeftButton,Qt::NoModifier,button->mapToScene(QPointF(button->width()/2,button->height()/2)).toPoint());
        EXPECT_EQ(window->property("page").toString(),"achievements");
        auto screen=window->findChild<QObject*>("achievementScreen"); ASSERT_NE(screen,nullptr);
        EXPECT_EQ(screen->property("chapters").value<QJSValue>().toVariant().toList().size(),9); capture("achievement-categories");
        auto categoryFlick=window->findChild<QObject*>("categoryFlick"); ASSERT_NE(categoryFlick,nullptr);
        EXPECT_GT(categoryFlick->property("contentHeight").toReal(),categoryFlick->property("height").toReal());
        QWheelEvent wheel(QPointF(600,400),window->mapToGlobal(QPoint(600,400)),QPoint(),QPoint(0,-120),Qt::NoButton,Qt::NoModifier,Qt::NoScrollPhase,false);
        QCoreApplication::sendEvent(window,&wheel);
        QTRY_VERIFY(categoryFlick->property("contentY").toReal()>0);

        categoryFlick->setProperty("contentY",categoryFlick->property("contentHeight").toReal()-categoryFlick->property("height").toReal()); capture("achievement-categories-bottom");
        screen->setProperty("chapter","pirate"); EXPECT_EQ(EntryCount(screen),3); capture("pirate-collection");
        screen->setProperty("chapter","scholar"); EXPECT_EQ(EntryCount(screen),3); capture("scholar-collection");
        screen->setProperty("chapter","basic"); EXPECT_EQ(EntryCount(screen),4); capture("achievement-stages");
        screen->setProperty("chapter","pet"); EXPECT_EQ(EntryCount(screen),2);
        QSettings().setValue("cat/dressed",true); for(int i=0;i<100;++i) companion.pet(); EXPECT_EQ(companion.clicks(),100); capture("achievement-pet-stars");
        EXPECT_TRUE(companion.equip("outfit:none")); EXPECT_TRUE(companion.equip("head:tophat"));
        EXPECT_FALSE(companion.equip("head:laurel"));
        screen->setProperty("wardrobeOpen",true); capture("cat-wardrobe");
        auto headTab=FindVisualItem(window->contentItem(),"wardrobeTab_head"); ASSERT_NE(headTab,nullptr);
        QTest::mouseClick(window,Qt::LeftButton,Qt::NoModifier,headTab->mapToScene(QPointF(headTab->width()/2,headTab->height()/2)).toPoint());
        EXPECT_EQ(screen->property("wardrobeSlot").toString(),"head"); capture("cat-headgear");
        auto faceTab=FindVisualItem(window->contentItem(),"wardrobeTab_face"); ASSERT_NE(faceTab,nullptr);
        QTest::mouseClick(window,Qt::LeftButton,Qt::NoModifier,faceTab->mapToScene(QPointF(faceTab->width()/2,faceTab->height()/2)).toPoint());
        EXPECT_EQ(screen->property("wardrobeSlot").toString(),"face"); capture("cat-accessories");
        screen->setProperty("previewHead","none"); screen->setProperty("previewFace","eyepatch"); screen->setProperty("previewOutfit","bandana"); capture("bandana-pirate-preview");
        screen->setProperty("previewFace","glasses"); screen->setProperty("previewOutfit","collar"); capture("collar-preview");
        screen->setProperty("previewOutfit","none");
        screen->setProperty("previewHead","tophat"); screen->setProperty("previewFace","none");
        // Try locked rewards with full-card clicks; only Save can change the menu cat.
        QTest::mouseClick(window,Qt::LeftButton,Qt::NoModifier,headTab->mapToScene(QPointF(headTab->width()/2,headTab->height()/2)).toPoint());
        auto locked=FindVisualItem(window->contentItem(),"wardrobeItem_head_laurel"); ASSERT_NE(locked,nullptr);
        QTest::mouseClick(window,Qt::LeftButton,Qt::NoModifier,locked->mapToScene(QPointF(locked->width()/2,locked->height()/2)).toPoint());
        auto save=FindVisualItem(window->contentItem(),"saveCatLook"); ASSERT_NE(save,nullptr);
        EXPECT_EQ(screen->property("previewHead").toString(),"laurel"); EXPECT_FALSE(save->isEnabled());
        QTest::mouseMove(window,save->mapToScene(QPointF(save->width()/2,save->height()/2)).toPoint()); QTest::qWait(150);
        EXPECT_FALSE(save->property("hovered").toBool());
        EXPECT_EQ(companion.head(),"tophat"); capture("cat-locked-preview");
        auto empty=FindVisualItem(window->contentItem(),"wardrobeItem_head_none"); ASSERT_NE(empty,nullptr);
        QTest::mouseClick(window,Qt::LeftButton,Qt::NoModifier,empty->mapToScene(QPointF(empty->width()/2,empty->height()/2)).toPoint());
        EXPECT_EQ(companion.head(),"tophat"); EXPECT_TRUE(save->isEnabled()); capture("cat-save-preview");
        QTest::mouseClick(window,Qt::LeftButton,Qt::NoModifier,save->mapToScene(QPointF(save->width()/2,save->height()/2)).toPoint());
        EXPECT_EQ(companion.head(),"none"); EXPECT_FALSE(save->isEnabled());
        screen->setProperty("previewHead","scholar");
        window->setProperty("page","menu");
        QTest::mouseClick(window,Qt::LeftButton,Qt::NoModifier,button->mapToScene(QPointF(button->width()/2,button->height()/2)).toPoint());
        EXPECT_EQ(window->property("page").toString(),"achievements");
        EXPECT_FALSE(screen->property("wardrobeOpen").toBool()); EXPECT_TRUE(screen->property("chapter").toString().isEmpty());
        EXPECT_EQ(screen->property("previewHead").toString(),"none"); EXPECT_EQ(companion.head(),"none");
        EXPECT_TRUE(companion.saveLook("tophat","none","none"));
        // A gong ducks the music for its initial strike, without waiting for its long tail.
        game.setAudio(false,true,0.2,0.4); ASSERT_TRUE(QMetaObject::invokeMethod(&game,"modeFinished"));
        EXPECT_TRUE(window->property("gongDucking").toBool()); QTest::qWait(1750); EXPECT_TRUE(window->property("gongDucking").toBool());
        QTRY_VERIFY_WITH_TIMEOUT(!window->property("gongDucking").toBool(),500);
        game.setAudio(false,false,0.2,0.4);
        game.startTraining("Тест",{1},100,100,1); game.submit(game.state()["primaryAnswer"].toString());
        QTRY_VERIFY(integration.Model().unlockedCount()>0);
        auto toast=window->findChild<QQuickItem*>("achievementToast"); ASSERT_NE(toast,nullptr); EXPECT_TRUE(toast->isVisible()); capture("achievement-notification");
        game.advance(); window->setProperty("page","achievements"); screen->setProperty("wardrobeOpen",false); screen->setProperty("chapter","basic");
        EXPECT_EQ(EntryCount(screen),4); capture("achievements-earned");
        EXPECT_TRUE(warnings.isEmpty())<<warnings.join("\n").toStdString();
    }
    GameController restored; AchievementIntegration saved(restored,path);
    EXPECT_GT(saved.Model().unlockedCount(),0); CatCompanion restoredCat(saved.Model()); EXPECT_EQ(restoredCat.clicks(),100); EXPECT_EQ(restoredCat.head(),"tophat"); EXPECT_EQ(restoredCat.outfit(),"none");
}

TEST(CatCompanion, LockedRewardsAndCategoryCompletion) {
    QSettings().clear(); AchievementModel model; CatCompanion cat(model);
    EXPECT_FALSE(cat.equip("head:laurel")); EXPECT_FALSE(cat.equip("outfit:bow"));
    EXPECT_FALSE(cat.equip("outfit:bandana"));
    auto states=achievements::AchievementRules::States({},nullptr);
    for(auto& state:states) if(state.definition.category==achievements::Category::Basic) state.unlockedAtUtcMs=123;
    model.Update(states,{}); EXPECT_TRUE(cat.equip("outfit:bow"));
    EXPECT_FALSE(cat.equip("head:laurel"));
    QSettings().setValue("cat/dressed",true); for(int i=0;i<101;++i) cat.pet(); EXPECT_EQ(cat.clicks(),100);
    EXPECT_TRUE(cat.equip("head:tophat"));
    for(const auto& slot:{"head","face","outfit"}) {
        bool reachedLocked=false;
        for(const auto& value:cat.wardrobe()) {
            const auto item=value.toMap(); if(item["slot"]!=slot) continue;
            if(item["unlocked"].toBool()) EXPECT_FALSE(reachedLocked);
            else reachedLocked=true;
        }
    }
    EXPECT_FALSE(cat.equip("invalid"));
}

TEST(CatCompanion, LegacyWardrobeMigratesAndEmptyChoicesComeFirst) {
    QSettings settings; settings.clear();
    settings.setValue("cat/head","antenna"); settings.setValue("cat/outfit","scarf");
    settings.setValue("cat/clicks",100); settings.setValue("cat/dressed",true);
    AchievementModel model; CatCompanion migrated(model);
    EXPECT_EQ(migrated.head(),"tophat"); EXPECT_EQ(migrated.outfit(),"none");
    EXPECT_EQ(migrated.clicks(),100);
    for (const auto& slot : {"head","face","outfit"}) {
        bool first=true;
        for (const auto& value : migrated.wardrobe()) {
            const auto item=value.toMap();
            if(item["slot"]==slot && first) { EXPECT_EQ(item["id"].toString(),"none"); first=false; }
        }
        EXPECT_FALSE(first);
    }
    settings.setValue("cat/outfit","sweater"); CatCompanion robed(model);
    EXPECT_EQ(robed.outfit(),"none");
    settings.setValue("cat/outfit","kimono"); CatCompanion converted(model);
    EXPECT_EQ(converted.outfit(),"none");
    settings.setValue("cat/head","crown"); CatCompanion winner(model);
    EXPECT_EQ(winner.head(),"laurel");
    settings.setValue("cat/head","headphones"); CatCompanion learner(model);
    EXPECT_EQ(learner.head(),"none"); EXPECT_EQ(learner.face(),"eyepatch");
    auto states=achievements::AchievementRules::States({},nullptr);
    for(auto& state:states) state.unlockedAtUtcMs=123;
    model.Update(states,{});
    for(const auto& value:learner.wardrobe()) {
        const auto item=value.toMap();
        EXPECT_TRUE(item["unlocked"].toBool());
        EXPECT_TRUE(learner.equip(item["slot"].toString()+":"+item["id"].toString()));
    }
    EXPECT_FALSE(learner.equip("head:antenna"));
    EXPECT_FALSE(learner.equip("head:headphones"));
    EXPECT_FALSE(learner.equip("outfit:scarf"));
}

TEST(CatArtwork, WardrobeLookbook) {
    QQmlApplicationEngine engine; QStringList warnings;
    QObject::connect(&engine,&QQmlEngine::warnings,[&](const QList<QQmlError>& errors){for(const auto& e:errors) warnings<<e.toString();});
    engine.loadData(R"qml(
        import QtQuick
        import QtQuick.Window
        import "qrc:/gui/qml"
        Window {
            width:1200;height:510;visible:true;color:"#0b1638"
            property var looks: []
            FontLoader { id: titleFont;source:"qrc:/gui/assets/Oswald.ttf" }
            Row {x:15;y:12;spacing:10
                Repeater {model:looks
                    Rectangle {required property var modelData;width:383;height:485;color:"#10213d";border.color:"#475b76"
                        Cat {x:17;y:2;width:350;height:390;animated:false;headGear:parent.modelData.head||"none";faceGear:parent.modelData.face||"none";outfitGear:parent.modelData.outfit||"none"}
                        Text {x:8;y:410;width:367;text:parent.modelData.name;color:"#eee1a5";font.family:titleFont.name;font.pixelSize:29;horizontalAlignment:Text.AlignHCenter;wrapMode:Text.WordWrap}
                    }
                }
            }
        }
    )qml");
    ASSERT_EQ(engine.rootObjects().size(),1);
    auto window=qobject_cast<QQuickWindow*>(engine.rootObjects().front()); ASSERT_NE(window,nullptr);
    const QList<QVariantList> groups={
        {QVariantMap{{"name","Колпак звездочёта"},{"head","wizard"}},QVariantMap{{"name","Цилиндр фокусника"},{"head","tophat"}},QVariantMap{{"name","Колпак с мантией"},{"head","wizard"},{"outfit","cape"}}},
        {QVariantMap{{"name","Академическая шапочка"},{"head","scholar"}},QVariantMap{{"name","Цилиндр фокусника"},{"head","tophat"}},QVariantMap{{"name","Лавровый венок"},{"head","laurel"}}},
        {QVariantMap{{"name","Бандана авантюриста"},{"outfit","bandana"}},QVariantMap{{"name","Бабочка эрудита"},{"outfit","bow"}},QVariantMap{{"name","Мантия коллекционера"},{"outfit","cape"}}},
        {QVariantMap{{"name","Очки профессора"},{"face","glasses"}},QVariantMap{{"name","Повязка искателя знаний"},{"face","eyepatch"}},QVariantMap{{"name","Без вещей"},{"head","none"}}},
        {QVariantMap{{"name","Воротничок ведущего"},{"outfit","collar"}},QVariantMap{{"name","С очками"},{"outfit","collar"},{"face","glasses"}},QVariantMap{{"name","С лавровым венком"},{"outfit","collar"},{"head","laurel"}}}
    };
    for(int i=0;i<groups.size();++i) {
        window->setProperty("looks",groups[i]); QTest::qWait(400);
        const auto destination=qEnvironmentVariable("OWNGAME_SCREENSHOT_DIR");
        if(!destination.isEmpty()) { QDir().mkpath(destination); EXPECT_TRUE(window->grabWindow().save(destination+QString("/cat-looks-%1.png").arg(i+1))); }
    }
    EXPECT_TRUE(warnings.isEmpty())<<warnings.join("\n").toStdString();
}

TEST(AchievementView, CountersBecomeDatesOnlyAfterEveryStageIsComplete) {
    AchievementModel model; QQmlApplicationEngine engine; QStringList warnings;
    QObject::connect(&engine,&QQmlEngine::warnings,[&](const QList<QQmlError>& errors){for(const auto& e:errors) warnings<<e.toString();});
    engine.rootContext()->setContextProperty("catalog",&model);
    engine.loadData(R"qml(
        import QtQuick
        import QtQuick.Window
        import "qrc:/gui/qml"
        Window { width:1280;height:720;visible:true;color:"#0b1638"
            FontLoader {id:f;source:"qrc:/gui/assets/Oswald.ttf"}
            AchievementScreen {objectName:"catalogScreen";x:50;y:50;width:1168;height:600;achievementModel:catalog;chapter:"basic"}
        }
    )qml");
    ASSERT_EQ(engine.rootObjects().size(),1);
    auto window=qobject_cast<QQuickWindow*>(engine.rootObjects().front()); ASSERT_NE(window,nullptr);
    auto screen=window->findChild<QObject*>("catalogScreen"); ASSERT_NE(screen,nullptr);
    auto entries=[&]{return screen->property("entries").value<QJSValue>().toVariant().toList();};
    auto find=[&](const QString& id){for(auto entry:entries())if(entry.toMap()["id"]==id)return entry.toMap();return QVariantMap{};};
    EXPECT_EQ(find("knowledge")["statusText"].toString(),"0 / 100");
    auto states=achievements::AchievementRules::States({},nullptr);
    for(auto& state:states) {
        if(state.definition.id=="correct_100") {state.progress=100;state.unlockedAtUtcMs=1704326400000LL;}
        if(state.definition.id=="correct_500") state.progress=120;
    }
    model.Update(states,{});
    EXPECT_FALSE(find("knowledge")["completed"].toBool());
    EXPECT_EQ(find("knowledge")["statusText"].toString(),"120 / 500");
    for(auto& state:states) {
        if(state.definition.id=="correct_500") {state.progress=500;state.unlockedAtUtcMs=1704153600000LL;}
        if(state.definition.id=="correct_1000") {state.progress=1000;state.unlockedAtUtcMs=1704240000000LL;}
    }
    model.Update(states,{});
    EXPECT_TRUE(find("knowledge")["completed"].toBool());
    // Latest acquisition date wins even when saved stage dates arrive out of order.
    EXPECT_EQ(find("knowledge")["statusText"].toString(),"04.01.2024");
    QTest::qWait(100);
    auto status=FindVisualItem(window->contentItem(),"achievementStatus_knowledge"); ASSERT_NE(status,nullptr);
    EXPECT_EQ(status->property("text").toString(),"04.01.2024");
    screen->setProperty("chapter","basic");
    auto basic=entries(); ASSERT_FALSE(basic.empty());
    EXPECT_EQ(basic.front().toMap()["statusText"].toString(),"0 / 1");
    for(auto& state:states) if(state.definition.id==basic.front().toMap()["id"].toString().toStdString()) {state.progress=1;state.unlockedAtUtcMs=1704240000000LL;}
    model.Update(states,{});
    EXPECT_EQ(entries().front().toMap()["statusText"].toString(),"03.01.2024");
    qreal sharedHeight=0;
    for (const auto& category : {"basic","mastery","game","training","extra","pet"}) {
        screen->setProperty("chapter",category); QTest::qWait(50);
        for (const auto& entry : entries()) {
            const auto id=entry.toMap()["id"].toString();
            auto card=FindVisualItem(window->contentItem(),"achievementCard_"+id); ASSERT_NE(card,nullptr);
            if(!sharedHeight) sharedHeight=card->height();
            EXPECT_EQ(card->height(),sharedHeight); EXPECT_LE(card->height(),110);
            for(const auto& prefix : {"achievementStars_","achievementCopy_","achievementStatus_"}) {
                auto item=FindVisualItem(window->contentItem(),QString(prefix)+id); ASSERT_NE(item,nullptr);
                EXPECT_NEAR(item->y()+item->height()/2,card->height()/2,0.5);
                EXPECT_GE(item->y(),8); EXPECT_LE(item->y()+item->height(),card->height()-8);
            }
            auto copy=FindVisualItem(window->contentItem(),"achievementCopy_"+id);
            for(auto child:copy->childItems()) EXPECT_LE(child->property("contentHeight").toReal(),child->height()+1);
        }
    }

    EXPECT_TRUE(warnings.isEmpty())<<warnings.join("\n").toStdString();
}

TEST(CatCompanion, LockedLookIsRejectedWithoutSavingAnySlotsOrFashionBadge) {
    QSettings().clear(); AchievementModel model; CatCompanion cat(model);
    EXPECT_FALSE(cat.saveLook("none","glasses","bandana"));
    EXPECT_EQ(cat.head(),"scholar"); EXPECT_EQ(cat.face(),"none"); EXPECT_EQ(cat.outfit(),"none");
    EXPECT_FALSE(QSettings().value("cat/dressed",false).toBool());
    auto unlocked=achievements::AchievementRules::States({},nullptr); for(auto& state:unlocked) state.unlockedAtUtcMs=123; model.Update(unlocked,{});
    EXPECT_TRUE(cat.saveLook("none","none","bandana"));
    EXPECT_EQ(cat.head(),"none"); EXPECT_EQ(cat.outfit(),"bandana");
    EXPECT_TRUE(QSettings().value("cat/dressed",false).toBool());
    EXPECT_FALSE(cat.saveLook("invented","none","none"));
    CatCompanion restored(model); EXPECT_EQ(restored.head(),"none"); EXPECT_EQ(restored.outfit(),"bandana");
}

TEST(AchievementToast, NoticesDisappearAutomaticallyAfterTwoSecondsInOrder) {
    QQmlApplicationEngine engine;
    engine.loadData(R"qml(
        import QtQuick
        import QtQuick.Window
        import "qrc:/gui/qml"
        Window {width:600;height:180;visible:true
            AchievementToast {id:notice;objectName:"notice"}
            function sendNotices() {notice.enqueue({id:"first",name:"Первое"});notice.enqueue({id:"second",name:"Второе"})}
        }
    )qml");
    ASSERT_EQ(engine.rootObjects().size(),1);
    auto window=qobject_cast<QQuickWindow*>(engine.rootObjects().front()); ASSERT_NE(window,nullptr);
    auto notice=window->findChild<QQuickItem*>("notice"); ASSERT_NE(notice,nullptr);
    ASSERT_TRUE(QMetaObject::invokeMethod(window,"sendNotices"));
    auto currentId=[&]{return notice->property("current").value<QJSValue>().property("id").toString();};
    EXPECT_EQ(currentId(),"first"); EXPECT_EQ(FindVisualItem(window->contentItem(),"dismissAchievement"),nullptr);
    QTest::qWait(1700); EXPECT_TRUE(notice->isVisible()); EXPECT_EQ(currentId(),"first");
    QTRY_COMPARE_WITH_TIMEOUT(currentId(),"second",700);
    QTest::qWait(1700); EXPECT_TRUE(notice->isVisible());
    QTRY_VERIFY_WITH_TIMEOUT(!notice->isVisible(),700);
}

TEST(CatCompanion, NewCollectionsUnlockOnlyAfterAllTheirChallengesAndSurviveReload) {
    QSettings().clear(); AchievementModel model; CatCompanion cat(model);
    EXPECT_FALSE(cat.saveLook("none","none","bandana")); EXPECT_FALSE(cat.saveLook("none","none","collar"));
    auto states=achievements::AchievementRules::States({},nullptr);
    const std::vector<std::string> pirate={"first_cat_correct","complete_random_training","cat_500_correct","game_score_5000","complete_board","all_cats_correct"};
    for(auto& state:states) if(state.definition.id==pirate.front()) state.unlockedAtUtcMs=123;
    model.Update(states,{}); EXPECT_FALSE(cat.saveLook("none","none","bandana"));
    for(auto& state:states) if(std::find(pirate.begin(),pirate.end(),state.definition.id)!=pirate.end()) state.unlockedAtUtcMs=123;
    model.Update(states,{}); EXPECT_TRUE(cat.saveLook("none","none","bandana")); EXPECT_FALSE(cat.saveLook("none","none","collar"));
    for(const auto& item:cat.badges()) if(item.toMap()["category"]=="pirate") EXPECT_TRUE(item.toMap()["unlockedAt"].isValid());
    AchievementModel reloadedModel; CatCompanion reloaded(reloadedModel); EXPECT_EQ(reloaded.outfit(),"bandana");
    for(auto& state:states) state.unlockedAtUtcMs=123;
    model.Update(states,{}); EXPECT_TRUE(cat.saveLook("none","none","collar"));
}

TEST(CatCompanion, CollectorStagesExcludeThemselvesAndKeepTheirAcquisitionDates) {
    QSettings().clear(); AchievementModel model; CatCompanion cat(model);
    auto states=achievements::AchievementRules::States({},nullptr);
    auto find=[&](const QString& id){for(auto value:cat.badges())if(value.toMap()["id"]==id)return value.toMap();return QVariantMap{};};
    EXPECT_EQ(find("collector_5")["progress"].toInt(),0);
    for(int i=0;i<5;++i) states[i].unlockedAtUtcMs=123;
    model.Update(states,{});
    EXPECT_TRUE(find("collector_5")["unlocked"].toBool());
    EXPECT_FALSE(find("collector_10")["unlocked"].toBool());
    EXPECT_EQ(find("collector_10")["progress"].toInt(),6); // five core badges plus «Первая искра», not the collector stage
    const auto firstDate=find("collector_5")["unlockedAt"];
    for(int i=0;i<9;++i) states[i].unlockedAtUtcMs=123;
    model.Update(states,{}); EXPECT_TRUE(find("collector_10")["unlocked"].toBool()); EXPECT_FALSE(find("collector_20")["unlocked"].toBool());
    for(auto& state:states) state.unlockedAtUtcMs=123;
    model.Update(states,{}); EXPECT_TRUE(find("collector_20")["unlocked"].toBool());
    EXPECT_EQ(find("collector_5")["unlockedAt"],firstDate);
    AchievementModel savedModel; CatCompanion restored(savedModel);
    for(const auto& value:restored.badges()) if(value.toMap()["id"].toString().startsWith("collector_")) EXPECT_TRUE(value.toMap()["unlocked"].toBool());
}

TEST(AchievementView, StarWardrobeAndMediaQuestionsHaveSeparateLayoutRegions) {
    QSettings().clear();GameController game;game.setAudio(false,false,0.2,0.4);game.setEffects(false);
    AchievementModel model;CatCompanion companion(model);
    EXPECT_FALSE(companion.saveLook("wizard","none","none"));
    auto states=achievements::AchievementRules::States({},nullptr);for(auto& state:states)state.unlockedAtUtcMs=123;model.Update(states,{});
    EXPECT_TRUE(companion.saveLook("wizard","none","cape"));
    QQmlApplicationEngine engine;QStringList warnings;
    QObject::connect(&engine,&QQmlEngine::warnings,[&](const QList<QQmlError>& errors){for(const auto& e:errors)warnings<<e.toString();});
    engine.rootContext()->setContextProperty("game",&game);engine.rootContext()->setContextProperty("companion",&companion);engine.rootContext()->setContextProperty("achievements",&model);
    engine.load(QUrl("qrc:/gui/qml/Main.qml"));ASSERT_EQ(engine.rootObjects().size(),1);
    auto window=qobject_cast<QQuickWindow*>(engine.rootObjects().front());ASSERT_NE(window,nullptr);
    auto capture=[&](const QString& name){QTest::mouseMove(window,QPoint(640,90));QTest::qWait(350);auto dir=qEnvironmentVariable("OWNGAME_SCREENSHOT_DIR");if(!dir.isEmpty()){QDir().mkpath(dir);EXPECT_TRUE(window->grabWindow().save(dir+"/"+name+".png"));}};
    auto divider=window->findChild<QQuickItem*>("footerDivider");auto mainContent=window->findChild<QQuickItem*>("mainContent");ASSERT_NE(divider,nullptr);ASSERT_NE(mainContent,nullptr);
    EXPECT_LT(divider->parentItem()->childItems().indexOf(divider),divider->parentItem()->childItems().indexOf(mainContent));
    capture("star-menu");window->setProperty("page","achievements");auto screen=window->findChild<QObject*>("achievementScreen");ASSERT_NE(screen,nullptr);screen->setProperty("chapter","star");EXPECT_EQ(EntryCount(screen),3);capture("star-category");
    screen->setProperty("wardrobeOpen",true);screen->setProperty("wardrobeSlot","head");capture("star-wardrobe");screen->setProperty("previewHead","tophat");capture("magician-wardrobe");screen->setProperty("previewHead","wizard");
    game.startTraining("Тест",{17},100,200,2);ASSERT_EQ(game.state()["kind"].toString(),"audio");
    auto rotation=window->findChild<QObject*>("noteRotation");ASSERT_NE(rotation,nullptr);rotation->setProperty("angle",73);
    game.revealAnswer();game.advance();EXPECT_EQ(rotation->property("angle").toReal(),0);
    capture("audio-question-layout");
    auto media=window->findChild<QQuickItem*>("questionMedia");auto text=window->findChild<QQuickItem*>("questionText");auto controls=window->findChild<QQuickItem*>("audioControls");auto answer=window->findChild<QQuickItem*>("answerRow");
    ASSERT_NE(media,nullptr);ASSERT_NE(text,nullptr);ASSERT_NE(controls,nullptr);ASSERT_NE(answer,nullptr);
    EXPECT_LE(media->y()+media->height(),controls->y());EXPECT_LE(text->y()+text->height(),answer->y());
    auto note=window->findChild<QQuickItem*>("musicalNote");ASSERT_NE(note,nullptr);
    game.revealAnswer();EXPECT_FALSE(note->isVisible());EXPECT_FALSE(controls->isVisible());EXPECT_LT(text->y(),290);capture("audio-answer-layout");

    game.startTraining("Тест",{81},300,300,1);ASSERT_EQ(game.state()["kind"].toString(),"image");capture("image-question-layout");
    EXPECT_LE(media->y()+media->height(),text->y());EXPECT_LE(text->y()+text->height(),answer->y());
    EXPECT_LE(text->property("contentHeight").toReal(),text->height()+1);
    window->setProperty("page","cat");auto special=window->findChild<QQuickItem*>("specialCat");ASSERT_NE(special,nullptr);EXPECT_EQ(special->property("headGear").toString(),"wizard");capture("custom-special-cat");
    window->setProperty("page","farewell");auto farewell=window->findChild<QQuickItem*>("farewellCat");ASSERT_NE(farewell,nullptr);EXPECT_EQ(farewell->property("headGear").toString(),"wizard");EXPECT_EQ(farewell->property("outfitGear").toString(),"cape");capture("custom-farewell-cat");
    EXPECT_TRUE(warnings.isEmpty())<<warnings.join("\n").toStdString();
}
