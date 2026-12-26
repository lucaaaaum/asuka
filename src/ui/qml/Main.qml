import QtMultimedia
import QtQuick
import QtQuick.Controls

ApplicationWindow {
    id: window

    required property LibraryModel library
    required property Scanner scanner
    required property Settings settings
    property cameraDevice cameraDevice: devices.defaultVideoInput

    width: 420
    height: 840
    visible: true
    title: Application.name

    function leave() {
        if (!scanner.finishing && screens.depth > 1)
            screens.pop(null);
    }

    onClosing: close => {
        if (Qt.platform.os === "android" && screens.depth > 1) {
            close.accepted = false;
            leave();
        }
    }

    MediaDevices {
        id: devices
    }

    Shortcut {
        sequences: [StandardKey.Back, StandardKey.Cancel]
        onActivated: window.leave()
    }

    StackView {
        id: screens
        anchors.fill: parent
        initialItem: libraryScreen
    }

    Component {
        id: libraryScreen

        LibraryScreen {
            library: window.library
            onSettingsRequested: screens.push(settingsScreen)
            onNewRequested: title => screens.push(scanScreen, {
                    newTitle: title
                })
            onScanRequested: documentId => screens.push(scanScreen, {
                    documentId: documentId
                })
            onDocumentRequested: documentId => screens.push(documentScreen, {
                    documentId: documentId
                })
        }
    }

    Component {
        id: scanScreen

        ScanScreen {
            scanner: window.scanner
            settings: window.settings
            cameraDevice: window.cameraDevice
            onLeaveRequested: window.leave()
            onFinished: documentId => {
                window.library.refresh();
                screens.replace(null, [libraryScreen, documentScreen,
                    {
                        documentId: documentId
                    }
                ]);
            }
        }
    }

    Component {
        id: documentScreen

        DocumentScreen {
            library: window.library
            onLeaveRequested: window.leave()
            onScanRequested: documentId => screens.replace(scanScreen, {
                    documentId: documentId
                })
        }
    }

    Component {
        id: settingsScreen

        SettingsScreen {
            settings: window.settings
            onLeaveRequested: window.leave()
        }
    }

    Connections {
        target: window.library
        function onFailed(reason) {
            failure.show(reason);
        }
    }

    Connections {
        target: window.scanner
        function onFailed(reason) {
            failure.show(reason);
        }
    }

    Dialog {
        id: failure
        objectName: "failure"

        function show(reason) {
            message.text = reason;
            open();
        }

        anchors.centerIn: parent
        width: Math.min(parent.width - 48, 400)
        modal: true
        title: qsTr("Something went wrong")

        Label {
            id: message
            width: parent.width
            wrapMode: Text.Wrap
        }

        footer: DialogButtonBox {
            Button {
                flat: true
                text: qsTr("Close")
                DialogButtonBox.buttonRole: DialogButtonBox.AcceptRole
            }
        }
    }
}
