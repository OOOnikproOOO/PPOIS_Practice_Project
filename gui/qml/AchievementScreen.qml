import QtQuick
import QtQuick.Controls
Item {
    id: screen
    property var achievementModel: null
    property int selectedFilter: 0
    property string query: ""
    readonly property var entries: {
        let source = !achievementModel ? [] : selectedFilter === 1 ? achievementModel.unlocked : selectedFilter === 2 ? achievementModel.locked : achievementModel.all
        let needle = query.trim().toLocaleLowerCase()
        return source.filter(entry => !needle || (entry.name + " " + entry.description).toLocaleLowerCase().indexOf(needle) >= 0)
    }
    Text { text: "ДОСТИЖЕНИЯ"; color: "#efe1a2"; font.pixelSize: 50; font.bold: true }
    Text { anchors.right: parent.right; y: 17; text: (screen.achievementModel ? screen.achievementModel.unlockedCount : 0) + " / " + (screen.achievementModel ? screen.achievementModel.totalCount : 26) + " ПОЛУЧЕНО"; color: "#b0c9d8"; font.pixelSize: 27 }
    Rectangle { y: 72; width: parent.width; height: 5; color: "#263b68"
        Rectangle { width: parent.width * (screen.achievementModel ? screen.achievementModel.completionPercent / 100 : 0); height: parent.height; color: "#d8c77d" }
    }
    Row { y: 96; spacing: 12
        Repeater { model: ["ВСЕ", "ПОЛУЧЕННЫЕ", "ЗАКРЫТЫЕ"]
            RetroButton { required property string modelData; required property int index; objectName: "achievementFilter" + index; text: modelData; accent: screen.selectedFilter === index; implicitHeight: 42; font.pixelSize: 21; onClicked: screen.selectedFilter = index }
        }
        TextField { objectName: "achievementSearch"; width: 445; height: 42; placeholderText: "Найти достижение…"; color: "#eee5bd"; placeholderTextColor: "#9baec9"; font.pixelSize: 21; selectByMouse: true; onTextChanged: screen.query = text
            background: Rectangle { color: "#0b1937"; border.color: parent.activeFocus ? "#dfcc80" : "#4e658c" }
        }
    }
    ScrollView { objectName: "achievementList"; y: 158; width: parent.width; height: parent.height - 205; clip: true; contentWidth: availableWidth
        Grid { columns: 2; columnSpacing: 16; rowSpacing: 14; width: 1140
            Repeater { model: screen.entries
                Rectangle { required property var modelData; width: 560; height: 154; color: modelData.unlocked ? "#172b4d" : "#0c1a39"; border.color: modelData.unlocked ? "#b4a66a" : "#3e547e"
                    Rectangle { x: 23; y: 24; width: 30; height: 30; rotation: 45; color: parent.modelData.unlocked ? "#dfcc80" : "#293e62"; border.color: "#8e9da5" }
                    Text { x: 22; y: 22; width: 32; height: 34; text: parent.modelData.unlocked ? "✓" : "?"; horizontalAlignment: Text.AlignHCenter; color: parent.modelData.unlocked ? "#142339" : "#afbed2"; font.family: "DejaVu Sans"; font.pixelSize: 23 }
                    Text { x: 77; y: 12; width: 465; text: parent.modelData.name; color: parent.modelData.unlocked ? "#f0dfa0" : "#c2d0e3"; font.pixelSize: 29; font.bold: true; elide: Text.ElideRight }
                    Text { x: 77; y: 52; width: 460; height: 44; text: parent.modelData.description; color: "#b0c0d7"; font.family: "DejaVu Sans"; font.pixelSize: 15; wrapMode: Text.WordWrap; fontSizeMode: Text.Fit; minimumPixelSize: 13 }
                    Rectangle { x: 77; y: 105; width: 460; height: 4; color: "#263b59"
                        Rectangle { width: parent.width * Math.min(1, parent.parent.modelData.progress / Math.max(1,parent.parent.modelData.target)); height: parent.height; color: parent.parent.modelData.unlocked ? "#ddcb80" : "#78aaa0" }
                    }
                    Text { x: 77; y: 118; text: parent.modelData.unlocked ? "ПОЛУЧЕНО · " + Qt.formatDateTime(parent.modelData.unlockedAt,"dd.MM.yyyy") : parent.modelData.progress + " / " + parent.modelData.target; color: "#91a9c5"; font.pixelSize: 18 }
                    Text { anchors.right: parent.right; anchors.rightMargin: 20; y: 118; text: parent.modelData.categoryName; color: "#91a9c5"; font.pixelSize: 18 }
                }
            }
        }
    }
    Text { y: 220; width: parent.width; visible: screen.entries.length === 0; horizontalAlignment: Text.AlignHCenter; text: !screen.achievementModel ? "Модель достижений не подключена." : screen.query.length ? "Ничего не найдено. Попробуй другое название." : screen.selectedFilter === 1 ? "Пока нет полученных достижений. Первый ответ — уже начало." : "Все достижения получены!"; color: "#b4c6df"; font.pixelSize: 25 }
    Text { y: parent.height - 41; width: parent.width; text: screen.achievementModel ? screen.achievementModel.storageError : ""; visible: text.length > 0; color: "#efb69e"; font.family: "DejaVu Sans"; font.pixelSize: 15; wrapMode: Text.WordWrap }
}
