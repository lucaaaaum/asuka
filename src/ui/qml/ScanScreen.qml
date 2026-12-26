import QtCore as Core
import QtMultimedia
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Shapes

Page {
    id: screen

    required property Scanner scanner
    required property Settings settings
    required property cameraDevice cameraDevice
    property string documentId
    property string newTitle

    readonly property color good: "#2fbf71"
    readonly property bool pageScanned: scanner.phase === Scanner.Scanned
    readonly property bool cameraAllowed: permission.status === Qt.PermissionStatus.Granted
    readonly property bool cameraFound: cameraDevice.videoFormats.length > 0

    readonly property string status: {
        if (scanArea.choosing)
            return qsTr("Drag the box around the book, with some room to spare. Only what is inside it is scanned.");
        if (permission.status === Qt.PermissionStatus.Denied)
            return qsTr("asuka needs the camera to scan. Allow it in the system's settings.");
        if (!cameraFound)
            return qsTr("No camera found.");
        if (session.camera && session.camera.error !== Camera.NoError)
            return qsTr("The camera is not available: %1").arg(session.camera.errorString);
        switch (scanner.phase) {
        case Scanner.Steadying:
            return qsTr("Got it, hold still…");
        case Scanner.Scanned:
            return qsTr("Page %1 is ready. Turn to the next one!").arg(scanner.pageCount);
        default:
            return scanArea.limited ? qsTr("Put the page inside the box.") : qsTr("Point the camera at a page.");
        }
    }

    signal leaveRequested
    signal finished(documentId: string)

    StackView.onActivated: {
        if (permission.status === Qt.PermissionStatus.Undetermined)
            permission.request();
    }
    StackView.onDeactivating: scanner.stop()

    Component.onCompleted: {
        scanner.videoSink = video.videoSink;
        if (documentId)
            scanner.resume(documentId);
        else
            scanner.startNew(newTitle);
    }

    Connections {
        target: screen.scanner
        function onFinished(documentId) {
            screen.finished(documentId);
        }
        function onPageAdded() {
            flash.restart();
        }
    }

    Core.CameraPermission {
        id: permission
    }

    CaptureSession {
        id: session
        videoOutput: video
    }

    // Qt opens the default camera as soon as a Camera exists, even an inactive one.
    Instantiator {
        model: screen.cameraFound ? 1 : 0
        onObjectAdded: (index, object) => session.camera = object

        delegate: Camera {
            function sharpestFormat() {
                const smooth = cameraDevice.videoFormats.filter(format => format.maxFrameRate >= 10);
                const pixels = format => format.resolution.width * format.resolution.height;
                return smooth.sort((a, b) => pixels(b) - pixels(a))[0];
            }

            cameraDevice: screen.cameraDevice
            active: screen.cameraAllowed && !screen.scanner.finishing
            onCameraDeviceChanged: {
                const format = sharpestFormat();
                if (format)
                    cameraFormat = format;
            }
            Component.onCompleted: cameraDeviceChanged()
        }
    }

    header: ToolBar {

        RowLayout {
            anchors.fill: parent

            ToolButton {
                objectName: "leave"
                enabled: !screen.scanner.finishing
                text: "←"
                font.pixelSize: 22
                Accessible.name: qsTr("Back to my books")
                onClicked: screen.leaveRequested()
            }

            Label {
                Layout.fillWidth: true
                font.pixelSize: 18
                text: qsTr("Pages: %1").arg(screen.scanner.pageCount)
            }

            Button {
                objectName: "finish"
                Layout.rightMargin: 12
                enabled: screen.scanner.pageCount > 0 && !screen.scanner.finishing
                highlighted: true
                text: qsTr("Finish")
                onClicked: screen.scanner.finish()
            }
        }
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            color: "black"
            clip: true

            VideoOutput {
                id: video
                anchors.fill: parent
            }

            ScanArea {
                id: scanArea
                x: video.contentRect.x
                y: video.contentRect.y
                width: video.contentRect.width
                height: video.contentRect.height
                settings: screen.settings
                hasVideo: video.sourceRect.width > 0
                onChoosingChanged: screen.scanner.paused = choosing
            }

            Shape {
                x: video.contentRect.x
                y: video.contentRect.y
                visible: !scanArea.choosing && screen.scanner.outline.length > 0

                ShapePath {
                    strokeColor: screen.pageScanned ? screen.good : "white"
                    strokeWidth: 4
                    fillColor: Qt.alpha(strokeColor, 0.15)
                    joinStyle: ShapePath.RoundJoin

                    PathPolyline {
                        path: {
                            const corners = screen.scanner.outline.map(corner => Qt.point(corner.x * video.contentRect.width, corner.y * video.contentRect.height));
                            return corners.length ? corners.concat([corners[0]]) : [];
                        }
                    }
                }
            }

            Rectangle {
                anchors.fill: parent
                color: "white"
                opacity: 0

                NumberAnimation on opacity {
                    id: flash
                    running: false
                    from: 0.6
                    to: 0
                    duration: 300
                }
            }
        }

        Pane {
            Layout.fillWidth: true
            Layout.preferredHeight: 260

            RowLayout {
                anchors.fill: parent
                spacing: 16

                Rectangle {
                    Layout.fillHeight: true
                    Layout.preferredWidth: height * 0.75
                    color: "transparent"
                    border.width: 2
                    border.color: screen.pageScanned ? screen.good : palette.mid
                    radius: 4

                    ImageView {
                        objectName: "preview"
                        anchors.fill: parent
                        anchors.margins: 4
                        image: screen.scanner.preview
                        Accessible.role: Accessible.Graphic
                        Accessible.name: qsTr("Preview of the page")
                    }
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: true

                    Label {
                        objectName: "status"
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        verticalAlignment: Text.AlignVCenter
                        font.pixelSize: 20
                        color: screen.pageScanned && !scanArea.choosing ? screen.good : palette.windowText
                        wrapMode: Text.Wrap
                        text: screen.status
                        onTextChanged: Accessible.announce(screen.status)
                    }

                    Flow {
                        Layout.fillWidth: true
                        spacing: 8

                        Button {
                            objectName: "discard"
                            flat: true
                            visible: !scanArea.choosing && screen.pageScanned && screen.scanner.pageCount > 0
                            text: qsTr("Scan it again")
                            onClicked: screen.scanner.discardLastPage()
                        }

                        Button {
                            objectName: "chooseArea"
                            flat: true
                            visible: !scanArea.choosing
                            enabled: video.sourceRect.width > 0
                            text: qsTr("Choose the area")
                            onClicked: scanArea.choose()
                        }

                        Button {
                            objectName: "acceptArea"
                            highlighted: true
                            visible: scanArea.choosing
                            text: qsTr("Done")
                            onClicked: scanArea.accept()
                        }

                        Button {
                            objectName: "wholeFrame"
                            flat: true
                            visible: scanArea.choosing
                            text: qsTr("Use the whole image")
                            onClicked: scanArea.useWholeFrame()
                        }
                    }
                }
            }
        }
    }

    Rectangle {
        anchors.fill: parent
        visible: screen.scanner.finishing
        color: Qt.alpha("black", 0.8)

        MouseArea {
            anchors.fill: parent
        }

        ColumnLayout {
            anchors.centerIn: parent
            width: parent.width - 96
            spacing: 16

            Label {
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignHCenter
                font.pixelSize: 20
                color: "white"
                wrapMode: Text.Wrap
                text: qsTr("Making the PDF…")
            }

            ProgressBar {
                Layout.fillWidth: true
                to: Math.max(1, screen.scanner.pageCount)
                value: screen.scanner.finishedPages
            }
        }
    }
}
