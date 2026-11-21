pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Basic as Basic
import QtQuick.Layouts
import QtQuick.Shapes
import UI

Basic.Button {
    id: control

    property string fieldLabel: "Дата"

    readonly property var dateLocale: Qt.locale("ru_RU")
    readonly property string dateFormat: "dd.MM.yyyy"

    implicitWidth: 180
    implicitHeight: 44
    padding: 0
    topPadding: 12
    bottomPadding: 6
    hoverEnabled: true
    Accessible.name: "Дата операции, " + text
    onClicked: calendar.open()
    onVisibleChanged: if (!visible) calendar.close()

    contentItem: RowLayout {
        spacing: 8

        EditorialText {
            Layout.fillWidth: true
            text: control.text
            font.family: DesktopTheme.mono
        }

        Shape {
            Layout.preferredWidth: 24
            Layout.preferredHeight: 24

            ShapePath {
                strokeWidth: 1.5
                strokeColor: control.hovered ? DesktopTheme.accent : DesktopTheme.ink
                fillColor: "transparent"
                capStyle: ShapePath.RoundCap
                joinStyle: ShapePath.RoundJoin
                PathSvg { path: "M4 6h16v14H4z M8 4v4 M16 4v4 M4 10h16 M8 14h2 M14 14h2" }
            }
        }
    }

    background: Rectangle {
        color: control.down ? DesktopTheme.soft : "transparent"

        EditorialText {
            text: control.fieldLabel
            font.pixelSize: 11
            color: DesktopTheme.muted
        }

        Rectangle {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            height: 1
            color: control.visualFocus ? DesktopTheme.accent : DesktopTheme.line
        }
    }

    Basic.Popup {
        id: calendar

        property int monthIndex: 0

        parent: Overlay.overlay
        z: 1
        width: Math.min(320, parent.width - 24)
        padding: 16
        modal: true
        dim: false
        focus: true
        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

        function positionAtField() {
            const field = control.mapToItem(parent, 0, 0)
            x = Math.max(12, Math.min(field.x, parent.width - width - 12))
            const fieldTop = field.y
            const below = fieldTop + control.height + 6
            const preferred = below + height <= parent.height - 12
                ? below : fieldTop - height - 6
            y = Math.max(12, Math.min(preferred, parent.height - height - 12))
        }

        Basic.CalendarModel {
            id: months
            from: "0001-01-01"
            to: "9999-12-31"
        }

        function chooseDate(dateText: string) {
            control.text = dateText
            close()
        }

        onAboutToShow: {
            const parts = control.text.split(".")
            const index = months.indexOf(Number(parts[2]), Number(parts[1]) - 1)
            const today = new Date()
            monthIndex = index >= 0 ? index : months.indexOf(today.getFullYear(), today.getMonth())
            positionAtField()
        }

        onOpened: positionAtField()

        Connections {
            target: calendar.parent
            function onWidthChanged() { if (calendar.visible) calendar.positionAtField() }
            function onHeightChanged() { if (calendar.visible) calendar.positionAtField() }
        }

        background: Rectangle {
            color: DesktopTheme.paper
            border.width: 1
            border.color: DesktopTheme.ink
        }

        contentItem: ColumnLayout {
            spacing: 8

            RowLayout {
                Layout.fillWidth: true
                spacing: 8

                ActionButton {
                    implicitWidth: 36
                    text: "‹"
                    Accessible.name: "Предыдущий месяц"
                    enabled: calendar.monthIndex > 0
                    onClicked: --calendar.monthIndex
                }

                EditorialText {
                    Layout.fillWidth: true
                    text: month.title.charAt(0).toUpperCase() + month.title.slice(1)
                    font.family: DesktopTheme.serif
                    font.pixelSize: 17
                    horizontalAlignment: Text.AlignHCenter
                }

                ActionButton {
                    implicitWidth: 36
                    text: "›"
                    Accessible.name: "Следующий месяц"
                    enabled: calendar.monthIndex + 1 < months.count
                    onClicked: ++calendar.monthIndex
                }
            }

            Basic.DayOfWeekRow {
                Layout.fillWidth: true
                locale: control.dateLocale
                spacing: 0

                delegate: EditorialText {
                    required property string shortName
                    text: shortName
                    font.family: DesktopTheme.mono
                    font.pixelSize: 11
                    color: DesktopTheme.muted
                    horizontalAlignment: Text.AlignHCenter
                }
            }

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 1
                color: DesktopTheme.line
            }

            Basic.MonthGrid {
                id: month

                Layout.fillWidth: true
                Layout.preferredHeight: 216
                month: months.monthAt(calendar.monthIndex)
                year: months.yearAt(calendar.monthIndex)
                locale: control.dateLocale
                spacing: 0

                delegate: Basic.Button {
                    id: day

                    required property var model
                    readonly property string dateText: Qt.formatDate(model.date, control.dateFormat)
                    readonly property bool selected: dateText === control.text

                    text: String(model.day)
                    padding: 0
                    hoverEnabled: true
                    enabled: model.month === month.month
                    opacity: enabled ? 1 : 0
                    Accessible.name: dateText
                    Accessible.selected: selected
                    onClicked: calendar.chooseDate(dateText)

                    contentItem: EditorialText {
                        text: day.text
                        font.family: DesktopTheme.mono
                        font.pixelSize: 13
                        horizontalAlignment: Text.AlignHCenter
                        color: day.selected ? DesktopTheme.paper
                            : day.model.today ? DesktopTheme.accent : DesktopTheme.ink
                    }

                    background: Rectangle {
                        color: day.selected ? DesktopTheme.ink
                            : day.hovered || day.down ? DesktopTheme.soft : "transparent"
                        border.width: day.visualFocus ? 1 : 0
                        border.color: DesktopTheme.accent
                    }
                }
            }

            ActionButton {
                Layout.fillWidth: true
                text: "Сегодня"
                onClicked: calendar.chooseDate(Qt.formatDate(new Date(), control.dateFormat))
            }
        }
    }
}
