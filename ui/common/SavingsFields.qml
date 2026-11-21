pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic as Basic
import QtQuick.Layouts

ColumnLayout {
    id: fields
    required property var theme
    property bool editing: false
    property alias rateText: annualRate.text
    property alias payout: payoutBox.currentIndex
    property alias basis: basisBox.currentIndex
    required property Component dateFieldComponent
    property string startText: ""
    onStartTextChanged: if (startDate.item && startDate.item.text !== startText) startDate.item.text = startText
    property alias paymentDay: dayBox.value
    spacing: 6

    component Label: Text {
        Layout.fillWidth: true
        color: fields.theme.muted
        font.family: fields.theme.sans
        font.pixelSize: 12
        wrapMode: Text.Wrap
    }
    component Input: Basic.TextField {
        id: input
        Layout.fillWidth: true
        implicitHeight: 38
        padding: 0
        font.family: fields.theme.sans
        font.pixelSize: 14
        color: fields.theme.ink
        placeholderTextColor: fields.theme.muted
        selectionColor: fields.theme.ink
        selectedTextColor: fields.theme.paper
        background: Rectangle {
            color: "transparent"
            Rectangle {
                anchors.left: parent.left; anchors.right: parent.right; anchors.bottom: parent.bottom
                height: 1
                color: input.activeFocus ? fields.theme.accent : fields.theme.line
            }
        }
    }
    component Choice: Basic.ComboBox {
        id: choice
        Layout.fillWidth: true
        implicitHeight: 40
        leftPadding: 0; rightPadding: 22
        font.family: fields.theme.sans
        font.pixelSize: 14
        contentItem: Text {
            text: choice.displayText
            font: choice.font
            color: fields.theme.ink
            elide: Text.ElideRight
            verticalAlignment: Text.AlignVCenter
        }
        indicator: Text {
            anchors.right: parent.right; anchors.verticalCenter: parent.verticalCenter
            text: "▾"; color: fields.theme.ink
        }
        background: Rectangle {
            color: "transparent"
            Rectangle {
                anchors.bottom: parent.bottom; width: parent.width; height: 1
                color: choice.activeFocus ? fields.theme.accent : fields.theme.line
            }
        }
        delegate: Basic.ItemDelegate {
            required property var modelData
            width: choice.width
            text: String(modelData)
            font: choice.font
            palette.text: fields.theme.ink
            palette.highlight: fields.theme.soft
            palette.highlightedText: fields.theme.ink
        }
        popup: Basic.Popup {
            y: choice.height
            width: choice.width
            padding: 1
            implicitHeight: Math.min(contentItem.implicitHeight + 2, 220)
            background: Rectangle { color: fields.theme.paper; border.color: fields.theme.ink }
            contentItem: ListView {
                implicitHeight: contentHeight
                model: choice.delegateModel
                currentIndex: choice.highlightedIndex
                clip: true
                boundsBehavior: Flickable.StopAtBounds
            }
        }
    }

    Label { text: "Доходность, % годовых" }
    Input {
        id: annualRate
        Accessible.name: "Годовая доходность"
        placeholderText: "Например, 13,5 %"
        inputMethodHints: Qt.ImhFormattedNumbersOnly
        validator: RegularExpressionValidator { regularExpression: /^[0-9.,%\s]*$/ }
    }
    Label { Layout.topMargin: 6; text: "Выплата процентов" }
    Choice {
        id: payoutBox
        model: ["Каждый день", "Раз в месяц"]
        enabled: !fields.editing
        Accessible.name: "Частота выплаты процентов"
        onActivated: if (currentIndex === 0) basisBox.currentIndex = 0
    }
    Label { visible: payoutBox.currentIndex === 1; text: "Расчёт процентов" }
    Choice {
        id: basisBox
        visible: payoutBox.currentIndex === 1
        enabled: !fields.editing
        model: ["Минимум каждого дня", "Минимум за весь период"]
        Accessible.name: "Тип накопительного счёта"
    }
    RowLayout {
        Layout.fillWidth: true
        spacing: 14
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 4
            Label { text: "Начало расчёта" }
            Loader {
                id: startDate
                Layout.fillWidth: true
                enabled: !fields.editing
                sourceComponent: fields.dateFieldComponent
                onLoaded: item.text = fields.startText
            }
            Connections {
                target: startDate.item
                function onTextChanged() { fields.startText = startDate.item.text }
            }
        }
        ColumnLayout {
            visible: payoutBox.currentIndex === 1
            Layout.preferredWidth: 112
            spacing: 4
            Label { text: "День выплаты" }
            Basic.SpinBox {
                id: dayBox
                Layout.fillWidth: true
                implicitHeight: 38
                from: 1; to: 31; value: 1
                editable: true
                enabled: !fields.editing
                font.family: fields.theme.mono
                font.pixelSize: 14
                palette.base: fields.theme.paper
                palette.button: fields.theme.soft
                palette.text: fields.theme.ink
                palette.buttonText: fields.theme.ink
                palette.highlight: fields.theme.accent
                Accessible.name: "День ежемесячной выплаты"
            }
        }
    }
}
