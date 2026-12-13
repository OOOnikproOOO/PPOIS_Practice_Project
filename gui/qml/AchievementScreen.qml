import QtQuick
import QtQuick.Controls
Item {
    id: screen
    property var achievementModel: null
    property var companionModel: null
    property string chapter: ""
    property bool wardrobeOpen: false
    readonly property var chapters: [
        {id:"basic",name:"Путь эрудита",icon:"◇",reward:"Бабочка эрудита"},
        {id:"mastery",name:"Высшая лига",icon:"✦",reward:"Очки профессора"},
        {id:"game",name:"В прямом эфире",icon:"♜",reward:"Корона знатока"},
        {id:"training",name:"Кафедра знаний",icon:"✎",reward:"Наушники ученика"},
        {id:"extra",name:"За кулисами",icon:"∞",reward:"Мантия коллекционера"},
        {id:"pet",name:"Котология",icon:"♧",reward:"Антенна эфира"}]
    readonly property var allEntries: (achievementModel ? achievementModel.all : []).concat(companionModel ? companionModel.badges : [])
    function summary(id) { let a=allEntries.filter(e=>e.category===id); return {total:a.length,earned:a.filter(e=>e.unlocked).length} }
    function chapterName() { let c=chapters.find(e=>e.id===chapter); return c ? c.name : "ДОСТИЖЕНИЯ" }
    function chapterReward() { let c=chapters.find(e=>e.id===chapter); return c ? c.reward : "" }
    function groupKey(id) {
        if(["correct_100","correct_500","correct_1000"].indexOf(id)>=0) return "knowledge"
        if(["correct_streak_5","correct_streak_10"].indexOf(id)>=0) return "streak"
        if(["game_score_5000","game_score_10000"].indexOf(id)>=0) return "score"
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
        const names={knowledge:"Эрудит эфира",streak:"На волне",score:"Золотой эфир",petting:"Кототерапия"}
        return groups.map(g=> {g.name=names[g.id]||g.name;g.earned=g.stages.filter(e=>e.unlocked).length;g.next=g.stages.find(e=>!e.unlocked)||g.stages[g.stages.length-1];return g})
    }
    Text { text: screen.wardrobeOpen ? "ГАРДЕРОБ КОТА" : screen.chapter ? screen.chapterName().toUpperCase() : "ДОСТИЖЕНИЯ"; color:"#efe1a2";font.pixelSize:46;font.bold:true }
    RetroButton { anchors.right:parent.right;y:4;text:screen.wardrobeOpen||screen.chapter ? "К КАТЕГОРИЯМ" : "ГАРДЕРОБ КОТА";font.pixelSize:20;implicitHeight:40;onClicked:{if(screen.wardrobeOpen||screen.chapter){screen.wardrobeOpen=false;screen.chapter=""}else screen.wardrobeOpen=true} }
    Grid { y:100;columns:3;columnSpacing:18;rowSpacing:20;visible:!screen.chapter&&!screen.wardrobeOpen
        Repeater { model:screen.chapters
            Rectangle { required property var modelData;width:372;height:205;color:area.containsMouse?"#203d66":"#102342";border.color:"#7b816c"
                readonly property var stats:screen.summary(modelData.id)
                Text { x:22;y:14;text:parent.modelData.icon;font.family:"DejaVu Sans";font.pixelSize:50;color:"#dace8b" }
                Text { x:92;y:22;text:parent.modelData.name;color:"#ece0aa";font.pixelSize:30;font.bold:true }
                Text { x:92;y:66;text:Math.round(parent.stats.earned/Math.max(1,parent.stats.total)*100)+"% · "+parent.stats.earned+" / "+parent.stats.total;color:"#91baaf";font.pixelSize:24 }
                Rectangle {x:23;y:123;width:326;height:5;color:"#2b4160";Rectangle {height:parent.height;width:parent.width*parent.parent.stats.earned/Math.max(1,parent.parent.stats.total);color:"#d8c77d"} }
                Text {x:23;y:150;width:326;text:"Награда: "+parent.modelData.reward;color:parent.stats.earned===parent.stats.total?"#ded080":"#91a7c3";font.pixelSize:22;wrapMode:Text.WordWrap }
                MouseArea {id:area;anchors.fill:parent;hoverEnabled:true;cursorShape:Qt.PointingHandCursor;onClicked:screen.chapter=parent.modelData.id}
            }
        }
    }
    Text { y:66;visible:screen.chapter.length>0&&!screen.wardrobeOpen;text:"За всю категорию — "+screen.chapterReward()+" для кота";color:"#9eb9c8";font.pixelSize:23 }
    ScrollView {y:110;width:parent.width;height:450;clip:true;visible:screen.chapter.length>0&&!screen.wardrobeOpen;contentWidth:availableWidth;ScrollBar.vertical.policy:ScrollBar.AlwaysOn
        Column {width:1135;spacing:14
            Repeater {model:screen.entries
                Rectangle {required property var modelData;width:1128;height: modelData.stages.length>1?160:140;color:"#10213d";border.color:modelData.earned===modelData.stages.length?"#b6a36a":"#415577"
                    Text {x:22;y:12;text:parent.modelData.name;color:"#eee1a5";font.pixelSize:29;font.bold:true}
                    Row {x:780;y:12;spacing:9;Repeater {model:parent.parent.modelData.stages;Text {required property var modelData;text:"★";font.family:"DejaVu Sans";font.pixelSize:28;color:modelData.unlocked?"#ffe598":"#41516a";style:modelData.unlocked?Text.Outline:Text.Normal;styleColor:"#a48b43"} } }
                    Text {x:22;y:56;width:1060;text:parent.modelData.next.description;color:"#b7c8db";font.family:"DejaVu Sans";font.pixelSize:17;wrapMode:Text.WordWrap}
                    Rectangle {x:22;y:96;width:720;height:5;color:"#2d4262";Rectangle {height:parent.height;width:parent.width*parent.parent.modelData.next.progress/Math.max(1,parent.parent.modelData.next.target);color:"#8ab6a7"} }
                    Text {x:780;y:85;text:parent.modelData.earned===parent.modelData.stages.length?"ПОЛУЧЕНО":parent.modelData.next.progress+" / "+parent.modelData.next.target;color:"#b6c4bd";font.pixelSize:23}
                    Text {x:22;y:120;visible:parent.modelData.stages.length>1;text:parent.modelData.stages.map((s,i)=>(s.unlocked?"★ ":"☆ ")+s.target).join("      ");color:"#cabd88";font.pixelSize:20}
                }
            }
        }
    }
    Item {anchors.fill:parent;visible:screen.wardrobeOpen
        Cat {x:15;y:100;width:360;height:420;headGear:screen.companionModel?screen.companionModel.head:"scholar";faceGear:screen.companionModel?screen.companionModel.face:"none";outfitGear:screen.companionModel?screen.companionModel.outfit:"none"}
        ScrollView {x:410;y:94;width:748;height:460;clip:true;contentWidth:availableWidth
            Column {width:720;spacing:10;Repeater {model:screen.companionModel?screen.companionModel.wardrobe:[]
                RetroButton {required property var modelData;width:710;height:54;text:(modelData.equipped?"✓ ":modelData.unlocked?"":"ЗАКРЫТО · ")+modelData.name+(modelData.unlocked?"":" · "+(screen.chapters.find(c=>c.id===modelData.category)||{name:"Котология"}).name);font.pixelSize:23;enabled:modelData.unlocked;accent:modelData.equipped;onClicked:screen.companionModel.equip(modelData.slot+":"+modelData.id)}
            } }
        }
    }
    Text {y:565;width:parent.width;text:screen.achievementModel?screen.achievementModel.storageError:"";color:"#efb69e";font.pixelSize:17;wrapMode:Text.WordWrap}
}
