import QtQuick 2.0
import calamares.slideshow 1.0

Presentation {
    Slide {
        Rectangle {
            anchors.fill: parent
            color: "#142239"
            Column {
                anchors.centerIn: parent
                width: parent.width * 0.82
                spacing: 18
                Image {
                    width: 90
                    height: width
                    source: "fuyi.svg"
                    anchors.horizontalCenter: parent.horizontalCenter
                }
                Text {
                    width: parent.width
                    horizontalAlignment: Text.AlignHCenter
                    text: "FuyiOS"
                    font.family: "Inter"
                    font.pixelSize: 32
                    font.bold: true
                    color: "#ffffff"
                }
                Text {
                    width: parent.width
                    horizontalAlignment: Text.AlignHCenter
                    text: "Abrí el buscador con Super + Espacio"
                    wrapMode: Text.WordWrap
                    font.family: "Inter"
                    font.pixelSize: 18
                    color: "#bbdafb"
                }
            }
        }
    }
}
