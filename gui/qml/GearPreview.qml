import QtQuick
Canvas {
    id: gear
    property string item: "none"
    implicitWidth: 112; implicitHeight: 100
    onItemChanged: requestPaint()
    onPaint: {
        let c=getContext("2d");c.reset();c.scale(width/120,height/100);c.lineWidth=2;c.strokeStyle="#d2c890";c.lineJoin="round"
        function poly(p,color){c.fillStyle=color;c.beginPath();c.moveTo(p[0],p[1]);for(let i=2;i<p.length;i+=2)c.lineTo(p[i],p[i+1]);c.closePath();c.fill();c.stroke()}
        if(item==="none"){c.beginPath();c.arc(60,50,28,0,7);c.moveTo(40,70);c.lineTo(80,30);c.stroke()}
        if(item==="scholar"){poly([12,36,60,14,108,36,60,58],"#b5b967");poly([34,48,60,58,86,48,86,67,60,77,34,67],"#354767");c.beginPath();c.moveTo(103,37);c.lineTo(103,78);c.stroke()}
        if(item==="bow"){poly([58,48,19,24,19,76],"#d8c17a");poly([62,48,101,24,101,76],"#d8c17a");poly([53,40,67,40,67,57,53,57],"#b79b55")}
        if(item==="glasses"){c.strokeRect(12,31,40,34);c.strokeRect(68,31,40,34);c.beginPath();c.moveTo(52,44);c.lineTo(68,44);c.stroke()}
        if(item==="laurel") {
            c.beginPath();c.arc(60,47,30,0.2,Math.PI-0.2);c.stroke()
            for(let i=0;i<4;i++){let x=28+i*6,y=58-i*12;poly([x,y,x-12,y-9,x-10,y-20,x+4,y-8],"#b6b674");let r=120-x;poly([r,y,r+12,y-9,r+10,y-20,r-4,y-8],"#b6b674")}
        }
        if(item==="eyepatch") {
            c.lineWidth=5;c.strokeStyle="#99acb4";c.beginPath();c.moveTo(12,21);c.lineTo(108,75);c.stroke()
            poly([34,29,60,21,84,34,81,62,59,80,36,63],"#303854")
            c.beginPath();c.moveTo(47,39);c.lineTo(70,59);c.moveTo(70,39);c.lineTo(47,59);c.stroke()
        }
        if(item==="sweater") {
            poly([35,17,47,22,73,22,85,17,112,41,97,58,87,48,90,88,30,88,33,48,23,58,8,41],"#b56e64")
            c.beginPath();c.moveTo(47,22);c.quadraticCurveTo(60,44,73,22);c.moveTo(34,58);c.lineTo(86,58);c.moveTo(32,71);c.lineTo(88,71);c.stroke()
        }
        if(item==="cape"){poly([44,15,76,15,108,85,12,85],"#65447e");poly([44,15,60,40,76,15],"#b9ae76")}
        if(item==="foil") {
            poly([14,71,60,12,105,69,62,86],"#aebac4")
            poly([14,71,60,12,54,71],"#d5dee0")
            poly([60,12,72,67,105,69],"#8598ad")
            poly([14,71,62,80,105,69,103,81,62,93,15,82],"#748b9e")
        }
    }
}
