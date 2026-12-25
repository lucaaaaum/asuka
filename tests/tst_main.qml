import QtQuick
import QtTest

TestCase {
    id: testCase
    name: "Main"

    function test_theWindowOpens() {
        const component = Qt.createComponent("../src/qml/Main.qml");
        compare(component.status, Component.Ready, component.errorString());
        const window = createTemporaryObject(component, testCase);
        verify(window.visible);
    }
}
