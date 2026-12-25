import QtQuick
import QtQuick.Controls

ApplicationWindow {
    width: 400
    height: 800
    visible: true
    title: Application.name

    Label {
        anchors.centerIn: parent
        text: Application.name + " " + Application.version
    }
}
