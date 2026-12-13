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
    if(settings.value("cat/outfit")=="scarf") settings.setValue("cat/outfit","kimono");
    if(settings.value("cat/outfit")=="sweater") settings.setValue("cat/outfit","kimono");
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
        result<<QVariantMap{{"id",id},{"name",QString::fromUtf8(names[i])},{"description",i<3?QString("Погладить кота в меню %1 раз.").arg(targets[i]):QString("Примерить коту первый аксессуар.")},{"category","pet"},{"categoryName","Котология"},{"difficultyName","Лёгкое"},{"target",targets[i]},{"progress",std::min(progress,targets[i])},{"unlocked",date.isValid()},{"unlockedAt",date}};
    } return result;
}
QVariantList CatCompanion::wardrobe() const {
    QVariantList result;
    auto item=[&](QString id,QString name,QString slot,QString category){
        bool open=category.isEmpty() || (category=="pet" ? count>=100 && settings.value("cat/dressed",false).toBool() : complete(category));
        result<<QVariantMap{{"id",id},{"name",name},{"slot",slot},{"category",category},{"unlocked",open},{"equipped",settings.value("cat/"+slot,slot=="head"?"scholar":"none")==id}};
    };
    item("none","Без головного убора","head",""); item("scholar","Академическая шапочка","head","");
    item("none","Без аксессуаров","face",""); item("none","Без костюма","outfit",""); item("kimono","Кимоно эрудита","outfit","");
    item("bow","Бабочка эрудита","outfit","basic"); item("glasses","Очки профессора","face","mastery");
    item("laurel","Лавровый венок","head","game"); item("eyepatch","Повязка искателя знаний","face","training");
    item("cape","Мантия коллекционера","outfit","extra"); item("foil","Шапочка из фольги","head","pet");
    return result;
}
void CatCompanion::award(){ for(const auto& item:badges()){auto a=item.toMap();if(!a["unlocked"].toBool() && a["progress"].toInt()>=a["target"].toInt()){
    auto date=QDateTime::currentDateTimeUtc(); settings.setValue("cat/unlock/"+a["id"].toString(),date);a["unlocked"]=true;a["unlockedAt"]=date;emit achievementUnlocked(a);
}} emit changed(); }
void CatCompanion::pet(){ count=std::min(100,count+1);settings.setValue("cat/clicks",count);award(); }
bool CatCompanion::equip(const QString& id){
    // The slot prefix disambiguates the three different "none" items.
    auto parts=id.split(':');if(parts.size()!=2)return false;
    for(const auto& item:wardrobe()){auto a=item.toMap();if(a["slot"]==parts[0]&&a["id"]==parts[1]&&a["unlocked"].toBool()){
        settings.setValue("cat/"+parts[0],parts[1]);if(parts[1]!="none" && parts[1]!="scholar")settings.setValue("cat/dressed",true);award();return true;
    }}return false;
}
