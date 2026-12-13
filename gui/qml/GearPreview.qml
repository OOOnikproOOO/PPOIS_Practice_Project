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
        if(item==="crown")poly([16,75,8,24,34,44,60,12,86,44,112,24,104,75],"#d0b160")
        if(item==="headphones"){c.lineWidth=7;c.beginPath();c.arc(60,51,36,Math.PI,0);c.stroke();poly([17,45,35,45,35,78,17,78],"#466181");poly([85,45,103,45,103,78,85,78],"#466181")}
        if(item==="scarf"){poly([15,23,103,23,103,44,61,44,49,89,29,79,41,44,15,44],"#b56e64")}
        if(item==="cape"){poly([44,15,76,15,108,85,12,85],"#65447e");poly([44,15,60,40,76,15],"#b9ae76")}
        if(item==="antenna"){poly([22,69,98,69,106,85,14,85],"#688f94");c.beginPath();c.moveTo(60,70);c.lineTo(50,29);c.lineTo(24,12);c.moveTo(50,29);c.lineTo(87,10);c.stroke()}
    }
}
