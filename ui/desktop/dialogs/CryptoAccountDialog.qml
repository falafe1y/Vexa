import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import UI

FormDialog {
    id: dialog

    required property var bybitInterface
    property string errorText: ""
    property bool submitting: false
    readonly property bool busy: bybitInterface.busy

    objectName: "cryptoAccountDialog"
    title: "Новый счёт."
    closePolicy: busy ? Popup.NoAutoClose : Popup.CloseOnEscape

    function submit() {
        if (busy || !bybitInterface.ready || typeBox.currentValue !== "bybit")
            return
        errorText = ""
        submitting = true
        if (!bybitInterface.createAccount(nameField.text, keyField.text, secretField.text))
            submitting = false
    }

    onAboutToShow: {
        errorText = ""
        submitting = false
        typeBox.currentIndex = 0
    }
    onOpened: nameField.forceActiveFocus()
    onClosed: {
        nameField.clear()
        keyField.clear()
        secretField.clear()
        submitting = false
    }

    Connections {
        target: dialog.bybitInterface
        function onCommandFinished(commandName, id) {
            if (dialog.visible && dialog.submitting && commandName === "createBybitAccount")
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
            underlined: true
            fieldLabel: "Тип счёта"
            Accessible.name: fieldLabel
            textRole: "text"
            valueRole: "value"
            model: [{text: "Bybit", value: "bybit"}]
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
            && nameField.text.trim().length > 0 && keyField.text.trim().length > 0
            && secretField.text.trim().length > 0
        submitText: "СОЗДАТЬ"
        onCancelled: dialog.close()
        onSubmitted: dialog.submit()
    }
}
