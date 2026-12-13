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
        if(item==="kimono") {
            c.lineJoin="miter"
            poly([36,13,48,20,72,20,84,13,112,40,103,71,87,64,92,91,28,91,33,64,17,71,8,40],"#b56e64")
            poly([36,13,60,44,79,20,84,13,64,52,48,69,39,62,54,43,31,19],"#d5a28a")
            poly([31,59,89,59,91,71,29,71],"#814e59")
            poly([56,58,66,58,67,73,55,73],"#d5a28a")
            poly([33,29,44,37,42,76,20,78,23,48],"#b56e64")
            poly([87,29,76,37,78,76,100,78,97,48],"#b56e64")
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
