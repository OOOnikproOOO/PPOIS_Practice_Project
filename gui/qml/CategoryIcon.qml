import QtQuick
Canvas {
    id: icon
    property string kind: "basic"
    property color ink: "#d8cb8c"
    implicitWidth: 56; implicitHeight: 56
    onKindChanged: requestPaint()
    onInkChanged: requestPaint()
    onWidthChanged: requestPaint()
    onPaint: {
        let c=getContext("2d");c.reset();c.scale(width/100,height/100);c.strokeStyle=ink;c.lineWidth=2.5*100/width;c.lineCap="round";c.lineJoin="round"
        function line(p){c.beginPath();c.moveTo(p[0],p[1]);for(let i=2;i<p.length;i+=2)c.lineTo(p[i],p[i+1]);c.stroke()}
        function ring(x,y,r){c.beginPath();c.arc(x,y,r,0,Math.PI*2);c.stroke()}
        if(kind==="basic"){line([50,10,82,42,50,74,18,42,50,10]);line([35,62,27,90,50,80,73,90,65,62]);ring(50,42,12)}
        if(kind==="mastery") {
            line([28,14,72,14,68,46,61,57,50,62,39,57,32,46,28,14])
            line([29,23,14,23,14,34,19,45,33,49])
            line([71,23,86,23,86,34,81,45,67,49])
            line([50,62,50,79]);line([37,79,63,79,71,90,29,90,37,79])
        }
        if(kind==="game"){line([24,90,76,90,70,78,67,35,78,35,78,13,65,13,65,23,55,23,55,13,45,13,45,23,35,23,35,13,22,13,22,35,33,35,30,78,24,90]);line([30,78,70,78])}
        if(kind==="training"){line([14,20,43,20,50,27,57,20,86,20,86,82,57,82,50,89,43,82,14,82,14,20]);line([50,27,50,89]);line([24,37,39,37]);line([61,37,76,37]);line([24,52,39,52]);line([61,52,76,52])}
        if(kind==="extra"){
            line([12,90,12,16,88,16,88,90]);line([12,25,88,25])
            line([16,29,42,29,35,48,25,62,16,66]);line([84,29,58,29,65,48,75,62,84,66])
            line([25,62,32,89,16,89]);line([75,62,68,89,84,89])
            line([24,32,20,50]);line([76,32,80,50]);line([37,90,63,90])
        }
        if(kind==="pirate"){line([50,10,50,73]);line([50,15,77,43,50,43]);line([42,26,22,57,42,57,42,26]);line([14,71,86,71,73,88,28,88,14,71])}
        if(kind==="scholar"){line([14,20,86,20,86,68,56,68,34,88,34,68,14,68,14,20]);line([28,35,72,35]);line([28,49,60,49])}
        if(kind==="star"){line([50,8,61,36,92,39,68,59,76,90,50,73,24,90,32,59,8,39,39,36,50,8]);ring(50,50,8)}
        if(kind==="pet"){line([20,43,18,12,40,30,60,30,82,12,80,43,86,62,72,84,50,92,28,84,14,62,20,43]);line([33,53,35,65]);line([65,53,63,65]);line([44,69,50,75,56,69]);line([50,75,50,82]);line([30,73,6,67]);line([70,73,94,67])}
    }
}
