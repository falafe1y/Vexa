import QtQuick
import QtQuick.Layouts

MobileFormDialog {
    id: dialog

    required property var bybitInterface
    property bool submitting: false
    property var editData: null

    objectName: "cryptoAccountDialog"
    title: editData ? "Редактировать счёт" : "Новый счёт"
    busy: bybitInterface.busy

    function openForEdit(data) {
        if (busy) return
        editData = data
        open()
    }

    function submit() {
        if (busy || !bybitInterface.ready || typeBox.currentValue !== "bybit")
            return
        errorText = ""
        submitting = true
        const accepted = editData
            ? bybitInterface.updateAccount(editData.id, nameField.text, keyField.text, secretField.text)
            : bybitInterface.createAccount(nameField.text, keyField.text, secretField.text)
        if (!accepted)
            submitting = false
    }

    onAboutToShow: {
        errorText = ""
        submitting = false
        typeBox.currentIndex = 0
        nameField.text = editData ? editData.name : ""
        keyField.clear()
        secretField.clear()
    }
    onOpened: {
        if (sheetStyle)
            nameField.forceActiveFocus()
    }
    onClosed: {
        nameField.clear()
        keyField.clear()
        secretField.clear()
        submitting = false
        editData = null
    }

    Connections {
        target: dialog.bybitInterface
        function onCommandFinished(commandName, id) {
            const expected = dialog.editData ? "renameBybitAccount" : "createBybitAccount"
            if (dialog.visible && dialog.submitting && commandName === expected
                && (!dialog.editData || id === dialog.editData.id))
                dialog.close()
        }
        function onErrorOccurred(message) {
            if (dialog.visible && dialog.submitting && !dialog.busy) {
                dialog.errorText = message
                dialog.submitting = false
            }
        }
    }

    body: ColumnLayout {
        width: parent.width
        enabled: !dialog.busy
        spacing: 8

        MobileEditorialText { text: "Название" }

        MobileInputField {
            id: nameField
            objectName: "cryptoAccountName"
            Layout.fillWidth: true
            underlined: dialog.sheetStyle
            Accessible.name: "Название счёта"
            placeholderText: "Название счёта"
        }

        MobileEditorialText { text: "Тип счёта" }

        MobileSelectField {
            id: typeBox
            objectName: "cryptoAccountProvider"
            Layout.fillWidth: true
            enabled: !dialog.editData
            underlined: dialog.sheetStyle
            Accessible.name: "Тип счёта"
            textRole: "text"
            valueRole: "value"
            model: [{text: "Bybit", value: "bybit"}]
        }

        MobileEditorialText {
            Layout.fillWidth: true
            visible: !!dialog.editData
            text: "Оставьте ключ и секрет пустыми, чтобы сохранить текущие."
            color: MobileTheme.muted
            wrapMode: Text.Wrap
        }

        MobileEditorialText { text: "Ключ" }

        MobileInputField {
            id: keyField
            objectName: "cryptoAccountApiKey"
            Layout.fillWidth: true
            underlined: dialog.sheetStyle
            Accessible.name: "Ключ"
            placeholderText: "Ключ"
            inputMethodHints: Qt.ImhNoPredictiveText | Qt.ImhNoAutoUppercase | Qt.ImhSensitiveData
        }

        MobileEditorialText { text: "Секрет" }

        MobileInputField {
            id: secretField
            objectName: "cryptoAccountApiSecret"
            Layout.fillWidth: true
            underlined: dialog.sheetStyle
            Accessible.name: "Секрет"
            placeholderText: "Секрет"
            echoMode: TextInput.Password
            inputMethodHints: Qt.ImhNoPredictiveText | Qt.ImhNoAutoUppercase | Qt.ImhSensitiveData
        }
    }

    footer: MobileDialogActions {
        objectName: "cryptoAccountActions"
        errorText: dialog.errorText
        busy: dialog.busy
        canSubmit: dialog.bybitInterface.ready && typeBox.currentValue === "bybit"
            && nameField.text.trim().length > 0
            && ((keyField.text.trim().length > 0 && secretField.text.trim().length > 0)
                || (dialog.editData && keyField.text.trim().length === 0 && secretField.text.trim().length === 0))
        sheetStyle: dialog.sheetStyle
        submitColor: dialog.sheetStyle ? MobileTheme.accent : MobileTheme.ink
        submitText: dialog.sheetStyle ? (dialog.editData ? "Сохранить" : "Добавить счёт")
            : (dialog.editData ? "СОХРАНИТЬ" : "СОЗДАТЬ")
        onCancelled: dialog.close()
        onSubmitted: dialog.submit()
    }
}
