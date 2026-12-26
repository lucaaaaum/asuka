pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Page {
    id: screen

    required property LibraryModel library

    signal newRequested(title: string)
    signal scanRequested(documentId: string)
    signal documentRequested(documentId: string)
    signal settingsRequested

    StackView.onActivating: library.refresh()

    header: ToolBar {
        RowLayout {
            anchors.fill: parent

            Label {
                Layout.fillWidth: true
                Layout.leftMargin: 20
                font.pixelSize: 24
                font.bold: true
                text: qsTr("My books")
            }

            ToolButton {
                objectName: "settings"
                text: qsTr("Settings")
                onClicked: screen.settingsRequested()
            }
        }
    }

    ListView {
        id: list
        objectName: "documents"
        anchors.fill: parent
        bottomMargin: 96
        clip: true
        model: screen.library

        delegate: ItemDelegate {
            id: row

            required property string documentId
            required property string title
            required property int pageCount
            required property bool finished
            required property url cover

            width: ListView.view.width
            leftPadding: 20
            rightPadding: 8
            onClicked: finished ? screen.documentRequested(documentId) : screen.scanRequested(documentId)

            contentItem: RowLayout {
                spacing: 16

                Image {
                    Layout.preferredWidth: 52
                    Layout.preferredHeight: 72
                    asynchronous: true
                    fillMode: Image.PreserveAspectFit
                    source: row.cover
                    sourceSize.height: 144
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 4

                    Label {
                        Layout.fillWidth: true
                        elide: Text.ElideRight
                        font.pixelSize: 17
                        text: row.title
                    }

                    Label {
                        Layout.fillWidth: true
                        elide: Text.ElideRight
                        opacity: 0.7
                        text: (row.finished ? qsTr("Pages: %1") : qsTr("Pages: %1 · in progress")).arg(row.pageCount)
                    }
                }

                ToolButton {
                    text: "⋮"
                    font.pixelSize: 20
                    Accessible.name: qsTr("Options for %1").arg(row.title)
                    onClicked: options.open()

                    Menu {
                        id: options
                        y: parent.height

                        MenuItem {
                            text: qsTr("Rename")
                            onTriggered: renaming.ask(row.documentId, row.title)
                        }

                        MenuItem {
                            text: qsTr("Delete")
                            onTriggered: deleting.ask(row.documentId, row.title)
                        }
                    }
                }
            }
        }
    }

    ColumnLayout {
        anchors.centerIn: parent
        width: parent.width - 64
        spacing: 8
        visible: screen.library.count === 0

        Label {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            font.pixelSize: 20
            wrapMode: Text.Wrap
            text: qsTr("No books yet")
        }

        Label {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            opacity: 0.7
            wrapMode: Text.Wrap
            text: qsTr("Scan the first one with your camera. You can stop halfway and go on later.")
        }
    }

    Button {
        objectName: "newDocument"
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.margins: 20
        highlighted: true
        padding: 20
        font.pixelSize: 16
        text: qsTr("Scan a book")
        onClicked: screen.newRequested(qsTr("Book of %1").arg(new Date().toLocaleString(Qt.locale(), Locale.ShortFormat)))
    }

    Dialog {
        id: renaming

        property string documentId

        function ask(id, title) {
            documentId = id;
            newTitle.text = title;
            open();
            newTitle.selectAll();
            newTitle.forceActiveFocus();
        }

        anchors.centerIn: parent
        width: Math.min(parent.width - 48, 400)
        modal: true
        title: qsTr("Rename")
        onAccepted: screen.library.rename(documentId, newTitle.text)

        TextField {
            id: newTitle
            width: parent.width
            maximumLength: 500
            Accessible.name: qsTr("Title")
            onAccepted: if (saveTitle.enabled)
                renaming.accept()
        }

        footer: DialogButtonBox {
            Button {
                flat: true
                text: qsTr("Cancel")
                DialogButtonBox.buttonRole: DialogButtonBox.RejectRole
            }

            Button {
                id: saveTitle
                flat: true
                enabled: newTitle.text.trim() !== ""
                text: qsTr("Save")
                DialogButtonBox.buttonRole: DialogButtonBox.AcceptRole
            }
        }
    }

    Dialog {
        id: deleting

        property string documentId

        function ask(id, title) {
            documentId = id;
            question.text = qsTr("“%1” and all its pages will be deleted. This cannot be undone.").arg(title);
            open();
        }

        anchors.centerIn: parent
        width: Math.min(parent.width - 48, 400)
        modal: true
        title: qsTr("Delete this book?")
        onAccepted: screen.library.remove(documentId)

        Label {
            id: question
            width: parent.width
            wrapMode: Text.Wrap
        }

        footer: DialogButtonBox {
            Button {
                flat: true
                text: qsTr("Cancel")
                DialogButtonBox.buttonRole: DialogButtonBox.RejectRole
            }

            Button {
                flat: true
                text: qsTr("Delete")
                DialogButtonBox.buttonRole: DialogButtonBox.AcceptRole
            }
        }
    }
}
