import QtQuick
Item {
    id: toast
    property var achievementModel: null
    property bool allowed: true
    property var pending: []
    property var current: null
    width: 490; height: 105
    visible: current !== null && allowed
    function enqueue(entry) { let queue = pending.slice(); queue.push(entry); pending = queue; if(current === null) next() }
    function next() { let queue = pending.slice(); current = queue.length ? queue.shift() : null; pending = queue; if(visible) lifetime.restart(); else lifetime.stop() }
    onVisibleChanged: { if(visible) lifetime.restart(); else lifetime.stop() }
    Connections { target: toast.achievementModel; function onAchievementUnlocked(achievement) { toast.enqueue(achievement) } }
    Rectangle { anchors.fill: parent; color: "#102846"; border.color: "#c8b875"; border.width: 2 }
    Text { x: 18; y: 9; text: "ПОЛУЧЕНО ДОСТИЖЕНИЕ"; color: "#a6bdc9"; font.pixelSize: 17; font.letterSpacing: 1 }
    Text { x: 18; y: 36; width: 410; text: toast.current ? toast.current.name : ""; color: "#f2dfa0"; font.pixelSize: 29; elide: Text.ElideRight }
    Text { x: 18; y: 76; text: "Сохраняется в коллекции достижений"; color: "#8eaaa5"; font.pixelSize: 16 }
    RetroButton { objectName: "dismissAchievement"; anchors.right: parent.right; anchors.rightMargin: 8; y: 8; text: "×"; implicitWidth: 34; implicitHeight: 32; font.pixelSize: 23; onClicked: toast.next() }
    Timer { id: lifetime; interval: 4500; onTriggered: toast.next() }
}
