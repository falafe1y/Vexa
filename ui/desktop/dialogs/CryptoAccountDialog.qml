import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import UI

FormDialog {
    id: dialog

    required property var bybitInterface
    property string errorText: ""
    property bool submitting: false
    property var editData: null
    readonly property bool busy: bybitInterface.busy

    objectName: "cryptoAccountDialog"
    title: editData ? "Редактировать счёт." : "Новый счёт."
    closePolicy: busy ? Popup.NoAutoClose : Popup.CloseOnEscape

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
    onOpened: nameField.forceActiveFocus()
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
        width: dialog.availableWidth
        enabled: !dialog.busy
        spacing: 12

        InputField {
            id: nameField
            objectName: "cryptoAccountName"
            Layout.fillWidth: true
            underlined: true
            placeholderText: "Название счёта"
            Accessible.name: placeholderText
        }

        SelectField {
            id: typeBox
            objectName: "cryptoAccountProvider"
            Layout.fillWidth: true
            enabled: !dialog.editData
            underlined: true
            fieldLabel: "Тип счёта"
            Accessible.name: fieldLabel
            textRole: "text"
            valueRole: "value"
            model: [{text: "Bybit", value: "bybit"}]
        }

        EditorialText {
            Layout.fillWidth: true
            visible: !!dialog.editData
            text: "Оставьте ключ и секрет пустыми, чтобы сохранить текущие."
            color: DesktopTheme.muted
            font.pixelSize: 12
            wrapMode: Text.Wrap
        }

        InputField {
            id: keyField
            objectName: "cryptoAccountApiKey"
            Layout.fillWidth: true
            underlined: true
            placeholderText: "Ключ"
            Accessible.name: placeholderText
            inputMethodHints: Qt.ImhNoPredictiveText | Qt.ImhNoAutoUppercase | Qt.ImhSensitiveData
        }

        InputField {
            id: secretField
            objectName: "cryptoAccountApiSecret"
            Layout.fillWidth: true
            underlined: true
            placeholderText: "Секрет"
            Accessible.name: placeholderText
            echoMode: TextInput.Password
            inputMethodHints: Qt.ImhNoPredictiveText | Qt.ImhNoAutoUppercase | Qt.ImhSensitiveData
        }

        FormError { Layout.fillWidth: true; message: dialog.errorText }
    }

    footer: DialogActions {
        objectName: "cryptoAccountActions"
        busy: dialog.busy
        canSubmit: dialog.bybitInterface.ready && typeBox.currentValue === "bybit"
            && nameField.text.trim().length > 0
            && ((keyField.text.trim().length > 0 && secretField.text.trim().length > 0)
                || (dialog.editData && keyField.text.trim().length === 0 && secretField.text.trim().length === 0))
        submitText: dialog.editData ? "СОХРАНИТЬ" : "СОЗДАТЬ"
        onCancelled: dialog.close()
        onSubmitted: dialog.submit()
    }
}
