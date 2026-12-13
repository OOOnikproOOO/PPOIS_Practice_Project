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
    connect(&model,&AchievementModel::changed,this,&CatCompanion::changed);
}
bool CatCompanion::complete(const QString& category) const {
    int total=0; for(const auto& item:model.all()) { auto a=item.toMap(); if(a["category"]==category){++total;if(!a["unlocked"].toBool())return false;} } return total>0;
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
    } return result;
}
QVariantList CatCompanion::wardrobe() const {
    QVariantList result;
    auto item=[&](QString id,QString name,QString slot,QString category){
        bool open=category.isEmpty() || (category=="pet" ? count>=100 && settings.value("cat/dressed",false).toBool() : complete(category));
        result<<QVariantMap{{"id",id},{"name",name},{"slot",slot},{"category",category},{"unlocked",open},{"equipped",settings.value("cat/"+slot,slot=="head"?"scholar":"none")==id}};
    };
    item("none","Без головного убора","head",""); item("scholar","Академическая шапочка","head","");
    item("none","Без аксессуаров","face",""); item("none","Без костюма","outfit",""); item("bandana","Бандана эрудита","outfit","");
    item("bow","Бабочка эрудита","outfit","basic"); item("glasses","Очки профессора","face","mastery");
    item("laurel","Лавровый венок","head","game"); item("eyepatch","Повязка искателя знаний","face","training");
    item("cape","Мантия коллекционера","outfit","extra"); item("foil","Шапочка из фольги","head","pet");
    // Stable ordering keeps each slot's "none" choice first among available items.
    std::stable_sort(result.begin(),result.end(),[](const QVariant& a,const QVariant& b) {
        return a.toMap()["unlocked"].toBool() > b.toMap()["unlocked"].toBool();
    });
    return result;
}
void CatCompanion::award(){ for(const auto& item:badges()){auto a=item.toMap();if(!a["unlocked"].toBool() && a["progress"].toInt()>=a["target"].toInt()){
    auto date=QDateTime::currentDateTimeUtc(); settings.setValue("cat/unlock/"+a["id"].toString(),date);a["unlocked"]=true;a["unlockedAt"]=date;emit achievementUnlocked(a);
}} emit changed(); }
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
