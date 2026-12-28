import QtQuick
import QtQuick.Controls
import QtQuick.Controls.impl
import QtQuick.Layouts

import Style 1.0

import "../Controls2"
import "../Controls2/TextTypes"

RadioItemType {
    id: root

    property bool showWarning: false
    property string pingText

    signal settingsRequested()

    Item {
        Layout.preferredWidth: 48
        Layout.preferredHeight: 48

        visible: root.showWarning

        IconImage {
            anchors.centerIn: parent
            width: 24
            height: 24

            source: "qrc:/images/controls/alert-circle.svg"
            sourceSize: Qt.size(24, 24)
            color: AmneziaStyle.color.statusWarning
        }
    }

    CaptionTextType {
        Layout.alignment: Qt.AlignVCenter
        Layout.rightMargin: 8

        visible: root.pingText !== ""
        text: root.pingText
    }

    IconButtonType {
        icon.source: "qrc:/images/controls/settings.svg"
        Accessible.name: qsTr("Server settings")

        onClicked: root.settingsRequested()
    }
}
