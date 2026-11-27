pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts

ColumnLayout {
    id: section

    required property var indicators
    required property color inkColor
    required property color mutedColor
    required property color lineColor
    required property string sansFont
    required property string serifFont
    required property string monoFont

    spacing: 8

    Text {
        Layout.fillWidth: true
        Layout.topMargin: 8
        text: "Ключевая ставка"
        font.family: section.sansFont
        font.pixelSize: 16
        color: section.inkColor
        wrapMode: Text.Wrap
    }

    Text {
        Layout.fillWidth: true
        text: section.indicators.keyRateText
        font.family: section.serifFont
        font.pixelSize: 28
        color: section.inkColor
    }

    Text {
        Layout.fillWidth: true
        text: section.indicators.keyRateCaption
        font.family: section.sansFont
        font.pixelSize: 12
        color: section.mutedColor
        wrapMode: Text.Wrap
    }

    Rectangle {
        Layout.fillWidth: true
        Layout.topMargin: 8
        Layout.bottomMargin: 8
        implicitHeight: 1
        color: section.lineColor
    }

    Text {
        Layout.fillWidth: true
        text: "Годовая инфляция"
        font.family: section.sansFont
        font.pixelSize: 16
        color: section.inkColor
        wrapMode: Text.Wrap
    }

    Text {
        Layout.fillWidth: true
        text: section.indicators.inflationText
        font.family: section.serifFont
        font.pixelSize: 28
        color: section.inkColor
    }

    Text {
        Layout.fillWidth: true
        text: section.indicators.inflationCaption
        font.family: section.sansFont
        font.pixelSize: 12
        color: section.mutedColor
        wrapMode: Text.Wrap
    }
}
