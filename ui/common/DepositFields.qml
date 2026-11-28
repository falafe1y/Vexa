pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic as Basic
import QtQuick.Layouts

ColumnLayout {
    id: fields
    required property var theme
    required property var ledger
    required property string currencyCode
    required property Component dateFieldComponent
    property bool editing: false
    property alias rateText: annualRate.text
    property alias payout: payoutBox.currentIndex
    property alias term: termBox.currentIndex
    property alias replenish: replenishCheck.checked
    property alias withdraw: withdrawCheck.checked
    property alias capitalize: capitalizeCheck.checked
    property string firstText: ""
    property string maturityText: ""
    readonly property string recipientId: recipientBox.currentValue || ""
    property var recipients: []
    spacing: 6

    function refreshRecipients(id) {
        if (!ledger) return
        recipients = ledger.depositRecipients(currencyCode)
        recipientBox.currentIndex = Math.max(0, recipientBox.indexOfValue(id || ""))
    }
    onCurrencyCodeChanged: refreshRecipients("")
    function reset(data) {
        rateText = data?.annualRateInput ?? ""
        payout = data?.depositPayout ?? 1
        term = data ? (data.depositMaturityDate ? 0 : 6) : 2
        replenish = data?.depositReplenishable ?? false
        withdraw = data?.depositWithdrawable ?? false
        capitalize = data?.depositCapitalized ?? true
        const dates = ledger.depositDefaults(payout,term)
        firstText = data?.depositFirstDate || dates.first
        maturityText = data?.depositMaturityDate || dates.maturity
        refreshRecipients(data?.depositRecipientId || "")
    }
    function defaults(changeFirst) {
        const dates = ledger.depositDefaults(payout,term)
        if (term !== 0) maturityText = dates.maturity
        if (changeFirst) firstText = dates.first
    }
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
            text: choice.textRole ? modelData[choice.textRole] : String(modelData)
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
        Accessible.name: "Доходность вклада"
        placeholderText: "Например, 13,5 %"
        inputMethodHints: Qt.ImhFormattedNumbersOnly
        validator: RegularExpressionValidator { regularExpression: /^[0-9.,%\s]*$/ }
    }
    Flow {
        Layout.fillWidth: true
        spacing: 8
        Basic.CheckBox {
            id: replenishCheck
            text: "Пополнение"
            enabled: !fields.editing
            font.family: fields.theme.sans
            font.pixelSize: 14
        }
        Basic.CheckBox {
            id: withdrawCheck
            text: "Снятие"
            enabled: !fields.editing
            font.family: fields.theme.sans
            font.pixelSize: 14
        }
        Basic.CheckBox {
            id: capitalizeCheck
            text: "Капитализация"
            checked: true
            enabled: !fields.editing
            font.family: fields.theme.sans
            font.pixelSize: 14
        }
    }
    Label { text: "Выплата процентов" }
    Choice {
        id: payoutBox
        model: ["Ежедневно", "Ежемесячно", "Ежеквартально", "Ежегодно", "В конце срока"]
        enabled: !fields.editing
        Accessible.name: "Частота выплат по вкладу"
        onActivated: fields.defaults(true)
    }
    Label { text: "Срок вклада" }
    Choice {
        id: termBox
        model: ["Конкретная дата", "1 месяц", "3 месяца", "6 месяцев", "1 год", "3 года", "Бессрочный"]
        enabled: !fields.editing
        Accessible.name: "Срок вклада"
        onActivated: fields.defaults(false)
    }
    Label { visible: termBox.currentIndex === 0; text: "Дата завершения" }
    Loader {
        id: maturityDate
        Layout.fillWidth: true
        visible: termBox.currentIndex === 0
        enabled: !fields.editing && termBox.currentIndex === 0
        sourceComponent: fields.dateFieldComponent
        onLoaded: item.text = fields.maturityText
    }
    onMaturityTextChanged: if (maturityDate.item && maturityDate.item.text !== maturityText) maturityDate.item.text = maturityText
    Connections {
        target: maturityDate.item
        function onTextChanged() { fields.maturityText = maturityDate.item.text }
    }
    Label { text: "Первая выплата процентов" }
    Loader {
        id: firstDate
        Layout.fillWidth: true
        enabled: !fields.editing && fields.payout !== 4
        sourceComponent: fields.dateFieldComponent
        onLoaded: item.text = fields.payout === 4 ? fields.maturityText : fields.firstText
    }
    function updateFirstDate() {
        if (firstDate.item) firstDate.item.text = payout === 4 ? maturityText : firstText
    }
    onFirstTextChanged: updateFirstDate()
    onPayoutChanged: updateFirstDate()
    Connections {
        target: fields
        function onMaturityTextChanged() { fields.updateFirstDate() }
    }
    Connections {
        target: firstDate.item
        function onTextChanged() { if (fields.payout !== 4) fields.firstText = firstDate.item.text }
    }
    Label { text: "Первая выплата — за полный период выбранной частоты, независимо от даты добавления вклада." }
    Label { visible: !fields.capitalize; text: "Счёт для получения процентов" }
    Choice {
        id: recipientBox
        visible: !fields.capitalize
        enabled: !fields.editing
        model: fields.recipients
        textRole: "name"
        valueRole: "id"
        Accessible.name: "Счёт для процентов"
    }
    Label {
        visible: !fields.capitalize && fields.recipients.length === 0
        text: "Сначала добавьте фиатный счёт в валюте вклада."
        color: fields.theme.accent
    }
}
