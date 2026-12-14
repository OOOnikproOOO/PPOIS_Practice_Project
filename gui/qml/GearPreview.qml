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
        if(item==="glasses") {
            c.strokeStyle="#111625";c.lineWidth=6;c.strokeRect(12,31,40,34);c.strokeRect(68,31,40,34)
            c.beginPath();c.moveTo(52,44);c.lineTo(68,44);c.stroke()
            c.strokeStyle="#d2c890";c.lineWidth=2
            c.strokeRect(9,28,46,40);c.strokeRect(15,34,34,28)
            c.strokeRect(65,28,46,40);c.strokeRect(71,34,34,28)
            c.beginPath();c.moveTo(55,41);c.lineTo(65,41);c.moveTo(55,47);c.lineTo(65,47);c.stroke()
        }
        if(item==="laurel") {
            c.save();c.translate(0,8)
            c.beginPath();c.arc(60,47,30,0.2,Math.PI-0.2);c.stroke()
            for(let i=0;i<4;i++) {
                let x=28+i*7,y=65-i*12
                poly([x,y,x-17,y-11,x-16,y-23,x-7,y-29,x+3,y-17],"#c7c080")
                let z=120-x;poly([z,y,z+17,y-11,z+16,y-23,z+7,y-29,z-3,y-17],"#c7c080")
            }
            c.restore()
        }
        if(item==="eyepatch") {
            c.lineWidth=7;c.strokeStyle="#d2c890";c.beginPath();c.moveTo(65,33);c.lineTo(103,8);c.moveTo(44,59);c.lineTo(20,88);c.stroke()
            c.lineWidth=3;c.strokeStyle="#20283d";c.stroke()
            c.lineWidth=2;c.strokeStyle="#d2c890"
            poly([34,29,60,21,84,34,81,62,59,80,36,63],"#303854")
            c.beginPath();c.moveTo(47,39);c.lineTo(70,59);c.moveTo(70,39);c.lineTo(47,59);c.stroke()
        }
        if(item==="bandana") {
            c.lineJoin="miter"
            poly([16,25,91,23,58,87],"#b56e64")
            poly([16,25,55,43,58,87],"#c88a76")
            poly([91,23,107,14,117,24,101,32],"#c88a76")
            poly([97,30,113,42,115,58,97,46],"#b56e64")
            poly([89,23,97,23,102,34,94,37],"#c88a76")
        }
        if(item==="collar") {
            poly([14,25,60,37,106,25,110,48,84,78,60,50,36,78,10,48],"#eee5c2")
            poly([14,25,60,37,106,25,108,34,60,47,12,34],"#d7d0ac")
            poly([60,49,70,58,66,69,54,69,50,58],"#bb8d44")
        }
        if(item==="cape"){poly([44,15,76,15,108,85,12,85],"#65447e");poly([44,15,60,40,76,15],"#b9ae76")}
        if(item==="tophat") {
            poly([15,74,103,74,112,86,60,95,8,86],"#3c3057")
            poly([27,15,93,15,88,77,32,77],"#453257")
            poly([27,15,60,7,93,15,60,25],"#655078")
            poly([31,57,90,57,89,72,32,72],"#b56e64")
        }
        if(item==="wizard") {
            poly([22,77,64,7,83,19,91,77,113,88,59,96,7,88],"#51406d")
            poly([64,7,83,19,77,35,67,26],"#302843")
            poly([22,77,91,77,113,88,59,96,7,88],"#3a305b")
            c.fillStyle="#dfcb7a";c.beginPath();c.arc(54,52,12,0,7);c.fill();c.fillStyle="#51406d";c.beginPath();c.arc(60,47,11,0,7);c.fill()
            poly([77,51,80,56,85,59,80,62,77,68,74,62,69,59,74,56],"#dfcb7a")
        }
    }
}
