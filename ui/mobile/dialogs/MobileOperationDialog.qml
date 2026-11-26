pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic as Basic
import QtQuick.Layouts

MobileFormDialog {
    id: dialog

    required property var ledger
    property int operationType: 0
    property var editData: null
    property alias operationDateText: dateButton.text

    readonly property bool isTransfer: operationType === 2
    readonly property string currencyCode: accountBox.currentIndex >= 0
        ? ledger.accountsModel.row(accountBox.currentIndex).currencyCode ?? "" : ""

    title: (editData ? "Редактировать: " : "") +
        (operationType === 0 ? "Доход" : isTransfer ? "Перевод" : "Расход")
    showTitle: !sheetStyle
    busy: ledger.commandPending
    onClosed: editData = null

    function openFor(type, accountId = "") {
        editData = null
        operationType = type
        errorText = ""
        amountField.text = ""
        descriptionField.text = ""
        operationDateText = ledger.currentDateText()
        dateField.text = operationDateText
        const selectedIndex = accountBox.indexOfValue(accountId || ledger.suggestedAccountId())
        accountBox.currentIndex = selectedIndex >= 0 ? selectedIndex : accountBox.count > 0 ? 0 : -1
        receiverBox.currentIndex = receiverBox.count > 1
            ? (accountBox.currentIndex === 0 ? 1 : 0) : -1
        categoryBox.currentIndex = categoryBox.count > 0 ? 0 : -1
        ruler.alignToAmount(amountField.normalizedText)
        open()
    }

    function openForEdit(data) {
        editData = data
        operationType = data.type
        errorText = ""
        accountBox.currentIndex = accountBox.indexOfValue(data.accountId)
        if (isTransfer)
            receiverBox.currentIndex = receiverBox.indexOfValue(data.secondaryId)
        else
            categoryBox.currentIndex = categoryBox.indexOfValue(data.secondaryId)
        amountField.text = data.amountInput
        operationDateText = data.dateText
        dateField.text = operationDateText
        descriptionField.text = data.descriptionText
        ruler.alignToAmount(amountField.normalizedText)
        open()
    }

    function selectType(type) {
        if (operationType === type)
            return

        operationType = type
        errorText = ""
        if (isTransfer && receiverBox.currentIndex === accountBox.currentIndex)
            receiverBox.currentIndex = receiverBox.count > 1
                ? (accountBox.currentIndex === 0 ? 1 : 0) : -1
        if (!isTransfer) {
            categoryBox.currentIndex = editData && editData.type === type
                ? categoryBox.indexOfValue(editData.secondaryId)
                : categoryBox.count > 0 ? 0 : -1
        }
        ruler.alignToAmount(amountField.normalizedText)
    }

    Connections {
        target: dialog.ledger

        function onCommandFinished(commandName, id) {
            if (dialog.visible && (commandName === "income"
                                  || commandName === "expense"
                                  || commandName === "transfer"
                                  || commandName === "updateOperation"))
                dialog.close()
        }

        function onErrorOccurred(message) {
            if (dialog.visible)
                dialog.errorText = message
        }
    }

    component FieldLabel: MobileEditorialText {
        Layout.fillWidth: true
        font.pixelSize: dialog.sheetStyle ? 13 : 14
        color: dialog.sheetStyle ? MobileTheme.muted : MobileTheme.ink
    }


    body: ColumnLayout {
        width: parent.width
        enabled: !dialog.busy
        spacing: dialog.sheetStyle ? 10 : 8

        RowLayout {
            Layout.fillWidth: true
            visible: dialog.sheetStyle
            spacing: 0

            Repeater {
                model: [
                    { title: "Расход", type: 1 },
                    { title: "Перевод", type: 2 },
                    { title: "Доход", type: 0 }
                ]

                delegate: MobileActionButton {
                    required property var modelData

                    Layout.fillWidth: true
                    Layout.minimumWidth: 0
                    Layout.preferredWidth: 1
                    implicitHeight: 44
                    padding: 2
                    cornerRadius: 0
                    text: modelData.title
                    font.family: MobileTheme.sans
                    font.pixelSize: 14
                    font.bold: false
                    outlined: dialog.operationType !== modelData.type
                    enabled: modelData.type !== 2 || dialog.ledger.canTransfer
                    Accessible.role: Accessible.PageTab
                    Accessible.selected: dialog.operationType === modelData.type
                    onClicked: dialog.selectType(modelData.type)
                }
            }
        }

        GridLayout {
            Layout.fillWidth: true
            columns: dialog.sheetStyle ? (dialog.isTransfer ? 3 : 2) : 1
            columnSpacing: 7
            rowSpacing: 8

            ColumnLayout {
                Layout.fillWidth: true
                Layout.minimumWidth: 0
                Layout.preferredWidth: 1
                spacing: dialog.sheetStyle ? 4 : 8

                FieldLabel {
                    id: accountLabel
                    text: dialog.isTransfer ? (dialog.sheetStyle ? "Откуда" : "Счёт отправителя") : "Счёт"
                }

                MobileSelectField {
                    id: accountBox

                    Layout.fillWidth: true
                    underlined: dialog.sheetStyle
                    Accessible.name: accountLabel.text
                    model: dialog.ledger.accountsModel
                    textRole: "name"
                    valueRole: "id"
                }
            }

            Basic.Button {
                id: swap

                Layout.alignment: Qt.AlignBottom
                Layout.preferredWidth: 44
                implicitWidth: 44
                implicitHeight: 44
                visible: dialog.sheetStyle && dialog.isTransfer
                enabled: accountBox.currentIndex >= 0 && receiverBox.currentIndex >= 0
                padding: 0
                text: "⇄"
                Accessible.name: "Поменять счета местами"

                contentItem: MobileEditorialText {
                    text: swap.text
                    font.pixelSize: 22
                    horizontalAlignment: Text.AlignHCenter
                }

                background: Rectangle {
                    color: swap.down ? MobileTheme.soft : "transparent"
                    Rectangle {
                        anchors.bottom: parent.bottom
                        width: parent.width
                        height: swap.visualFocus ? 2 : 1
                        color: swap.visualFocus ? MobileTheme.accent : MobileTheme.ink
                    }
                }

                onClicked: {
                    const previous = accountBox.currentIndex
                    accountBox.currentIndex = receiverBox.currentIndex
                    receiverBox.currentIndex = previous
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                Layout.minimumWidth: 0
                Layout.preferredWidth: 1
                visible: dialog.isTransfer
                spacing: dialog.sheetStyle ? 4 : 8

                FieldLabel {
                    id: receiverLabel
                    text: dialog.sheetStyle ? "Куда" : "Счёт получателя"
                }

                MobileSelectField {
                    id: receiverBox

                    Layout.fillWidth: true
                    underlined: dialog.sheetStyle
                    Accessible.name: receiverLabel.text
                    model: dialog.ledger.accountsModel
                    textRole: "name"
                    valueRole: "id"
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                Layout.minimumWidth: 0
                Layout.preferredWidth: 1
                visible: !dialog.isTransfer
                spacing: dialog.sheetStyle ? 4 : 8

                FieldLabel { text: "Категория" }

                MobileSelectField {
                    id: categoryBox

                    Layout.fillWidth: true
                    underlined: dialog.sheetStyle
                    Accessible.name: "Категория"
                    model: dialog.operationType === 0
                        ? dialog.ledger.incomeCategoriesModel
                        : dialog.ledger.expenseCategoriesModel
                    textRole: "name"
                    valueRole: "id"
                }
            }
        }

        MobileEditorialText {
            Layout.fillWidth: true
            visible: !dialog.isTransfer && categoryBox.count === 0
            text: "Добавьте категорию на вкладке «Категории»."
            wrapMode: Text.WordWrap
            elide: Text.ElideNone
            color: MobileTheme.muted
            font.pixelSize: 12
        }

        ColumnLayout {
            Layout.fillWidth: true
            visible: dialog.sheetStyle
            spacing: 4

            FieldLabel { text: "Дата" }

            MobileDateField {
                id: dateButton
                Layout.fillWidth: true
                font.family: MobileTheme.sans
                font.pixelSize: 16
                underlineColor: MobileTheme.ink
                todayText: dialog.ledger.currentDateText()
                Accessible.name: "Дата операции, " + text
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: dialog.sheetStyle ? 4 : 8

            FieldLabel {
                id: amountLabel
                text: dialog.sheetStyle ? "Сумма" : dialog.isTransfer
                    ? "Сумма списания в валюте отправителя" : "Сумма в валюте счёта"
                wrapMode: Text.WordWrap
            }

            MobileAmountField {
                id: amountField

                Layout.fillWidth: true
                implicitHeight: dialog.sheetStyle ? 48 : MobileTheme.touchSize
                underlined: dialog.sheetStyle
                leftPadding: dialog.sheetStyle ? currencyMark.implicitWidth + 10 : padding
                rightPadding: leftPadding
                topPadding: dialog.sheetStyle ? 0 : padding
                bottomPadding: topPadding
                font.family: dialog.sheetStyle ? MobileTheme.serif : MobileTheme.sans
                font.pixelSize: dialog.sheetStyle ? 34 : 16
                horizontalAlignment: dialog.sheetStyle ? TextInput.AlignHCenter : TextInput.AlignLeft
                Accessible.name: amountLabel.text + (dialog.currencyCode ? ", " + dialog.currencyCode : "")
                placeholderText: dialog.sheetStyle ? "0" : "Например, 1500,50"

                onTextEdited: ruler.alignToAmount(amountField.normalizedText)

                MobileEditorialText {
                    id: currencyMark

                    visible: dialog.sheetStyle
                    anchors.right: parent.right
                    anchors.rightMargin: 5
                    anchors.verticalCenter: parent.verticalCenter
                    text: ({ RUB: "₽", USD: "$", EUR: "€", CNY: "¥" })[dialog.currencyCode] ?? ""
                    font.pixelSize: 18
                    color: MobileTheme.muted
                }
            }

            MobileAmountField.Ruler {
                id: ruler

                Layout.fillWidth: true
                visible: dialog.sheetStyle
                fineStep: dialog.operationType === 1 ? 50 : 500
                onAmountPicked: amount => amountField.text = amount
            }
        }

        MobileEditorialText {
            Layout.fillWidth: true
            visible: !dialog.sheetStyle && dialog.isTransfer
            text: "Сумма зачисления рассчитывается по сохранённому курсу ЦБ."
            font.pixelSize: 12
            color: MobileTheme.muted
            wrapMode: Text.WordWrap
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: dialog.sheetStyle ? 4 : 8

            FieldLabel { text: "Описание" }

            MobileInputField {
                id: descriptionField

                Layout.fillWidth: true
                underlined: dialog.sheetStyle
                Accessible.name: "Описание"
                maximumLength: 50
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            visible: !dialog.sheetStyle
            spacing: 8

            FieldLabel { text: "Дата" }

            MobileDateField {
                id: dateField
                Layout.fillWidth: true
                font.family: MobileTheme.sans
                font.pixelSize: 16
                todayText: dialog.ledger.currentDateText()
                Accessible.name: "Дата операции, " + text
            }
        }
    }

    footer: MobileDialogActions {
        errorText: dialog.errorText
        busy: dialog.busy
        sheetStyle: dialog.sheetStyle
        submitColor: dialog.sheetStyle ? (dialog.isTransfer ? MobileTheme.ink
            : dialog.operationType === 0 ? MobileTheme.income : MobileTheme.accent) : MobileTheme.ink
        submitText: dialog.sheetStyle
            ? (dialog.editData ? "Сохранить" : dialog.isTransfer ? "Записать перевод"
                : dialog.operationType === 0 ? "Записать доход" : "Записать расход")
            : (dialog.editData ? "СОХРАНИТЬ" : "ДОБАВИТЬ")
        canSubmit: accountBox.currentIndex >= 0
            && (dialog.isTransfer ? receiverBox.currentIndex >= 0 : categoryBox.currentIndex >= 0)

        onCancelled: dialog.close()

        onSubmitted: {
            dialog.errorText = ""
            const date = dialog.sheetStyle ? dialog.operationDateText : dateField.text
            if (dialog.editData) {
                dialog.ledger.updateOperation(dialog.editData.id, dialog.operationType,
                    accountBox.currentValue,
                    dialog.isTransfer ? receiverBox.currentValue : categoryBox.currentValue,
                    amountField.normalizedText, date, descriptionField.text)
            } else if (dialog.operationType === 0) {
                dialog.ledger.addIncome(accountBox.currentValue, categoryBox.currentValue,
                    amountField.normalizedText, date, descriptionField.text)
            } else if (dialog.operationType === 1) {
                dialog.ledger.addExpense(accountBox.currentValue, categoryBox.currentValue,
                    amountField.normalizedText, date, descriptionField.text)
            } else {
                dialog.ledger.transfer(accountBox.currentValue, receiverBox.currentValue,
                    amountField.normalizedText, date, descriptionField.text)
            }
        }
    }

}
