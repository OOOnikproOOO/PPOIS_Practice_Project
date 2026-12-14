import QtQuick
import QtQuick.Controls
Item {
    id: screen
    property var achievementModel: null
    property var companionModel: null
    property string chapter: ""
    property bool wardrobeOpen: false
    property string previewHead: "scholar"
    property string previewFace: "none"
    property string previewOutfit: "none"
    readonly property var wardrobeItems: companionModel ? companionModel.wardrobe : []
    readonly property bool lookChanged: companionModel && (previewHead!==companionModel.head || previewFace!==companionModel.face || previewOutfit!==companionModel.outfit)
    readonly property bool lookAvailable: wardrobeItems.some(e=>e.slot==="head" && e.id===previewHead && e.unlocked) && wardrobeItems.some(e=>e.slot==="face" && e.id===previewFace && e.unlocked) && wardrobeItems.some(e=>e.slot==="outfit" && e.id===previewOutfit && e.unlocked)
    function loadSavedLook() {
        previewHead=companionModel ? companionModel.head : "scholar"
        previewFace=companionModel ? companionModel.face : "none"
        previewOutfit=companionModel ? companionModel.outfit : "none"
    }
    function reset() { categoryFlickReset(); wardrobeOpen=false; chapter=""; wardrobeSlot="outfit"; loadSavedLook() }
    function categoryFlickReset() { let flick=categoryScrollFlick; if(flick) flick.contentY=0 }
    onChapterChanged: if(chapter) Qt.callLater(function() {
        let index=chapters.findIndex(c=>c.id===chapter)
        categorySideFlick.contentY=Math.max(0,Math.min(index*77,categorySideFlick.contentHeight-categorySideFlick.height))
    })
    onWardrobeOpenChanged: if(wardrobeOpen) loadSavedLook()
    function selected(slot) { return slot==="head" ? previewHead : slot==="face" ? previewFace : previewOutfit }
    function tryOn(slot,id) { if(slot==="head") previewHead=id; else if(slot==="face") previewFace=id; else previewOutfit=id }
    readonly property var chapters: [
        {id:"basic",name:"Путь эрудита",icon:"◇",reward:"Бабочка эрудита"},
        {id:"mastery",name:"Высшая лига",icon:"✦",reward:"Очки профессора"},
        {id:"game",name:"В прямом эфире",icon:"♜",reward:"Лавровый венок"},
        {id:"training",name:"Кафедра знаний",icon:"✎",reward:"Повязка искателя знаний"},
        {id:"extra",name:"За кулисами",icon:"∞",reward:"Мантия коллекционера"},
        {id:"pet",name:"Котология",icon:"♧",reward:"Цилиндр фокусника"},
        {id:"pirate",name:"На абордаж!",reward:"Бандана авантюриста"},
        {id:"scholar",name:"Умный разговор",reward:"Воротничок ведущего"},
        {id:"star",name:"Звёздный час",reward:"Колпак звездочёта"}]
    readonly property var allEntries: (achievementModel ? achievementModel.all.filter(e=>e.id!=="collector") : []).concat(companionModel ? companionModel.badges : [])
    function summary(id) { let a=allEntries.filter(e=>e.category===id); return {total:a.length,earned:a.filter(e=>e.unlocked).length} }
    function chapterName() { let c=chapters.find(e=>e.id===chapter); return c ? c.name : "ДОСТИЖЕНИЯ" }
    function chapterReward() { let c=chapters.find(e=>e.id===chapter); return c ? c.reward : "" }
    function groupKey(id) {
        if(["correct_100","correct_500","correct_1000"].indexOf(id)>=0) return "knowledge"
        if(["correct_streak_5","correct_streak_10"].indexOf(id)>=0) return "streak"
        if(["game_score_5000","game_score_10000"].indexOf(id)>=0) return "score"
        if(id.indexOf("collector_")===0) return "collection"
        if(id.indexOf("pet_")===0) return "petting"
        return id
    }
    readonly property var entries: {
        let groups=[]
        for(let a of allEntries.filter(e=>e.category===chapter)) {
            let key=groupKey(a.id), row=groups.find(e=>e.id===key)
            if(!row){row={id:key,name:a.name,stages:[]};groups.push(row)}
            row.stages.push(a)
        }
        const names={knowledge:"Эрудит эфира",streak:"На волне",score:"Золотой эфир",petting:"Кототерапия",collection:"Коллекционер"}
        return groups.map(g=> {g.name=names[g.id]||g.name;g.earned=g.stages.filter(e=>e.unlocked).length;g.next=g.stages.find(e=>!e.unlocked)||g.stages[g.stages.length-1];
            g.completed=g.earned===g.stages.length;
            g.statusText=g.completed ? Qt.formatDateTime(new Date(Math.max.apply(null,g.stages.map(e=>new Date(e.unlockedAt).getTime()))),"dd.MM.yyyy") : g.next.progress+" / "+g.next.target;
            return g})
    }
    property string wardrobeSlot: "outfit"
    readonly property var rewardIds: ({basic:"bow",mastery:"glasses",game:"laurel",training:"eyepatch",extra:"cape",pet:"tophat",pirate:"bandana",scholar:"collar",star:"wizard"})
    function percent(id) { let a=summary(id); return Math.round(100*a.earned/Math.max(1,a.total)) }
    Text { text: screen.wardrobeOpen ? "ГАРДЕРОБ КОТА" : screen.chapter ? screen.chapterName().toUpperCase() : "ДОСТИЖЕНИЯ"; color:"#efe1a2";font.pixelSize:44;font.bold:true }
    RetroButton {
        objectName:"wardrobeButton";anchors.right:parent.right;anchors.rightMargin:screen.wardrobeOpen||screen.chapter?0:16;y:0
        text:screen.wardrobeOpen||screen.chapter ? "К КАТЕГОРИЯМ" : "ГАРДЕРОБ КОТА"
        font.pixelSize:screen.wardrobeOpen||screen.chapter ? 24 : 34
        implicitHeight:screen.wardrobeOpen||screen.chapter ? 44 : 66
        implicitWidth:screen.wardrobeOpen||screen.chapter ? 220 : 340
        onClicked:{if(screen.wardrobeOpen||screen.chapter){screen.wardrobeOpen=false;screen.chapter=""}else screen.wardrobeOpen=true}
    }
    ScrollView {x:0;y:96;width:1168;height:464;visible:!screen.chapter&&!screen.wardrobeOpen;clip:true
        Flickable {id:categoryScrollFlick;objectName:"categoryFlick";contentWidth:width;contentHeight:categoriesGrid.height;flickableDirection:Flickable.VerticalFlick;clip:true
        Grid {id:categoriesGrid;columns:3;columnSpacing:18;rowSpacing:20
        Repeater {model:screen.chapters
            Rectangle {required property var modelData;width:372;height:180;color:area.containsMouse?"#203d66":"#102342";border.color:"#7b816c"
                CategoryIcon {x:23;y:23;width:52;height:52;kind:parent.modelData.id}
                Text {x:92;y:22;width:260;elide:Text.ElideRight;text:parent.modelData.name;color:"#ece0aa";font.pixelSize:30;font.bold:true}
                Text {x:92;y:66;text:screen.percent(parent.modelData.id)+"%";color:"#91baaf";font.pixelSize:26}
                Rectangle {x:23;y:134;width:326;height:5;color:"#2b4160";Rectangle {height:parent.height;width:parent.width*screen.percent(parent.parent.modelData.id)/100;color:"#d8c77d"}}
                MouseArea {id:area;anchors.fill:parent;hoverEnabled:true;cursorShape:Qt.PointingHandCursor;onClicked:screen.chapter=parent.modelData.id}
            }
        }
    }
    }
    }
    Item {x:0;y:88;width:1168;height:470;visible:screen.chapter.length>0&&!screen.wardrobeOpen
        ScrollView {x:0;y:0;width:260;height:470;clip:true
        Flickable {id:categorySideFlick;objectName:"categorySidebar";contentWidth:width;contentHeight:categoryList.height;flickableDirection:Flickable.VerticalFlick;clip:true
        Column {id:categoryList;width:260;spacing:9
            Repeater {model:screen.chapters
                Rectangle {required property var modelData;width:260;height:68;color:screen.chapter===modelData.id?"#34465b":navMouse.containsMouse?"#203655":"#10213b";border.color:screen.chapter===modelData.id?"#d5c58a":"#415577"
                    CategoryIcon {x:12;y:16;width:36;height:36;kind:parent.modelData.id}
                    Text {x:60;y:7;width:188;text:parent.modelData.name;font.pixelSize:24;color:"#e8dca8";elide:Text.ElideRight}
                    Text {x:60;y:39;text:screen.percent(parent.modelData.id)+"%";font.pixelSize:19;color:"#92b9ac"}
                    MouseArea {id:navMouse;anchors.fill:parent;hoverEnabled:true;cursorShape:Qt.PointingHandCursor;onClicked:screen.chapter=parent.modelData.id}
                }
            }
        }
        }
        }
        Rectangle {x:280;y:0;width:880;height:105;color:"#142640";border.color:"#716f58"
            Text {x:20;y:10;text:"ПРОГРЕСС КАТЕГОРИИ";color:"#d8cd9a";font.pixelSize:22}
            Text {x:620;y:10;text:screen.percent(screen.chapter)+"%";color:"#ebdfaa";font.pixelSize:25;font.bold:true}
            Rectangle {x:20;y:54;width:690;height:5;color:"#304261";Rectangle {height:parent.height;width:parent.width*screen.percent(screen.chapter)/100;color:"#d8c77d"}}
            Text {x:20;y:69;text:"Награда: "+screen.chapterReward();color:"#9eb9c4";font.pixelSize:22}
            Rectangle {x:736;y:7;width:116;height:91;color:"#091933";border.color:screen.percent(screen.chapter)===100?"#d8c77d":"#475b76";GearPreview {anchors.fill:parent;anchors.margins:4;item:screen.rewardIds[screen.chapter]||"none"}}
        }
        ScrollView {x:280;y:120;width:880;height:350;clip:true;contentWidth:availableWidth;ScrollBar.vertical.policy:ScrollBar.AlwaysOn
            Column {width:858;spacing:10
                Repeater {model:screen.entries
                    Rectangle {required property var modelData;objectName:"achievementCard_"+modelData.id;width:856;height:104;color:"#10213d";border.color:modelData.earned===modelData.stages.length?"#b6a36a":"#415577"
                        Item {objectName:"achievementStars_"+parent.modelData.id;x:14;anchors.verticalCenter:parent.verticalCenter;width:84;height:76
                            property int count: parent.modelData.stages.length
                            Repeater {model:parent.parent.modelData.stages
                                Text {
                                    required property var modelData
                                    required property int index
                                    width:40;height:44
                                    x:parent.count===1 || (parent.count===3 && index===2) ? 22 : index*40+2
                                    y:parent.count===3 ? (index===2 ? 0 : 32) : 18
                                    text:"★";horizontalAlignment:Text.AlignHCenter
                                    font.family:"DejaVu Sans";font.pixelSize:34
                                    color:modelData.unlocked?"#ffe598":"#41516a"
                                    style:modelData.unlocked?Text.Outline:Text.Normal;styleColor:"#a48b43"
                                }
                            }
                        }
                        Column {
                            objectName:"achievementCopy_"+parent.modelData.id
                            x:112;width:520;anchors.verticalCenter:parent.verticalCenter;spacing:2
                            Text {width:parent.width;height:38;verticalAlignment:Text.AlignVCenter;text:parent.parent.modelData.name;color:"#eee1a5";font.pixelSize:26;font.bold:true;elide:Text.ElideRight}
                            Text {width:parent.width;height:40;verticalAlignment:Text.AlignVCenter;text:parent.parent.modelData.next.description;color:"#b7c8db";font.family:"DejaVu Sans";font.pixelSize:16;wrapMode:Text.WordWrap}
                        }
                        Text {
                            objectName:"achievementStatus_"+parent.modelData.id
                            x:648;anchors.verticalCenter:parent.verticalCenter;width:184;height:40
                            text:parent.modelData.statusText
                            color:parent.modelData.completed?"#e4d391":"#abc3bc"
                            font.pixelSize:22;horizontalAlignment:Text.AlignRight;verticalAlignment:Text.AlignVCenter
                        }
                    }
                }
            }
        }
    }
    Item {anchors.fill:parent;visible:screen.wardrobeOpen
        Cat {objectName:"wardrobeCat";x:0;y:80;width:350;height:390;headGear:screen.previewHead;faceGear:screen.previewFace;outfitGear:screen.previewOutfit}
        RetroButton {objectName:"saveCatLook";x:35;y:480;implicitWidth:280;implicitHeight:48;text:"СОХРАНИТЬ";accent:true;enabled:screen.lookChanged&&screen.lookAvailable;onClicked:screen.companionModel.saveLook(screen.previewHead,screen.previewFace,screen.previewOutfit)}
        Text {x:0;y:536;width:350;height:40;text:!screen.lookAvailable ? "Примерка закрытой вещи" : screen.lookChanged ? "Новый образ ещё не сохранён" : "Образ сохранён";color:screen.lookAvailable?"#a9c2bd":"#d5bb87";font.family:"DejaVu Sans";font.pixelSize:15;horizontalAlignment:Text.AlignHCenter;wrapMode:Text.WordWrap}
        Row {x:390;y:88;spacing:12
            Repeater {model:[{id:"outfit",name:"ОДЕЖДА"},{id:"head",name:"ГОЛОВНЫЕ УБОРЫ"},{id:"face",name:"АКСЕССУАРЫ"}]
                RetroButton {required property var modelData;objectName:"wardrobeTab_"+modelData.id;text:modelData.name;implicitWidth:238;implicitHeight:44;font.pixelSize:21;accent:screen.wardrobeSlot===modelData.id;onClicked:screen.wardrobeSlot=modelData.id}
            }
        }
        ScrollView {x:390;y:150;width:774;height:410;clip:true;contentWidth:availableWidth;ScrollBar.vertical.policy:ScrollBar.AlwaysOn
            Grid {width:750;columns:3;columnSpacing:12;rowSpacing:12
                Repeater {model:screen.companionModel?screen.companionModel.wardrobe.filter(e=>e.slot===screen.wardrobeSlot):[]
                    Rectangle {
                        id:card
                        required property var modelData
                        objectName:"wardrobeItem_"+modelData.slot+"_"+modelData.id
                        property bool selected:screen.selected(modelData.slot)===modelData.id
                        width:238;height:174
                        color:selected?"#283d4f":itemMouse.containsMouse?"#203d58":"#10213c"
                        border.color:activeFocus||itemMouse.containsMouse?"#ffffff":selected?"#ddcc8b":"#4a5d78";border.width:selected||activeFocus?3:1
                        activeFocusOnTab:true
                        Accessible.role:Accessible.Button;Accessible.name:modelData.name;Accessible.onPressAction:screen.tryOn(modelData.slot,modelData.id)
                        Keys.onReturnPressed:screen.tryOn(modelData.slot,modelData.id)
                        Keys.onEnterPressed:screen.tryOn(modelData.slot,modelData.id)
                        Keys.onSpacePressed:screen.tryOn(modelData.slot,modelData.id)
                        GearPreview {x:60;y:12;width:118;height:100;item:card.modelData.id;opacity:card.modelData.unlocked||card.selected?1:0.65}
                        Text {x:8;y:126;width:222;height:32;text:card.modelData.name;color:card.modelData.unlocked?"#e3d6a5":"#879298";font.pixelSize:22;horizontalAlignment:Text.AlignHCenter;elide:Text.ElideRight}
                        Canvas {x:208;y:10;width:20;height:24;visible:!card.modelData.unlocked;onPaint:{let c=getContext("2d");c.reset();c.strokeStyle="#a6b8bf";c.lineWidth=2;c.strokeRect(3,10,14,12);c.beginPath();c.arc(10,9,5,Math.PI,0);c.stroke()}}
                        MouseArea {id:itemMouse;anchors.fill:parent;hoverEnabled:true;cursorShape:Qt.PointingHandCursor;onClicked:{card.forceActiveFocus();screen.tryOn(card.modelData.slot,card.modelData.id)}}
                        ToolTip.visible:itemMouse.containsMouse&&!modelData.unlocked
                        ToolTip.text:"Награда за категорию «"+(screen.chapters.find(c=>c.id===modelData.category)||{name:"Котология"}).name+"»."
                    }
                }
            }
        }
    }
    Text {y:568;width:parent.width;text:screen.achievementModel?screen.achievementModel.storageError:"";color:"#efb69e";font.pixelSize:16;wrapMode:Text.WordWrap}
}
