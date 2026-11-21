pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic as Basic
import QtQuick.Layouts
import QtQuick.Shapes

Basic.Button {
    id: control
    property string calendarTitle: "Дата операции"
    property color underlineColor: MobileTheme.line
    readonly property var dateLocale: Qt.locale("ru_RU")
    readonly property string dateFormat: "dd.MM.yyyy"
    font.family: MobileTheme.mono
    font.pixelSize: 14
    property string todayText: Qt.formatDate(new Date(), "dd.MM.yyyy")
    implicitHeight: 43
    padding: 0
    Accessible.name: "Дата, " + text
    onClicked: calendar.open()
    onVisibleChanged: if (!visible) calendar.close()
    onEnabledChanged: if (!enabled) calendar.close()

    contentItem: RowLayout {
        spacing: 6
        MobileEditorialText {
            Layout.fillWidth: true
            text: control.text
            font: control.font
        }
        Shape {
            Layout.preferredWidth: 20
            Layout.preferredHeight: 24
            ShapePath {
                strokeWidth: 1.5
                strokeColor: MobileTheme.ink
                fillColor: "transparent"
                capStyle: ShapePath.RoundCap
                joinStyle: ShapePath.RoundJoin
                PathSvg { path: "M2 6h16v14H2z M6 4v4 M14 4v4 M2 10h16 M6 14h2 M12 14h2" }
            }
        }
    }
    background: Rectangle {
        color: control.down ? MobileTheme.soft : "transparent"
        Rectangle {
            anchors.bottom: parent.bottom
            width: parent.width
            height: control.visualFocus ? 2 : 1
            color: control.visualFocus ? MobileTheme.accent : control.underlineColor
        }
    }
    MobileFormDialog {
        id: calendar
        parent: Basic.Overlay.overlay
        z: 1

        property int monthIndex: 0

        sheetStyle: true
        sheetDimColor: "#61031528"
        title: control.calendarTitle

        component CalendarButton: MobileActionButton {
            flat: false
            cornerRadius: 0
            font.family: MobileTheme.serif
            font.pixelSize: 24
            font.bold: false
            Layout.preferredWidth: 44
            implicitWidth: 44
            implicitHeight: 44
            padding: 0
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
            if (InputMethod.visible)
                InputMethod.hide()
            const date = control.text.split(".")
            const index = months.indexOf(Number(date[2]), Number(date[1]) - 1)
            const today = new Date()
            monthIndex = index >= 0 ? index : months.indexOf(today.getFullYear(), today.getMonth())
        }

        body: ColumnLayout {
            width: parent.width
            spacing: 0

            RowLayout {
                Layout.fillWidth: true
                Layout.bottomMargin: 10

                CalendarButton {
                    text: "‹"
                    Accessible.name: "Предыдущий месяц"
                    enabled: calendar.monthIndex > 0
                    onClicked: --calendar.monthIndex
                }

                MobileEditorialText {
                    Layout.fillWidth: true
                    text: month.title.charAt(0).toUpperCase() + month.title.slice(1)
                    font.family: MobileTheme.serif
                    font.pixelSize: 17
                    horizontalAlignment: Text.AlignHCenter
                }

                CalendarButton {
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

                delegate: MobileEditorialText {
                    required property string shortName

                    text: shortName
                    font.family: MobileTheme.mono
                    font.pixelSize: 11
                    color: MobileTheme.muted
                    horizontalAlignment: Text.AlignHCenter
                }
            }

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 1
                color: MobileTheme.line
            }

            Basic.MonthGrid {
                id: month

                Layout.fillWidth: true
                Layout.preferredHeight: 234
                month: months.monthAt(calendar.monthIndex)
                year: months.yearAt(calendar.monthIndex)
                locale: control.dateLocale
                spacing: 0

                delegate: Basic.Button {
                    id: day

                    required property var model
                    readonly property string dateText: Qt.formatDate(model.date, control.dateFormat)
                    readonly property bool selected: dateText === control.text

                    opacity: model.month === month.month ? 1 : 0
                    enabled: model.month === month.month
                    text: String(model.day)
                    padding: 0
                    Accessible.name: dateText
                    Accessible.selected: selected
                    onClicked: calendar.chooseDate(dateText)

                    contentItem: MobileEditorialText {
                        text: day.text
                        font.family: MobileTheme.mono
                        font.pixelSize: 13
                        horizontalAlignment: Text.AlignHCenter
                        color: day.selected ? MobileTheme.sidebar
                            : day.model.today ? MobileTheme.accent : MobileTheme.ink
                    }

                    background: Rectangle {
                        color: day.selected ? MobileTheme.ink : day.down ? MobileTheme.soft : "transparent"
                        border.width: day.visualFocus ? 1 : 0
                        border.color: MobileTheme.accent
                    }
                }
            }

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 1
                color: MobileTheme.line
            }

            MobileActionButton {
                Layout.fillWidth: true
                flat: true
                text: "Сегодня"
                actionColor: MobileTheme.accent
                onClicked: calendar.chooseDate(control.todayText)
            }
        }
    }
}
