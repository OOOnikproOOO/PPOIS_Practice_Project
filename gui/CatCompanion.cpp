#include "CatCompanion.h"
#include <QDateTime>
#include <algorithm>
CatCompanion::CatCompanion(AchievementModel& m,QObject* parent):QObject(parent),model(m),count(settings.value("cat/clicks",0).toInt()) {
    // Keep an existing player's outfit when replacing the old wardrobe designs.
    if(settings.value("cat/head")=="antenna") settings.setValue("cat/head","foil");
    if(settings.value("cat/head")=="crown") settings.setValue("cat/head","laurel");
    if(settings.value("cat/head")=="headphones") {
        settings.setValue("cat/head","none");
        settings.setValue("cat/face","eyepatch");
    }
    if(settings.value("cat/outfit")=="scarf") settings.setValue("cat/outfit","bandana");
    if(settings.value("cat/outfit")=="sweater") settings.setValue("cat/outfit","bandana");
    if(settings.value("cat/outfit")=="kimono") settings.setValue("cat/outfit","bandana");
    if(settings.value("cat/head")=="foil") settings.setValue("cat/head","tophat");
    connect(&model,&AchievementModel::changed,this,[this]{award();});
    award();
    if(settings.value("cat/outfit")=="bandana" && !complete("pirate")) settings.setValue("cat/outfit","none");
}
bool CatCompanion::complete(const QString& category) const {
    if(category=="pirate" || category=="scholar" || category=="star") {
        int total=0; for(const auto& value:badges()) {auto a=value.toMap();if(a["category"]==category){++total;if(!a["unlocked"].toBool())return false;}}
        return total>0;
    }
    int total=0; for(const auto& item:model.all()) { auto a=item.toMap(); if(a["category"]==category && a["id"]!="collector"){++total;if(!a["unlocked"].toBool())return false;} }
    if(category=="extra") for(const auto& item:badges()){auto a=item.toMap();if(a["id"].toString().startsWith("collector_") && !a["unlocked"].toBool())return false;}
    return total>0;
}
QVariantList CatCompanion::badges() const {
    QVariantList result;
    const int targets[]={10,50,100,1};
    const char* names[]={"Знакомство с котом","Кототерапия","Главный по котикам","Модный приговор"};
    for(int i=0;i<4;++i){
        QString id=i<3?QString("pet_%1").arg(targets[i]):"cat_fashion";
        int progress=i<3?count:settings.value("cat/dressed",false).toBool();
        auto date=settings.value("cat/unlock/"+id);
        result<<QVariantMap{{"id",id},{"name",QString::fromUtf8(names[i])},{"description",i<3?QString("Погладить кота в меню %1 раз.").arg(targets[i]):QString("Сохранить коту наряд с новой вещью.")},{"category","pet"},{"categoryName","Котология"},{"difficultyName","Лёгкое"},{"target",targets[i]},{"progress",std::min(progress,targets[i])},{"unlocked",date.isValid()},{"unlockedAt",date}};
    }
    struct Pair {const char* id;const char* name;const char* description;const char* category;const char* first;const char* second;};
    const Pair pairs[]={
        {"star_spark","Первая искра","Дать правильный ответ и завершить первую тренировку.","star","first_correct","first_training"},
        {"star_peak","На пике","Собрать серию из 10 верных ответов и набрать 10 000 баллов за игру.","star","correct_streak_10","game_score_10000"},
        {"star_sky","Созвездие знаний","Ответить правильно в 20 темах и пройти без ошибок тренировку за 500: от 10 вопросов.","star","correct_topics_20","perfect_training_500"},
        {"pirate_departure","Свистать всех наверх!","Ответить на кота в мешке и завершить тренировку со случайными темами.","pirate","first_cat_correct","complete_random_training"},
        {"pirate_treasure","Крупная добыча","Ответить на кота за 500 и набрать 5000 баллов за игру.","pirate","cat_500_correct","game_score_5000"},
        {"pirate_board","Полный вперёд!","Пройти целое поле и ответить на всех трёх котов одного раунда.","pirate","complete_board","all_cats_correct"},
        {"scholar_voice","Есть что сказать","Дать 100 правильных ответов и собрать серию из пяти верных ответов.","scholar","correct_100","correct_streak_5"},
        {"scholar_horizons","Широкий кругозор","Ответить верно в 20 темах и полностью разгадать одну тему игрового поля.","scholar","correct_topics_20","perfect_topic"},
        {"scholar_precision","Без права на оговорку","Пройти без ошибок обычную тренировку и тренировку только за 500: от 10 вопросов каждая.","scholar","perfect_training","perfect_training_500"}
    };
    for(const auto& pair:pairs) {
        const int progress=int(model.achievement(pair.first)["unlocked"].toBool())+int(model.achievement(pair.second)["unlocked"].toBool());
        auto date=settings.value("cat/unlock/"+QString(pair.id));
        result<<QVariantMap{{"id",pair.id},{"name",QString::fromUtf8(pair.name)},{"description",QString::fromUtf8(pair.description)},{"category",pair.category},{"target",2},{"progress",date.isValid()?2:progress},{"unlocked",date.isValid()},{"unlockedAt",date}};
    }
    int collected=0;
    for(const auto& value:model.all()){auto a=value.toMap();if(a["id"]!="collector" && a["unlocked"].toBool())++collected;}
    for(const auto& value:result) if(value.toMap()["unlocked"].toBool()) ++collected;
    for(const int target:{5,10,20}) {
        const auto id=QString("collector_%1").arg(target);const auto date=settings.value("cat/unlock/"+id);
        result<<QVariantMap{{"id",id},{"name","Коллекционер"},{"description",QString("Получить %1 достижений.").arg(target)},{"category","extra"},{"target",target},{"progress",date.isValid()?target:std::min(collected,target)},{"unlocked",date.isValid()},{"unlockedAt",date}};
    }
    return result;
}
QVariantList CatCompanion::wardrobe() const {
    QVariantList result;
    auto item=[&](QString id,QString name,QString slot,QString category){
        bool open=category.isEmpty() || (category=="pet" ? count>=100 && settings.value("cat/dressed",false).toBool() : complete(category));
        result<<QVariantMap{{"id",id},{"name",name},{"slot",slot},{"category",category},{"unlocked",open},{"equipped",settings.value("cat/"+slot,slot=="head"?"scholar":"none")==id}};
    };
    item("none","Без головного убора","head",""); item("scholar","Академическая шапочка","head","");
    item("none","Без аксессуаров","face",""); item("none","Без костюма","outfit",""); item("bandana","Бандана авантюриста","outfit","pirate");
    item("bow","Бабочка эрудита","outfit","basic"); item("glasses","Очки профессора","face","mastery");
    item("laurel","Лавровый венок","head","game"); item("eyepatch","Повязка искателя знаний","face","training");
    item("wizard","Колпак звездочёта","head","star");
    item("collar","Воротничок ведущего","outfit","scholar");
    item("cape","Мантия коллекционера","outfit","extra"); item("tophat","Цилиндр фокусника","head","pet");
    // Stable ordering keeps each slot's "none" choice first among available items.
    std::stable_sort(result.begin(),result.end(),[](const QVariant& a,const QVariant& b) {
        return a.toMap()["unlocked"].toBool() > b.toMap()["unlocked"].toBool();
    });
    return result;
}
void CatCompanion::award() {
    // Composite badges unlocked in this batch also count toward the collection.
    bool newlyUnlocked;
    do {
        newlyUnlocked=false;
        for(const auto& item:badges()) {auto a=item.toMap();
            if(!a["unlocked"].toBool() && a["progress"].toInt()>=a["target"].toInt()) {
                auto date=QDateTime::currentDateTimeUtc();settings.setValue("cat/unlock/"+a["id"].toString(),date);
                a["unlocked"]=true;a["unlockedAt"]=date;emit achievementUnlocked(a);newlyUnlocked=true;
            }
        }
    } while(newlyUnlocked);
    emit changed();
}
void CatCompanion::pet(){ count=std::min(100,count+1);settings.setValue("cat/clicks",count);award(); }
bool CatCompanion::saveLook(const QString& headId, const QString& faceId, const QString& outfitId) {
    const auto items=wardrobe();
    const auto available=[&](const QString& slot,const QString& id) {
        return std::any_of(items.begin(),items.end(),[&](const QVariant& item) {
            const auto a=item.toMap();
            return a["slot"]==slot && a["id"]==id && a["unlocked"].toBool();
        });
    };
    // Validate the entire look before changing any saved slot or awarding a badge.
    if(!available("head",headId) || !available("face",faceId) || !available("outfit",outfitId)) return false;
    settings.setValue("cat/head",headId); settings.setValue("cat/face",faceId); settings.setValue("cat/outfit",outfitId);
    if((headId!="none" && headId!="scholar") || faceId!="none" || outfitId!="none") settings.setValue("cat/dressed",true);
    award(); return true;
}
bool CatCompanion::equip(const QString& id) {
    const auto parts=id.split(':'); if(parts.size()!=2) return false;
    if(parts[0]=="head") return saveLook(parts[1],face(),outfit());
    if(parts[0]=="face") return saveLook(head(),parts[1],outfit());
    if(parts[0]=="outfit") return saveLook(head(),face(),parts[1]);
    return false;
}
