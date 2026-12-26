import QtQuick

Item {
    id: scanArea
    objectName: "scanArea"

    required property Settings settings
    required property bool hasVideo
    property bool choosing: false
    property rect draft: settings.wholeFrame

    readonly property rect area: choosing ? draft : settings.area
    readonly property bool limited: area !== settings.wholeFrame
    readonly property rect box: Qt.rect(area.x * width, area.y * height, area.width * width, area.height * height)
    readonly property color shade: Qt.alpha("black", 0.55)

    function choose() {
        draft = limited ? settings.area : Qt.rect(0.2, 0.2, 0.6, 0.6);
        choosing = true;
    }

    function accept() {
        settings.area = draft;
        choosing = false;
    }

    function useWholeFrame() {
        settings.area = settings.wholeFrame;
        choosing = false;
    }

    function moveBox(left, top) {
        draft = Qt.rect(clamp(left, 0, 1 - draft.width), clamp(top, 0, 1 - draft.height), draft.width, draft.height);
    }

    function moveCorner(x, y, movesLeft, movesTop) {
        const smallest = settings.smallestAreaSide;
        const left = movesLeft ? clamp(x, 0, draft.right - smallest) : draft.left;
        const right = movesLeft ? draft.right : clamp(x, draft.left + smallest, 1);
        const top = movesTop ? clamp(y, 0, draft.bottom - smallest) : draft.top;
        const bottom = movesTop ? draft.bottom : clamp(y, draft.top + smallest, 1);
        draft = Qt.rect(left, top, right - left, bottom - top);
    }

    function clamp(value, least, most) {
        return Math.max(least, Math.min(most, value));
    }

    visible: hasVideo && (choosing || limited)

    Rectangle {
        width: parent.width
        height: scanArea.box.y
        color: scanArea.shade
    }

    Rectangle {
        y: scanArea.box.y + scanArea.box.height
        width: parent.width
        height: parent.height - y
        color: scanArea.shade
    }

    Rectangle {
        y: scanArea.box.y
        width: scanArea.box.x
        height: scanArea.box.height
        color: scanArea.shade
    }

    Rectangle {
        x: scanArea.box.x + scanArea.box.width
        y: scanArea.box.y
        width: parent.width - x
        height: scanArea.box.height
        color: scanArea.shade
    }

    Rectangle {
        objectName: "areaBox"
        x: scanArea.box.x
        y: scanArea.box.y
        width: scanArea.box.width
        height: scanArea.box.height
        color: "transparent"
        border.color: "#ffc53d"
        border.width: scanArea.choosing ? 3 : 2

        MouseArea {
            property point grabbedAt

            anchors.fill: parent
            enabled: scanArea.choosing
            cursorShape: Qt.SizeAllCursor
            preventStealing: true
            onPressed: mouse => grabbedAt = Qt.point(mouse.x, mouse.y)
            onPositionChanged: mouse => {
                const corner = mapToItem(scanArea, mouse.x - grabbedAt.x, mouse.y - grabbedAt.y);
                scanArea.moveBox(corner.x / scanArea.width, corner.y / scanArea.height);
            }
        }
    }

    Repeater {
        model: [
            {
                name: "areaTopLeft",
                left: true,
                top: true
            },
            {
                name: "areaTopRight",
                left: false,
                top: true
            },
            {
                name: "areaBottomRight",
                left: false,
                top: false
            },
            {
                name: "areaBottomLeft",
                left: true,
                top: false
            }
        ]

        delegate: MouseArea {
            id: corner

            required property var modelData
            property point grabbedAt

            objectName: modelData.name
            width: 48
            height: 48
            x: scanArea.box.x + (modelData.left ? 0 : scanArea.box.width) - width / 2
            y: scanArea.box.y + (modelData.top ? 0 : scanArea.box.height) - height / 2
            visible: scanArea.choosing
            cursorShape: modelData.left === modelData.top ? Qt.SizeFDiagCursor : Qt.SizeBDiagCursor
            preventStealing: true
            onPressed: mouse => grabbedAt = Qt.point(mouse.x - width / 2, mouse.y - height / 2)
            onPositionChanged: mouse => {
                const at = mapToItem(scanArea, mouse.x - grabbedAt.x, mouse.y - grabbedAt.y);
                scanArea.moveCorner(at.x / scanArea.width, at.y / scanArea.height, modelData.left, modelData.top);
            }

            Rectangle {
                anchors.centerIn: parent
                width: 20
                height: 20
                radius: 10
                color: "#ffc53d"
                border.color: "black"
                border.width: 1
            }
        }
    }
}
