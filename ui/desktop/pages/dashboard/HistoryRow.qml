import QtQuick
import QtQuick.Controls
import UI

Item {
    id: row
    property bool heading: false
    property string recordId: ""
    property string dateText: ""
    property string accountId: ""
    property string secondaryId: ""
    property string amountInput: ""
    property string typeText: ""
    property int operationType: 0
    property string accountText: ""
    property string secondaryAccountText: ""
    property string categoryText: ""
    property string primaryAmountText: ""
    property string secondaryAmountText: ""
    property string descriptionText: ""
    property string valuationText: ""
    readonly property color amountColor: row.operationType === 2 ? DesktopTheme.transfer
        : row.operationType === 0 ? DesktopTheme.income : DesktopTheme.accent
    property bool busy: false
    signal removeRequested(string recordId, string description)
    signal editRequested(var data)

    implicitHeight: heading ? 40 : 56
    height: implicitHeight
    Rectangle { anchors.fill: parent; color: row.heading ? DesktopTheme.soft : "transparent" }
    Rectangle { width: parent.width; height: 1; color: row.heading ? DesktopTheme.ink : DesktopTheme.line; anchors.bottom: parent.bottom }
    Rectangle { visible: row.heading; width: parent.width; height: 1; color: DesktopTheme.ink }

    // Column widths match the original editorial dashboard grid.
    readonly property var fractions: width <= 800 ? [.15, .13, .24, .20, 0, .28]
                                                 : [.10101, .09596, .14647, .12626, .37879, .15151]
    component Cell: EditorialText {
        property real fraction: 0
        property bool numeric: false
        width: row.width * fraction
        height: row.height
        rightPadding: 8
        font.family: row.heading ? DesktopTheme.mono : DesktopTheme.sans
        font.pixelSize: row.heading ? 12 : row.width <= 800 ? 12 : 14
        horizontalAlignment: numeric ? Text.AlignRight : Text.AlignLeft
    }
    Row {
        anchors.fill: parent
        spacing: 0
        Cell { fraction: row.fractions[0]; text: row.dateText; font.family: DesktopTheme.mono }
        Cell { fraction: row.fractions[1]; text: row.typeText; font.family: DesktopTheme.mono; color: row.heading ? DesktopTheme.ink : DesktopTheme.muted }
        Item {
            width: row.width * row.fractions[2]
            height: row.height
            Column {
                anchors.left: parent.left; anchors.right: parent.right
                anchors.rightMargin: 8
                anchors.verticalCenter: parent.verticalCenter
                spacing: 3
                EditorialText {
                    width: parent.width; text: row.accountText
                    font.family: row.heading ? DesktopTheme.mono : DesktopTheme.sans
                    font.pixelSize: row.heading || row.width <= 800 ? 12 : 14
                    elide: Text.ElideRight
                }
                EditorialText {
                    width: parent.width; text: row.secondaryAccountText
                    visible: !row.heading && text.length > 0
                    font.pixelSize: 11; color: DesktopTheme.muted
                    elide: Text.ElideRight
                }
            }
        }
        Cell { fraction: row.fractions[3]; text: row.categoryText }
        Cell { fraction: row.fractions[4]; text: row.heading ? "ОПИСАНИЕ" : row.descriptionText; visible: fraction > 0 }
        Item {
            width: row.width * row.fractions[5]
            height: row.height
            Column {
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.rightMargin: 8
                anchors.verticalCenter: parent.verticalCenter
                spacing: 3
                EditorialText {
                    width: parent.width
                    text: row.primaryAmountText
                    font.family: row.heading ? DesktopTheme.mono : DesktopTheme.sans
                    font.pixelSize: row.heading || row.width <= 800 ? 12 : 14
                    font.bold: !row.heading
                    horizontalAlignment: Text.AlignRight
                    color: row.heading ? DesktopTheme.ink : row.amountColor
                }
                EditorialText {
                    width: parent.width
                    visible: !row.heading && text.length > 0
                    text: row.valuationText
                    font.pixelSize: 11
                    horizontalAlignment: Text.AlignRight
                    color: Qt.tint(row.amountColor, "#6659616a")
                }
            }
        }
    }
    TapHandler {
        acceptedButtons: Qt.RightButton
        enabled: !row.heading && !row.busy
        onTapped: (point, button) =>
            operationContextMenu.openAt(point.position.x, point.position.y)
    }
    ContextActionMenu {
        id: operationContextMenu
        editEnabled: !row.busy && !row.heading
        onEditRequested: row.editRequested({
            id: row.recordId,
            type: row.operationType,
            accountId: row.accountId,
            secondaryId: row.secondaryId,
            amountInput: row.amountInput,
            dateText: row.dateText,
            descriptionText: row.descriptionText
        })
        removeEnabled: !row.busy && !row.heading
        onRemoveRequested: row.removeRequested(row.recordId, row.descriptionText)
    }
}
