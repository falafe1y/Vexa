import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Basic as Basic
import QtQuick.Layouts
import UI

FormDialog {
    id: dialog
    required property var ledger
    property string errorText: ""
    property var editData: null
    readonly property bool investmentMode: editData ? (editData.type === 3 || editData.type === 4) : ledger.selectedAsset === 1
    readonly property bool savingsMode: typeBox.currentValue === 3
    readonly property bool depositMode: typeBox.currentValue === 4
    title: editData ? "Редактировать счёт." : "Новый счёт."
    onClosed: editData = null

    function openForEdit(data) {
        editData = ledger.accountDetails(data.id)
        open()
    }
    closePolicy: ledger.commandPending ? Popup.NoAutoClose : Popup.CloseOnEscape

    onOpened: {
        errorText = ""
        nameField.text = editData ? editData.name : ""
        typeBox.currentIndex = editData ? typeBox.indexOfValue(editData.type) : 0
        currencyBox.currentIndex = editData
            ? ledger.currencyCodes.indexOf(editData.currencyCode)
            : ledger.baseCurrencyIndex
        openingField.text = editData ? editData.openingInput : ""
        limitField.text = editData ? editData.limitInput : ""
        includeDebtCheck.checked = editData?.includeDebtInTotal ?? true
        savingsFields.rateText = editData?.annualRateInput ?? ""
        savingsFields.payout = editData?.savingsPayout ?? 0
        savingsFields.basis = editData?.savingsBasis ?? 0
        savingsFields.startText = editData?.savingsStartDate || ledger.savingsTodayText()
        savingsFields.paymentDay = editData?.savingsPaymentDay ?? ledger.savingsPaymentDay()
        depositFields.reset(editData)
        nameField.forceActiveFocus()
    }

    Connections {
        target: dialog.ledger
        function onCommandFinished(commandName, id) {
            if (dialog.visible && (commandName === "createAccount" || commandName === "updateAccount")) dialog.close()
        }
        function onErrorOccurred(message) {
            if (dialog.visible) dialog.errorText = message
        }
    }

    body: ColumnLayout {
        width: dialog.availableWidth
        enabled: !dialog.ledger.commandPending
        spacing: 12

        InputField {
            id: nameField
            underlined: true
            Layout.fillWidth: true
            placeholderText: "Название счёта"
            Accessible.name: placeholderText
        }

        Row {
            id: row
            Layout.fillWidth: true
            spacing: 12

            readonly property real availableWidth: Math.max(0, width - spacing)

            SelectField {
                id: typeBox
                enabled: !(dialog.editData && dialog.investmentMode)
                underlined: true
                fieldLabel: "Тип счета"
                Accessible.name: "Тип счёта"
                width: Math.round(row.availableWidth * 2 / 3)
                textRole: "text"
                valueRole: "value"
                model: dialog.investmentMode ? [{text: "Накопительный счёт", value: 3}, {text: "Вклад", value: 4}] : [
                    {text: "Наличные", value: 0},
                    {text: "Дебетовая карта", value: 1},
                    {text: "Кредитная карта", value: 2}
                ]
            }

            SelectField {
                id: currencyBox
                enabled: !(dialog.editData && dialog.investmentMode)
                underlined: true
                fieldLabel: "Валюта"
                Accessible.name: "Валюта"
                width: row.availableWidth - typeBox.width
                model: dialog.ledger.currencyCodes
            }
        }

        AmountField {
            id: openingField
            enabled: !(dialog.editData && dialog.depositMode)
            underlined: true
            Layout.fillWidth: true
            placeholderText: typeBox.currentValue === 2
                ? "Доступный остаток по кредитке"
                : dialog.depositMode ? "Сумма вклада" : dialog.savingsMode ? "Сумма" : "Начальный остаток"
            Accessible.name: placeholderText
        }
        AmountField {
            id: limitField
            underlined: true
            Layout.fillWidth: true
            visible: typeBox.currentValue === 2
            placeholderText: "Кредитный лимит"
            Accessible.name: placeholderText
        }
        Basic.CheckBox {
            id: includeDebtCheck
            Layout.fillWidth: true
            visible: typeBox.currentValue === 2
            text: "Учитывать долг в общем остатке"
            font.pixelSize: 14
        }
        DepositFields {
            id: depositFields
            Layout.fillWidth: true
            visible: dialog.depositMode
            theme: DesktopTheme
            ledger: dialog.ledger
            currencyCode: currencyBox.currentText
            editing: dialog.editData !== null
            dateFieldComponent: Component { DateField { fieldLabel: ""; Accessible.name: "Дата вклада, " + text } }
        }
        SavingsFields {
            id: savingsFields
            Layout.fillWidth: true
            visible: dialog.savingsMode
            theme: DesktopTheme
            editing: dialog.editData !== null
            dateFieldComponent: Component {
                DateField {
                    fieldLabel: ""
                    Accessible.name: "Дата начала расчёта, " + text
                }
            }
        }
        FormError { Layout.fillWidth: true; message: dialog.errorText }
    }

    footer: DialogActions {
        busy: dialog.ledger.commandPending
        submitText: dialog.editData ? "СОХРАНИТЬ" : "СОЗДАТЬ"
        onCancelled: dialog.close()
        onSubmitted: {
            dialog.errorText = ""
            if (dialog.depositMode) {
                if (dialog.editData)
                    dialog.ledger.updateDepositAccount(dialog.editData.id, nameField.text, depositFields.rateText)
                else
                    dialog.ledger.createDepositAccount(nameField.text, currencyBox.currentText,
                        openingField.normalizedText || "0", depositFields.rateText, depositFields.payout,
                        depositFields.replenish, depositFields.withdraw, depositFields.capitalize,
                        depositFields.recipientId, depositFields.firstText, depositFields.term, depositFields.maturityText)
                return
            }
            if (dialog.savingsMode) {
                if (dialog.editData)
                    dialog.ledger.updateSavingsAccount(dialog.editData.id, nameField.text, currencyBox.currentText,
                        openingField.normalizedText || "0", savingsFields.rateText, savingsFields.payout,
                        savingsFields.basis, savingsFields.startText, savingsFields.paymentDay)
                else
                    dialog.ledger.createSavingsAccount(nameField.text, currencyBox.currentText,
                        openingField.normalizedText || "0", savingsFields.rateText, savingsFields.payout,
                        savingsFields.basis, savingsFields.startText, savingsFields.paymentDay)
                return
            }
            if (dialog.editData) {
                dialog.ledger.updateAccount(dialog.editData.id, nameField.text,
                    typeBox.currentValue, currencyBox.currentText,
                    openingField.normalizedText || "0",
                    typeBox.currentValue === 2 ? (limitField.normalizedText || "0") : "0",
                    includeDebtCheck.checked)
            } else {
                dialog.ledger.createAccount(nameField.text, typeBox.currentValue,
                    currencyBox.currentText, openingField.normalizedText || "0",
                    typeBox.currentValue === 2 ? (limitField.normalizedText || "0") : "0",
                    includeDebtCheck.checked)
            }
        }
    }
}
