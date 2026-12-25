pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

Page {
    id: screen

    required property LibraryModel library
    required property string documentId

    signal leaveRequested
    signal scanRequested(documentId: string)

    header: ToolBar {
        Material.background: "transparent"
        Material.elevation: 0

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
                Layout.rightMargin: 16
                elide: Text.ElideRight
                font.pixelSize: 18
                text: screen.library.titleOf(screen.documentId)
            }
        }
    }

    GridView {
        id: grid
        objectName: "pages"

        readonly property int columns: Math.max(2, Math.floor(width / 180))

        anchors.fill: parent
        anchors.margins: 12
        cellWidth: width / columns
        cellHeight: cellWidth * 1.4 + 24
        clip: true
        model: screen.library.pagesOf(screen.documentId)

        delegate: Item {
            id: cell

            required property int index
            required property url modelData

            width: GridView.view.cellWidth
            height: GridView.view.cellHeight

            Image {
                anchors.fill: parent
                anchors.margins: 6
                anchors.bottomMargin: 26
                asynchronous: true
                fillMode: Image.PreserveAspectFit
                source: cell.modelData
                sourceSize.height: 480
                Accessible.role: Accessible.Graphic
                Accessible.name: qsTr("Page %1").arg(cell.index + 1)
            }

            Label {
                anchors.bottom: parent.bottom
                anchors.horizontalCenter: parent.horizontalCenter
                opacity: 0.7
                text: cell.index + 1
            }
        }
    }

    footer: Pane {
        RowLayout {
            anchors.fill: parent
            spacing: 12

            Button {
                objectName: "scanMore"
                Layout.fillWidth: true
                flat: true
                text: qsTr("Scan more pages")
                onClicked: screen.scanRequested(screen.documentId)
            }

            Button {
                objectName: "openPdf"
                Layout.fillWidth: true
                highlighted: true
                text: qsTr("Open the PDF")
                onClicked: Qt.openUrlExternally(screen.library.pdfOf(screen.documentId))
            }
        }
    }
}
