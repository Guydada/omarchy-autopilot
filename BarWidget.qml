// The bar owns preferences, sound and serialized layout changes.
// The writing surface exists only while the panel is open.
// INVARIANT: No draft text is sent to IPC, settings or a process.
import QtQuick
import Quickshell.Io
import Quickshell.Hyprland
import qs.Ui
import qs.Commons
import qs.Commons as Commons

Panel {
    id: root
    moduleName: "guydada.autopilot"
    ipcTarget: moduleName
    implicitWidth: icon.implicitWidth
    implicitHeight: icon.implicitHeight
    property bool audible: true
    property bool audioError: false
    property string mode: "auto"
    Translations { id: strings; directory: Qt.resolvedUrl("i18n") }
    BarIconButton {
        id: icon
        anchors.fill: parent
        bar: root.bar
        text: "󰌌"
        tooltipText: "\u200eאוטוPilot"
        onPressed: root.toggle()
    }
    Process {
        id: tone
        command: ["timeout", "1", "pw-play", decodeURIComponent(Qt.resolvedUrl("assets/chirp.wav").toString().replace(/^file:\/\//, ""))]
        onExited: code => root.audioError = code !== 0
    }
    // Live outside the draft so closing the panel cannot abort a committed switch.
    Process {
        id: keyboard
        property string desired: ""
        property string applying: ""
        property bool failed: false
        readonly property string helper: decodeURIComponent(Qt.resolvedUrl("scripts/layout").toString().replace(/^file:\/\//, ""))
        function request(target) {
            if (target !== "us" && target !== "il") return
            desired = target
            failed = false
            if (running) return
            applying = target
            command = ["timeout", "1", helper, target]
            running = true
        }
        onExited: code => {
            if (desired !== applying) {
                request(desired)
                return
            }
            failed = code !== 0
            if (!failed && panel.focusTarget) panel.focusTarget.layoutChanged(applying)
        }
    }
    KeyboardPanel {
        id: panel
        anchorItem: icon
        owner: root
        bar: root.bar
        open: root.opened
        focusTarget: loadedContent && loadedContent.item ? loadedContent.item.editor : null
        contentWidth: panel.fittedContentWidth(Style.space(510))
        contentHeight: panel.fittedContentHeight(panel.loadedContentHeight)
        content: Loader {
            width: parent.width
            active: root.opened
            sourceComponent: Column {
                id: body
                property alias editor: edit
                property int count: 0
                spacing: Style.space(12)
                Keys.onEscapePressed: root.close()
                component Caption: Text {
                    textFormat: Text.PlainText
                    color: Commons.Color.popups.text
                    font.family: Style.font.family
                    font.pixelSize: Style.font.body
                }
                Item {
                    width: parent.width
                    height: sound.implicitHeight
                    Caption {
                        anchors.verticalCenter: parent.verticalCenter
                        text: "\u200eאוטוPilot"
                        font.bold: true
                        font.pixelSize: Style.font.subtitle
                    }
                    Button {
                        id: sound
                        anchors.right: parent.right
                        text: strings.t(root.audible ? "sound" : "muted")
                        selected: root.audible
                        onClicked: { root.audible = !root.audible; edit.forceActiveFocus() }
                    }
                }
                Item {
                    width: parent.width
                    height: modes.implicitHeight
                    ButtonGroup {
                        id: modes
                        options: ["auto","assist","alert"].map(m => ({value:m, label:strings.t(m)}))
                        value: root.mode
                        onChanged: value => { root.mode = value; edit.forceActiveFocus() }
                    }
                    Caption {
                        anchors.right: parent.right
                        anchors.verticalCenter: parent.verticalCenter
                        text: strings.t("alerts").arg(Commons.I18n.formatNumber(body.count))
                        opacity: 0.75
                    }
                }
                Rectangle {
                    width: parent.width
                    height: Style.space(156)
                    radius: Style.space(8)
                    color: Commons.Color.background
                    border.color: edit.activeFocus ? Commons.Color.accent : Commons.Color.foreground
                    Flickable {
                        id: viewport
                        anchors.fill: parent
                        anchors.margins: Style.space(12)
                        clip: true
                        contentWidth: width
                        contentHeight: edit.height
                        boundsBehavior: Flickable.StopAtBounds
                        Caption {
                            visible: !edit.length
                            width: parent.width
                            wrapMode: Text.Wrap
                            text: strings.t("sample")
                            opacity: 0.6
                        }
                        PilotEdit {
                            id: edit
                            width: viewport.width
                            height: Math.max(contentHeight,viewport.height)
                            mode: root.mode
                            Accessible.name: strings.t("editor")
                            color: Commons.Color.foreground
                            selectionColor: Commons.Color.accent
                            selectedTextColor: Commons.Color.background
                            font.family: Style.font.family
                            font.pixelSize: Style.font.subtitle
                            selectByMouse: true
                            onCursorRectangleChanged: {
                                const r = cursorRectangle
                                if (r.y < viewport.contentY) viewport.contentY = r.y
                                else if (r.y+r.height > viewport.contentY+viewport.height)
                                    viewport.contentY = r.y+r.height-viewport.height
                            }
                            onLayoutRequested: target => keyboard.request(target)
                            Connections {
                                target: Hyprland
                                function onRawEvent(event) {
                                    if (event.name !== "activelayout" || !edit.canRevert) return
                                    const name = event.parse(2)[1]
                                    if (name === "English (US)") edit.layoutChanged("us")
                                    if (name === "Hebrew") edit.layoutChanged("il")
                                }
                            }
                            onAlert: {
                                body.count++
                                if (root.audible && !tone.running) tone.running = true
                            }
                        }
                    }
                }
                Item {
                    width: parent.width
                    height: clear.implicitHeight
                    Caption {
                        anchors.verticalCenter: parent.verticalCenter
                        color: Commons.Color.accent
                        text: strings.t(keyboard.failed ? "layoutError" : root.audioError ? "mutedError"
                                      : edit.nativeEnglish ? "switched" : edit.english ? "english"
                                      : edit.ready ? "possible" : "waiting")
                    }
                    Row {
                        anchors.right: parent.right
                        spacing: Style.space(6)
                        Button {
                            visible: edit.canRevert || edit.ready
                            text: strings.t(edit.canRevert ? "undo" : "fix")
                            selected: true
                            onClicked: { edit.forceActiveFocus(); if (edit.canRevert) edit.revert(); else edit.correct() }
                        }
                        Button {
                            id: clear
                            text: strings.t("clear")
                            onClicked: { edit.discard(); body.count = 0; edit.forceActiveFocus() }
                        }
                    }
                }
                Caption { text: strings.t("here"); opacity: 0.7 }
            }
        }
    }
}
