import QtQuick
Item {
    id: cat
    property bool animated: true
    property string headGear: "scholar"
    property string faceGear: "none"
    property string outfitGear: "none"
    onHeadGearChanged: drawing.requestPaint()
    onFaceGearChanged: drawing.requestPaint()
    onOutfitGearChanged: drawing.requestPaint()
    property real bob: 0
    property real tail: 0
    property real eyelid: 0
    onTailChanged: drawing.requestPaint()
    onEyelidChanged: drawing.requestPaint()
    SequentialAnimation on tail { running: cat.animated; loops: Animation.Infinite; NumberAnimation { to: 0.1; duration: 1000 } NumberAnimation { to: -0.1; duration: 1000 } }
    SequentialAnimation on eyelid { running: cat.animated; loops: Animation.Infinite; PauseAnimation { duration: 3300 } NumberAnimation { to: 1; duration: 220; easing.type: Easing.InOutSine } NumberAnimation { to: 0; duration: 300; easing.type: Easing.InOutSine } }
    implicitWidth: 350; implicitHeight: 390
    SequentialAnimation on bob {
        running: cat.animated; loops: Animation.Infinite
        NumberAnimation { to: -5; duration: 1800; easing.type: Easing.InOutSine }
        NumberAnimation { to: 0; duration: 1800; easing.type: Easing.InOutSine }
    }
    Canvas {
        id: drawing
        anchors.fill: parent
        transform: Translate { y: cat.bob }
        onPaint: {
            let c = getContext("2d"); c.reset(); c.scale(width / 350, height / 390)
            function poly(p, color) {
                c.fillStyle = color; c.beginPath(); c.moveTo(p[0], p[1]);
                for (let i = 2; i < p.length; i += 2) c.lineTo(p[i], p[i+1]); c.closePath(); c.fill()
            }
            // Original low-poly scholar cat: deliberately angular, textured and slightly odd.
            c.fillStyle = "#030a1b"; c.beginPath(); c.ellipse(180,365,135,16,0,0,7); c.fill()
            c.save(); c.translate(239,320); c.rotate(cat.tail); c.translate(-239,-320);
            poly([239,281,292,270,316,296,309,339,279,359,228,357,222,338,275,336,286,310,270,300,242,314], "#587e94")
            c.restore();
            if(cat.outfitGear==="cape") {
                poly([102,239,217,233,298,354,245,371,175,350,91,371,31,351],"#593b77")
                poly([102,239,56,346,91,371,126,262],"#79558f")
                poly([217,233,199,260,245,371,298,354],"#352b59")
            }
            poly([102,239,217,233,248,346,212,365,93,359,78,335], "#395c79")
            poly([145,253,194,259,210,347,133,349], "#94ab9c")
            poly([95,263,129,278,112,347,80,350], "#699890")
            poly([207,267,231,284,247,350,214,350], "#203c68")
            if(cat.outfitGear==="kimono") {
                // Opaque, continuous coverage of the original torso and forelegs.
                poly([102,235,217,230,242,279,258,345,242,365,93,368,76,351,78,326,90,269],"#b56e64")
                // Broad fabric planes give the torso and hanging sleeves depth.
                poly([132,280,174,296,207,277,218,341,169,368,141,366],"#a46160")
                poly([93,337,151,330,141,366,93,368],"#c68774")
                poly([179,328,226,337,242,365,169,368],"#99585e")
                poly([101,241,150,260,172,286,160,301,143,277,96,257],"#e0b69b")
                poly([215,237,182,270,156,306,139,301,170,261,209,239],"#d5a28a")
                poly([91,306,237,302,244,326,85,333],"#76515c")
                poly([151,306,179,305,181,329,150,331],"#a88778")
                poly([177,309,207,298,214,317,181,324],"#8c6570")
                // Sleeves and forelegs sit in front of the obi, leaving only its centre visible.
                poly([100,262,121,265,133,282,136,307,126,342,80,350,84,299,90,278],"#c58572")
                poly([121,265,133,282,136,307,126,342,116,344,124,310,126,284],"#884e57")
                poly([100,262,90,278,84,299,80,350,88,347,96,298,106,273],"#d49c80")
                poly([211,258,230,272,242,295,252,344,214,350,201,322,201,285],"#bc796b")
                poly([211,258,206,282,213,312,223,348,214,350,201,322,201,285],"#824c57")
                poly([230,272,242,295,252,344,242,346,231,300,222,279],"#a56060")
            }
            poly([78,345,129,337,149,356,140,367,72,367], "#85b5a1")
            poly([197,344,235,341,259,361,250,368,189,365], "#78a293")
            if(cat.outfitGear==="cape") {
                poly([103,246,170,267,219,241,211,260,171,282,109,263],"#b6a575")
                poly([166,270,178,270,182,280,172,286,163,280],"#e0cc8a")
            }
            if(cat.outfitGear==="bow") {
                poly([107,249,172,269,223,246,219,263,172,285,112,264],"#d8caa0")
                poly([172,283,117,264,114,318],"#dabd77")
                poly([172,283,226,261,231,316],"#dabd77")
                poly([162,274,182,272,185,295,161,297],"#ab8b50")
            }
            poly([74,139,61,65,120,107,200,102,252,57,250,154,270,192,244,246,173,272,102,251,65,206], "#67968e")
            poly([61,65,107,114,76,144], "#3d466c")
            poly([252,57,243,146,210,108], "#354c78")
            poly([74,139,153,127,173,272,102,251,65,206], "#7aa599")
            poly([153,127,250,154,270,192,244,246,173,272], "#3c697d")
            poly([89,174,121,155,147,170,145,204,116,218,90,201], "#dad588")
            poly([173,170,204,153,230,172,234,204,203,217,178,204], "#c7d588")
            poly([120,162,128,184,120,208,112,184], "#0a1e30")
            poly([204,161,212,183,204,208,196,183], "#071a2c")
            function lid(points, color, middle) {
                c.save(); c.beginPath(); c.moveTo(points[0],points[1]);
                for(let i=2;i<points.length;i+=2) c.lineTo(points[i],points[i+1]);
                c.closePath(); c.clip();
                c.fillStyle=color; c.beginPath(); c.moveTo(middle-42,145); c.lineTo(middle+42,145);
                let level=151+78*cat.eyelid;
                c.lineTo(middle+42,level-8); c.quadraticCurveTo(middle,level+10,middle-42,level-8); c.closePath(); c.fill(); c.restore();
            }
            if(cat.eyelid > 0) {
                lid([89,174,121,155,147,170,145,204,116,218,90,201],"#7aa599",118);
                lid([173,170,204,153,230,172,234,204,203,217,178,204],"#3c697d",204);
            }
            poly([147,214,175,212,162,231], "#bca5a2")
            c.strokeStyle = "#192e4a"; c.lineWidth = 3; c.beginPath(); c.moveTo(161,229); c.lineTo(163,246); c.lineTo(138,239); c.moveTo(163,246); c.lineTo(187,237); c.stroke()
            if(cat.faceGear==="eyepatch") {
                // The strap disappears behind the head contour, just left of the ear.
                c.save();c.beginPath();c.moveTo(74,139);
                for(let p of [[120,107],[200,102],[250,154],[270,192],[244,246],[173,272],[102,251],[65,206]])c.lineTo(p[0],p[1]);
                c.closePath();c.clip();
                c.strokeStyle="#20283d";c.lineWidth=11;c.beginPath();
                c.moveTo(130,167);c.lineTo(190,91);
                c.moveTo(103,201);c.lineTo(81,236);c.stroke();c.restore()
                // Cover the whole eye; both the patch and strap remain behind the whiskers.
                poly([83,168,121,149,154,167,151,210,118,232,84,210],"#19243d")
                poly([91,173,121,158,145,173,142,205,118,222,92,204],"#303854")
                c.strokeStyle="#b6a57b";c.lineWidth=2;c.beginPath();c.moveTo(103,182);c.lineTo(130,198);c.moveTo(130,182);c.lineTo(103,198);c.stroke()
            }
            c.strokeStyle = "#bdd2ae"; c.lineWidth = 2
            for(let i=0;i<3;i++){ c.beginPath();c.moveTo(127,225+i*6);c.lineTo(42,211+i*15);c.moveTo(198,225+i*6);c.lineTo(284,210+i*15);c.stroke() }
            if(cat.faceGear==="glasses") {
                c.strokeStyle="#111625";c.lineWidth=6;c.strokeRect(86,166,62,47);c.strokeRect(174,166,62,47);
                c.beginPath();c.moveTo(148,185);c.lineTo(174,185);c.moveTo(86,177);c.lineTo(69,169);c.moveTo(236,177);c.lineTo(258,170);c.stroke()
            }
            if(cat.headGear==="laurel") {
                c.strokeStyle="#9b9054";c.lineWidth=4;c.beginPath();c.moveTo(83,156);c.quadraticCurveTo(85,94,153,100);c.moveTo(246,151);c.quadraticCurveTo(240,92,174,100);c.stroke()
                function leaf(x,y,angle,color) {
                    c.save();c.translate(x,y);c.rotate(angle)
                    poly([0,5,-12,-6,-12,-20,0,-36,12,-20,12,-6],color)
                    c.strokeStyle="#7e874d";c.lineWidth=1.5;c.beginPath();c.moveTo(0,2);c.lineTo(0,-25);c.stroke();c.restore()
                }
                for(let i=0;i<5;i++) {
                    leaf(85+i*14,154-i*11,-0.65+i*0.09,i%2?"#a9b26b":"#d2c985")
                    leaf(246-i*14,151-i*11,0.65-i*0.09,i%2?"#a9b26b":"#d2c985")
                }
            }
            if(cat.headGear==="foil") {
                poly([84,120,105,93,158,36,212,91,241,117,166,135],"#aebac4")
                poly([105,93,158,36,151,110,84,120],"#d5dee0")
                poly([158,36,177,106,212,91],"#8598ad")
                poly([151,110,177,106,241,117,166,135,84,120],"#a0b0bd")
                poly([84,120,166,130,241,117,238,129,166,142,85,132],"#748b9e")
            }
            if(cat.headGear==="scholar") {
            poly([96,91,211,83,224,112,170,130,99,119], "#253442")
            poly([42,79,162,36,282,69,164,106], "#bcc16b")
            poly([42,79,164,106,282,69,270,82,163,119,44,90], "#596854")
            c.strokeStyle = "#d9c56f"; c.lineWidth = 3; c.beginPath(); c.moveTo(267,78); c.lineTo(272,132); c.stroke()
            poly([267,130,277,130,281,150,263,149], "#c6b663")
            }
            let seed = 71; for(let i=0;i<1800;i++) { seed=(seed*16807)%2147483647; let x=seed%230+50; seed=(seed*16807)%2147483647; let y=seed%300+45; if(cat.outfitGear==="kimono" && y>270 && x>72 && x<260) continue; c.fillStyle=i%2 ? Qt.rgba(1,1,1,0.025) : Qt.rgba(0,0,0,0.04); c.fillRect(x,y,2,2) }
        }
    }
}
