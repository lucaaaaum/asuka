import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Page {
    id: screen

    required property Settings settings

    signal leaveRequested

    header: ToolBar {
        RowLayout {
            anchors.fill: parent

            ToolButton {
                objectName: "leave"
                text: "←"
                font.pixelSize: 22
                Accessible.name: qsTr("Back to my books")
                onClicked: screen.leaveRequested()
            }

            Label {
                Layout.fillWidth: true
                font.pixelSize: 18
                text: qsTr("Settings")
            }
        }
    }

    ColumnLayout {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: 20
        spacing: 8

        Switch {
            id: comparesText
            objectName: "comparesText"
            Layout.fillWidth: true
            enabled: screen.settings.canReadText
            checked: screen.settings.comparesText
            text: qsTr("Compare the text of the pages")
            onToggled: screen.settings.comparesText = checked
        }

        Label {
            Layout.fillWidth: true
            opacity: 0.7
            wrapMode: Text.Wrap
            text: screen.settings.canReadText ? qsTr("asuka reads each page to tell it from the last one. It gets more of them right, but takes longer on each page and uses more battery.") : qsTr("The text recognition data (Tesseract) is not installed on this device.")
        }
    }
}
